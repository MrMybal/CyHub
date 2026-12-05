#!/usr/bin/env python3
"""Merge locally built CyHub platform packages without changing their trust policy."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--windows', required=True, type=Path)
parser.add_argument('--linux', required=True, type=Path)
parser.add_argument('--out', required=True, type=Path)
args = parser.parse_args()
folders = [args.windows.resolve(), args.linux.resolve()]
updates = [json.loads((folder/'update.json').read_bytes()) for folder in folders]
manifest = (folders[0]/'cyinstaller.json').read_bytes()
digest = hashlib.sha256(manifest).hexdigest()
for folder, update in zip(folders, updates):
    if (folder/'cyinstaller.json').read_bytes() != manifest:
        raise SystemExit('Platforms must publish the same canonical application manifest')
    if update['signing'] != {'mode': 'github'}:
        raise SystemExit('This release requires explicit unkeyed GitHub mode')
    if update['manifest']['sha256'] != digest or update['manifest']['size'] != len(manifest):
        raise SystemExit('Manifest metadata mismatch')
    for field in ['app_id', 'version', 'channel', 'engine', 'manifest', 'changelog', 'signing']:
        if update[field] != updates[0][field]:
            raise SystemExit('Inconsistent platform metadata: '+field)
if updates[0]['app_id'] != 'mrmybal.cyhub':
    raise SystemExit('Unexpected application identity')
output = args.out.resolve()
if output in folders or any(output == folder.parent for folder in folders):
    raise SystemExit('Use a separate output folder')
output.mkdir(parents=True, exist_ok=True)
if any(output.iterdir()):
    raise SystemExit('Merged output must be empty')
combined = updates[0]
for folder, update in zip(folders, updates):
    for platform, assets in update['assets'].items():
        combined['assets'][platform] = assets
        for item in assets.values():
            if not isinstance(item, dict) or 'file' not in item:
                continue
            name = item['file']
            if Path(name).name != name:
                raise SystemExit('Invalid release asset name')
            source = folder/name
            if source.stat().st_size != item['size'] or hashlib.sha256(source.read_bytes()).hexdigest() != item['sha256']:
                raise SystemExit('Release asset integrity mismatch: '+name)
            shutil.copy2(source, output/name)
    # Online setup launchers are generated assets, but are not payloads in update.json.
    sums = {}
    for line in (folder/'SHA256SUMS.txt').read_text(encoding='utf-8').splitlines():
        sha, name = line.split(None, 1)
        sums[name.strip()] = sha
    name = 'CyHub-win-x64-websetup.exe' if 'win-x64' in update['assets'] else 'CyHub-linux-x64-websetup.run'
    source = folder/name
    if hashlib.sha256(source.read_bytes()).hexdigest() != sums.get(name):
        raise SystemExit('Online setup integrity mismatch: '+name)
    shutil.copy2(source, output/name)
combined['released_at'] = max(update['released_at'] for update in updates)
(output/'cyinstaller.json').write_bytes(manifest)
(output/'update.json').write_text(json.dumps(combined, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
files = sorted(path for path in output.iterdir() if path.is_file())
(output/'SHA256SUMS.txt').write_text(''.join(hashlib.sha256(path.read_bytes()).hexdigest()+'  '+path.name+'\n' for path in files), encoding='utf-8')
print(f"Merged CyHub {combined['version']}: {', '.join(combined['assets'])}, {len(files)+1} files")
