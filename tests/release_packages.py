"""Exercise actual CyHub packages against an isolated local CyInstaller release feed."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import shlex
import subprocess
import time
import zipfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--old', required=True, type=Path)
parser.add_argument('--new', required=True, type=Path)
parser.add_argument('--work', required=True, type=Path)
args = parser.parse_args()
old, new, work = args.old.resolve(), args.new.resolve(), args.work.resolve()
work.mkdir(parents=True, exist_ok=False)
windows = os.name == 'nt'
platform = 'win-x64' if windows else 'linux-x64'
exe = 'CyHub.exe' if windows else 'CyHub'
cli = 'cyinstall.exe' if windows else 'cyinstall'
old_version = json.loads((old/'update.json').read_bytes())['version']
new_version = json.loads((new/'update.json').read_bytes())['version']
assert old_version != new_version
environment = dict(os.environ, CYI_SANDBOX=str(work/'sandbox'), CYI_RELEASES_DIR=str(work/'releases'),
                   SDL_VIDEODRIVER='dummy', SDL_RENDER_DRIVER='software', LANG='C.UTF-8')
checks = []


def run(program, *parts, expected=0, timeout=100, native=False):
    env = dict(environment)
    if native and windows:
        env['SDL_VIDEODRIVER'] = 'windows'
    result = subprocess.run([str(program), *map(str, parts)], env=env, capture_output=True, timeout=timeout)
    text = result.stdout.decode('utf-8', errors='replace') + result.stderr.decode('utf-8', errors='replace')
    if result.returncode != expected:
        raise AssertionError((str(program), parts, result.returncode, text[-6000:]))
    return text


def engine(directory, *parts, expected=0, native=False):
    return run(directory/'_cyinstall'/cli, '--json', '--non-interactive', *parts, expected=expected, native=native)


def receipt(directory):
    return json.loads((directory/'_cyinstall'/'app-install.json').read_bytes())


def extract(archive, target):
    target.mkdir(parents=True)
    with zipfile.ZipFile(archive) as package:
        for member in package.infolist():
            path = (target/member.filename).resolve()
            assert path.is_relative_to(target.resolve())
            package.extract(member, target)
            if not windows and not member.is_dir():
                path.chmod((member.external_attr >> 16) & 0o777 or 0o644)


def wait_for(test, label, timeout=30):
    until = time.monotonic() + timeout
    while time.monotonic() < until:
        if test():
            return
        time.sleep(.15)
    raise AssertionError('Timed out: ' + label)


def smoke(directory, label):
    prefs = directory/'UserData/config/settings.json'
    if not prefs.exists():
        prefs = work/'installed-settings.json'
        prefs.write_text(json.dumps({'language': 'fr', 'checkOnStart': False, 'startWithWindows': False}))
    image = work/(label+'.bmp')
    run(directory/exe, '--smoke', image, prefs)
    assert image.stat().st_size > 10000


for folder in (old, new):
    update = json.loads((folder/'update.json').read_bytes())
    assert update['app_id'] == 'mrmybal.cyhub' and update['signing'] == {'mode': 'github'}
    manifest = (folder/'cyinstaller.json').read_bytes()
    assert hashlib.sha256(manifest).hexdigest() == update['manifest']['sha256']
    destination = work/'releases/MrMybal/CyHub'/('v'+update['version'])
    destination.mkdir(parents=True)
    for path in folder.iterdir():
        if path.is_file():
            shutil.copy2(path, destination/path.name)
    # Native release setup and portable archives must contain different-version binaries.

old_archive = old/f'CyHub-{old_version}-{platform}-portable.zip'
new_archive = new/f'CyHub-{new_version}-{platform}-portable.zip'
with zipfile.ZipFile(old_archive) as a, zipfile.ZipFile(new_archive) as b:
    assert a.read(exe) != b.read(exe)

installed = work/'installed'
extension = '.exe' if windows else '.run'
setup = old/f'CyHub-{old_version}-{platform}-setup{extension}'
if not windows:
    setup.chmod(0o755)
run(setup, '--silent', '--dir', installed)
assert receipt(installed)['version'] == old_version and not receipt(installed).get('portable', False)
checks.append('Real offline setup installed CyHub and its own updater')
config_dir = Path(receipt(installed)['paths']['config'])
data_dir = Path(receipt(installed)['paths']['data'])
config_dir.mkdir(parents=True, exist_ok=True)
data_dir.mkdir(parents=True, exist_ok=True)
(config_dir/'release-test.txt').write_text('keep installed configuration')
(data_dir/'release-test.txt').write_text('keep installed data')
smoke(installed, 'installed-old')
if not windows:
    shortcuts = list((work/'sandbox').rglob('*.desktop'))
    assert shortcuts, 'The Linux setup must create its application launcher'
    for shortcut in shortcuts:
        command = next(line[5:] for line in shortcut.read_text().splitlines() if line.startswith('Exec='))
        # The old test baseline may have the earlier launcher; validate the new one after updating below.
installed_hash = hashlib.sha256((installed/exe).read_bytes()).hexdigest()

copies = [work/'portable-A', work/'portable-B']
for target in copies:
    extract(old_archive, target)
    config = target/'UserData/config'
    data = target/'UserData/data'
    config.mkdir(parents=True, exist_ok=True)
    data.mkdir(parents=True, exist_ok=True)
    (config/'settings.json').write_text(json.dumps({'language': 'fr', 'checkOnStart': False,
        'startWithWindows': False, 'closeToTray': False}))
    (data/'release-test.txt').write_text(target.name)
    assert receipt(target)['portable'] and receipt(target)['install_dir'] == '.'

copy_a, copy_b = copies
copy_b_hash = hashlib.sha256((copy_b/exe).read_bytes()).hexdigest()
moved = work/'Portable déplacée'
shutil.move(copy_a, moved)
copy_a = moved
engine(copy_a, 'verify')
smoke(copy_a, 'portable-old-moved')
checks.append('Complete portable starts and verifies after moving its folder')

feed = work/'releases/MrMybal/CyHub'/('v'+new_version)
metadata = json.loads((feed/'update.json').read_bytes())
payload = feed/metadata['assets'][platform]['portable_payload']['file']
original = payload.read_bytes()
payload.write_bytes(original+b'corruption')
engine(copy_a, 'update', '--download-only', expected=4)
assert receipt(copy_a)['version'] == old_version
payload.write_bytes(original)
checks.append('Altered portable payload rejected before changing the copy')

engine(copy_a, 'check', expected=100)
engine(copy_a, 'update', '--download-only', expected=102)
engine(copy_a, 'update', '--apply')
assert receipt(copy_a)['version'] == new_version
engine(copy_a, 'startup')
engine(copy_a, 'confirm')
engine(copy_a, 'verify')
smoke(copy_a, 'portable-updated')
assert (copy_a/'UserData/data/release-test.txt').read_text() == 'portable-A'
assert hashlib.sha256((copy_b/exe).read_bytes()).hexdigest() == copy_b_hash
assert hashlib.sha256((installed/exe).read_bytes()).hexdigest() == installed_hash
checks.append('Portable update preserves settings/data and leaves both other copies untouched')

moved = work/'Portable moved again'
shutil.move(copy_a, moved)
copy_a = moved
engine(copy_a, 'rollback')
engine(copy_a, 'verify')
assert receipt(copy_a)['version'] == old_version
assert (copy_a/'UserData/data/release-test.txt').read_text() == 'portable-A'
smoke(copy_a, 'portable-rollback')
checks.append('Rollback succeeds after a second folder move and preserves user data')

# A genuine running CyHub handles closure and the relaunched application confirms startup.
startup = copy_b/'_cyinstall/state/startup.json'
native_environment = dict(environment)
if windows:
    native_environment['SDL_VIDEODRIVER'] = 'windows'
process = subprocess.Popen([str(copy_b/exe), *(['--tray'] if windows else [])], env=native_environment,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
try:
    time.sleep(2)
    assert process.poll() is None, 'Actual portable CyHub did not remain running'
    engine(copy_b, 'update', '--download-only', expected=102)
    relaunch_args = ['--relaunch-args=--tray'] if windows else []
    engine(copy_b, 'update', '--apply', '--relaunch', *relaunch_args, native=True)
    process.wait(timeout=30)
    assert process.returncode == 0, 'The application did not close normally'
    wait_for(lambda: receipt(copy_b)['version'] == new_version and not startup.exists(), 'application startup confirmation')
    assert (copy_b/'UserData/data/release-test.txt').read_text() == 'portable-B'
    checks.append('Running CyHub closes normally, relaunches with update arguments and confirms startup')
    engine(copy_b, 'rollback')
    assert receipt(copy_b)['version'] == old_version
finally:
    if process.poll() is None:
        process.terminate()
        process.wait(timeout=10)

engine(installed, 'update', '--app', 'mrmybal.cyhub', '--download-only', expected=102)
engine(installed, 'update', '--app', 'mrmybal.cyhub', '--apply')
assert receipt(installed)['version'] == new_version
assert (config_dir/'release-test.txt').read_text() == 'keep installed configuration'
assert (data_dir/'release-test.txt').read_text() == 'keep installed data'
engine(installed, 'startup', '--app', 'mrmybal.cyhub')
engine(installed, 'confirm', '--app', 'mrmybal.cyhub')
engine(installed, 'verify', '--app', 'mrmybal.cyhub')
smoke(installed, 'installed-updated')
if not windows:
    for shortcut in (work/'sandbox').rglob('*.desktop'):
        command = next(line[5:] for line in shortcut.read_text().splitlines() if line.startswith('Exec='))
        assert Path(shlex.split(command)[0]).resolve() == (installed/exe).resolve()
engine(installed, 'rollback', '--app', 'mrmybal.cyhub')
assert receipt(installed)['version'] == old_version
checks.append('Installed update and rollback preserve configuration and data')
engine(installed, '--yes', 'uninstall', '--app', 'mrmybal.cyhub')
assert (config_dir/'release-test.txt').is_file() and (data_dir/'release-test.txt').is_file()
checks.append('Uninstall keeps configuration and data by default')
(work/'report.json').write_text(json.dumps({'platform': platform, 'old': old_version, 'new': new_version, 'checks': checks}, indent=2)+'\n')
print(json.dumps({'platform': platform, 'checksPassed': len(checks), 'report': str(work/'report.json')}, indent=2))
