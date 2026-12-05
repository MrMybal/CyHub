"""Validate a local CyHub release with real engines in isolated installation state."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import time
import zipfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--previous', type=Path, required=True)
    parser.add_argument('--current', type=Path, required=True)
    parser.add_argument('--work', type=Path, required=True)
    args = parser.parse_args()
    previous, current, work = args.previous.resolve(), args.current.resolve(), args.work.resolve()
    work.mkdir(parents=True, exist_ok=False)
    old_meta = json.loads((previous/'update.json').read_bytes())
    meta = json.loads((current/'update.json').read_bytes())
    version, old_version = meta['version'], old_meta['version']
    assert version != old_version and meta['app_id'] == old_meta['app_id'] == 'mrmybal.cyhub'
    assert meta['signing'] == old_meta['signing'] == {'mode': 'github'}
    for line in (current/'SHA256SUMS.txt').read_text(encoding='utf-8').splitlines():
        digest, name = line.split(None, 1)
        assert hashlib.sha256((current/name.strip()).read_bytes()).hexdigest() == digest
    windows = os.name == 'nt'
    platform = 'win-x64' if windows else 'linux-x64'
    app_name = 'CyHub.exe' if windows else 'CyHub'
    mcp_name = 'CyHubMCP.exe' if windows else 'CyHubMCP'
    engine_name = 'cyinstall.exe' if windows else 'cyinstall'
    suffix = '-setup.exe' if windows else '-setup.run'
    old_setup = previous/f'CyHub-{old_version}-{platform}{suffix}'
    setup = current/f'CyHub-{version}-{platform}{suffix}'
    if not windows:
        old_setup.chmod(0o755)
        setup.chmod(0o755)
    feed = work/'feed/MrMybal/CyHub'/('v'+version)
    shutil.copytree(current, feed)
    base_env = dict(os.environ, CYI_RELEASES_DIR=str(work/'feed'),
                    SDL_VIDEODRIVER='dummy', SDL_RENDER_DRIVER='software',
                    XDG_CONFIG_HOME=str(work/'xdg/config'), XDG_DATA_HOME=str(work/'xdg/data'),
                    XDG_CACHE_HOME=str(work/'xdg/cache'))
    events, checks = [], []
    env = base_env

    def run(program, *parts, expected=(0,), timeout=150):
        result = subprocess.run([str(program), *map(str, parts)], env=env,
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=timeout)
        output = result.stdout.decode('utf-8', errors='replace') + result.stderr.decode('utf-8', errors='replace')
        number = len(events)+1
        (work/f'command-{number:02}.log').write_text(output, encoding='utf-8')
        events.append({'program': Path(program).name, 'arguments': list(map(str, parts)), 'exit': result.returncode})
        if expected is not None:
            assert result.returncode in expected, (str(program), parts, result.returncode, output[-5000:])
        return result.returncode, output

    def engine(directory, *parts, expected=(0,)):
        return run(directory/'_cyinstall'/engine_name, '--json', '--non-interactive', *parts, expected=expected)

    def receipt(directory):
        return json.loads((directory/'_cyinstall/app-install.json').read_bytes())

    def keep_data(directory):
        files = []
        for key in ['config', 'data']:
            folder = Path(receipt(directory)['paths'][key]).resolve()
            assert folder.is_relative_to(work)
            folder.mkdir(parents=True, exist_ok=True)
            path = folder/('keep-'+key+'.txt')
            path.write_text('CyHub release verification: preserve user data', encoding='utf-8')
            files.append(path)
        return files

    def preserved(files):
        assert all(path.read_text(encoding='utf-8') == 'CyHub release verification: preserve user data' for path in files)

    def remove(directory):
        engine(directory, '--yes', 'uninstall')
        until = time.monotonic()+25
        while directory.exists() and time.monotonic() < until:
            time.sleep(.1)
        assert not directory.exists(), 'Uninstall helper did not remove the isolated application'

    def mcp(directory):
        process = subprocess.Popen([str(directory/mcp_name)], env=env, stdin=subprocess.PIPE,
                                   stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, encoding='utf-8')
        def call(identifier, method, params):
            process.stdin.write(json.dumps({'jsonrpc':'2.0','id':identifier,'method':method,'params':params})+'\n')
            process.stdin.flush()
            response = json.loads(process.stdout.readline())
            assert 'error' not in response and not response['result'].get('isError', False), response
            return response['result']
        try:
            call(1, 'initialize', {'protocolVersion':'2025-11-25','capabilities':{},'clientInfo':{'name':'CyHub release verification','version':'1'}})
            assert len(call(2, 'tools/list', {})['tools']) == 6
            docs = call(3, 'tools/call', {'name':'cy_tools_search','arguments':{'view':'documentation','kind':'ai'}})['structuredContent']
            assert docs['documentation'][0]['readable'] and docs['documentation'][0]['version'] == version
            result = call(4, 'tools/call', {'name':'cy_tools_execute','arguments':{'code':
                "const found = await tools.call('skills.search',{query:'CyHub'}); const guide = await tools.call('skills.get',{skill_id:found.items[0].id}); return {id:guide.id,node:typeof require};"}})['structuredContent']
            assert result == {'calls':2,'result':{'id':'cyhub','node':'undefined'}}
        finally:
            process.stdin.close()
            assert process.wait(timeout=15) == 0
            assert not process.stderr.read().strip()

    def smoke(directory, label):
        settings = work/(label+'-settings.json')
        settings.write_text(json.dumps({'language':'fr','checkOnStart':False,'startWithWindows':False}), encoding='utf-8')
        screenshot = work/(label+'.bmp')
        run(directory/app_name, '--smoke', screenshot, settings)
        assert screenshot.stat().st_size > 10000

    # Fresh setup, default MCP capabilities and clean uninstall with retained user data.
    env = dict(base_env, CYI_SANDBOX=str(work/'sandbox-fresh'))
    fresh = work/'Fresh installation/CyHub'
    run(setup, '--silent', '--dir', fresh)
    assert receipt(fresh)['version'] == version and receipt(fresh)['install_dir'] == fresh.as_posix()
    files = keep_data(fresh)
    engine(fresh, 'verify')
    mcp(fresh)
    smoke(fresh, 'fresh')
    remove(fresh)
    preserved(files)
    checks.append('Fresh native setup, six default tools, documentation, embedded API chain, GUI smoke and data retention')

    # Real update from the previously published version, including hash refusal.
    env = dict(base_env, CYI_SANDBOX=str(work/'sandbox-upgrade'))
    installed = work/'Upgrade installation/CyHub'
    run(old_setup, '--silent', '--dir', installed)
    assert receipt(installed)['version'] == old_version
    files = keep_data(installed)
    engine(installed, 'check', expected=(100,))
    payload = feed/meta['assets'][platform]['payload']['file']
    original = payload.read_bytes()
    before = (installed/'_cyinstall/app-install.json').read_bytes()
    tampered = bytearray(original)
    tampered[len(tampered)//2] ^= 1
    payload.write_bytes(tampered)
    try:
        status, output = engine(installed, 'update', '--download-only', expected=None)
        assert status not in (0,100,102) and any(word in output.lower() for word in ('hash','digest','sha256','integrity'))
        assert (installed/'_cyinstall/app-install.json').read_bytes() == before
    finally:
        payload.write_bytes(original)
    engine(installed, 'update', '--download-only', expected=(102,))
    engine(installed, 'update', '--apply')
    assert receipt(installed)['version'] == version and receipt(installed)['install_dir'] == installed.as_posix()
    preserved(files)
    engine(installed, 'verify')
    engine(installed, 'startup')
    mcp(installed)
    engine(installed, 'confirm')
    smoke(installed, 'updated')
    remove(installed)
    preserved(files)
    checks.append(f'{old_version} to {version}: check, reject tampering, prepare/apply, same directory/data, startup confirmation and new default capabilities')

    # Independent startup-failure rollback without altering healthy upgrade state.
    env = dict(base_env, CYI_SANDBOX=str(work/'sandbox-rollback'))
    rollback = work/'Rollback installation/CyHub'
    run(old_setup, '--silent', '--dir', rollback)
    files = keep_data(rollback)
    engine(rollback, 'update', '--apply')
    assert receipt(rollback)['version'] == version
    for _ in range(5):
        status, _ = engine(rollback, 'startup', expected=(0,103))
        if status == 103: break
    assert status == 103, 'Startup failure did not request rollback'
    engine(rollback, '--yes', 'rollback')
    assert receipt(rollback)['version'] == old_version
    engine(rollback, 'verify')
    preserved(files)
    remove(rollback)
    preserved(files)
    checks.append('Repeated unconfirmed startup requests rollback; real previous version and user data restored')

    env = dict(base_env, CYI_SANDBOX=str(work/'sandbox-portable'))
    portable = work/'portable'
    with zipfile.ZipFile(current/meta['assets'][platform]['portable']['file']) as bundle:
        for member in bundle.infolist():
            target = (portable/member.filename).resolve()
            assert target.is_relative_to(portable.resolve())
            bundle.extract(member, portable)
            if not windows and not member.is_dir(): target.chmod(member.external_attr>>16&0o777 or 0o644)
    moved = work/'Portable moved'
    assert portable.resolve().is_relative_to(work) and moved.resolve().is_relative_to(work)
    portable.rename(moved)
    assert receipt(moved)['portable'] and receipt(moved)['install_dir'] == '.'
    engine(moved, 'verify')
    mcp(moved)
    smoke(moved, 'portable')
    checks.append('Complete portable archive verifies, serves MCP and starts after moving its directory')
    if not windows:
        deb = current/meta['assets'][platform]['deb']['file']
        status, info = run('dpkg-deb', '--field', deb, 'Version', 'Architecture')
        assert version in info and 'amd64' in info
        extracted = work/'deb-extracted'
        run('dpkg-deb', '--extract', deb, extracted)
        mcp(extracted/'opt/mrmybal.cyhub')
        checks.append('Debian metadata, extracted layout, executable permissions and default MCP verified without system installation')
    report = {'platform':platform,'version':version,'previousVersion':old_version,'checks':checks,'commands':events}
    (work/'report.json').write_text(json.dumps(report,indent=2)+'\n', encoding='utf-8')
    print(json.dumps({'platform':platform,'version':version,'checks':checks},indent=2))


if __name__ == '__main__':
    main()
