"""Check same-version CyHub repackaging with real setups and isolated CyInstaller state."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import time
import zipfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--original', required=True, type=Path)
    parser.add_argument('--corrected', required=True, type=Path)
    parser.add_argument('--work', required=True, type=Path)
    args = parser.parse_args()
    old, new, work = args.original.resolve(), args.corrected.resolve(), args.work.resolve()
    work.mkdir(parents=True, exist_ok=False)
    windows = os.name == 'nt'
    target = 'win-x64' if windows else 'linux-x64'
    exe = 'CyHub.exe' if windows else 'CyHub'
    cli = 'cyinstall.exe' if windows else 'cyinstall'
    setup_name = 'CyHub-0.4.2-' + target + ('-setup.exe' if windows else '-setup.run')
    old_manifest = json.loads((old/'cyinstaller.json').read_bytes())
    manifest = json.loads((new/'cyinstaller.json').read_bytes())
    expected = json.loads(json.dumps(old_manifest))
    for scope, path in expected['install']['default_dir'].items():
        parent, name = path.rsplit('/', 1)
        assert name == 'CyHub-CyInstaller'
        expected['install']['default_dir'][scope] = parent + '/CyHub'
    assert manifest == expected, 'Only the installation folder defaults may change the application contract'
    assert manifest['app']['name'] == 'CyHub' and manifest['app']['id'] == 'mrmybal.cyhub'
    assert manifest['install']['allow_custom_dir'] is True
    for folder in (old, new):
        for line in (folder/'SHA256SUMS.txt').read_text(encoding='utf-8').splitlines():
            sha, name = line.split(None, 1)
            assert hashlib.sha256((folder/name.strip()).read_bytes()).hexdigest() == sha
        assert json.loads((folder/'update.json').read_bytes())['version'] == '0.4.2'
    with zipfile.ZipFile(old/f'CyHub-0.4.2-{target}.zip') as archive:
        binaries = {name: archive.read(name) for name in archive.namelist()
                    if not name.endswith('/') and archive.open(name).read(4).startswith((b'MZ', b'\x7fELF'))}
    for suffix in ('.zip', '-portable.zip', '-portable-payload.zip'):
        with zipfile.ZipFile(new/f'CyHub-0.4.2-{target}{suffix}') as archive:
            assert all(archive.read(name) == data for name, data in binaries.items())
    checks = ['Application version, identity, trust, user-data paths and every native binary preserved']
    env = dict(os.environ, CYI_SANDBOX=str(work/'sandbox'), CYI_RELEASES_DIR=str(work/'feed'),
               SDL_VIDEODRIVER='dummy', SDL_RENDER_DRIVER='software')
    feed = work/'feed/MrMybal/CyHub/v0.4.2'
    shutil.copytree(new, feed)
    log_index = 0

    def run(program, *parts, expected=0, timeout=100):
        nonlocal log_index
        result = subprocess.run([str(program), *map(str, parts)], env=env, capture_output=True, timeout=timeout)
        text = result.stdout.decode('utf-8', errors='replace') + result.stderr.decode('utf-8', errors='replace')
        log_index += 1
        (work/f'command-{log_index:02}.log').write_text(text, encoding='utf-8')
        assert result.returncode == expected, (str(program), parts, result.returncode, text[-5000:])
        return [json.loads(line) for line in text.splitlines() if line.startswith('{')]

    def engine(directory, *parts, expected=0):
        events = run(directory/'_cyinstall'/cli, '--json', '--non-interactive', *parts, expected=expected)
        return next(item for item in reversed(events) if item.get('type') == 'result')

    def receipt(directory):
        return json.loads((directory/'_cyinstall/app-install.json').read_bytes())

    def wait_removed(directory):
        for _ in range(150):
            if not directory.exists():
                return
            time.sleep(.1)
        raise AssertionError('The uninstaller helper did not finish removing ' + str(directory))

    def smoke(directory, label):
        prefs = work/'smoke-settings.json'
        prefs.write_text(json.dumps({'language': 'fr', 'checkOnStart': False, 'startWithWindows': False}))
        screenshot = work/(label+'.bmp')
        run(directory/exe, '--smoke', screenshot, prefs)
        assert screenshot.stat().st_size > 10000

    def check_integrations(directory):
        sandbox = work/'sandbox'
        if windows:
            import winreg
            key_path = r'Software\CyInstaller-Sandbox\HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\mrmybal.cyhub'
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, key_path) as key:
                assert winreg.QueryValueEx(key, 'DisplayName')[0] == 'CyHub'
                assert Path(winreg.QueryValueEx(key, 'InstallLocation')[0]).resolve() == directory.resolve()
            shortcuts = list(sandbox.rglob('CyHub.lnk'))
            assert shortcuts
            for shortcut in shortcuts:
                literal = str(shortcut).replace("'", "''")
                command = "$s = New-Object -ComObject WScript.Shell; [Console]::Write($s.CreateShortcut('" + literal + "').TargetPath)"
                result = subprocess.run(['powershell.exe', '-NoProfile', '-NonInteractive', '-Command', command], capture_output=True, check=True)
                assert Path(result.stdout.decode('utf-8').strip()).resolve() == (directory/exe).resolve()
        else:
            shortcuts = list(sandbox.rglob('*.desktop'))
            assert shortcuts
            for shortcut in shortcuts:
                content = shortcut.read_text(encoding='utf-8')
                assert 'Name=CyHub\n' in content
                command = next(line[5:] for line in content.splitlines() if line.startswith('Exec='))
                assert Path(shlex.split(command)[0]).resolve() == (directory/exe).resolve()

    setup = new/setup_name
    if not windows:
        setup.chmod(0o755)
    occupied = work/'occupied/CyHub'
    occupied.mkdir(parents=True)
    (occupied/'my-file.txt').write_text('preserve this unrelated file')
    result = subprocess.run([str(setup), '--silent', '--dir', str(occupied)], env=env, capture_output=True, timeout=100)
    assert result.returncode != 0 and (occupied/'my-file.txt').read_text() == 'preserve this unrelated file'
    assert not (occupied/'_cyinstall').exists()
    checks.append('Occupied destination refused without changing user files')

    default = work/'sandbox'/('LocalAppData/Programs/CyHub' if windows else 'home/.local/opt/CyHub')
    for label, destination, parts in [('default', default, []), ('custom', work/'Choix utilisateur/Applications/CyHub', ['--dir', work/'Choix utilisateur/Applications/CyHub'])]:
        run(setup, '--silent', *parts)
        assert receipt(destination)['install_dir'] == destination.as_posix()
        check_integrations(destination)
        engine(destination, 'verify')
        smoke(destination, label)
        config, data = [Path(receipt(destination)['paths'][key]) for key in ('config', 'data')]
        for folder in (config, data):
            assert folder.resolve().is_relative_to(work)
            folder.mkdir(parents=True, exist_ok=True)
            (folder/'keep.txt').write_text('preserve configuration and projects')
        engine(destination, 'check')
        response = engine(destination, 'update', '--apply')
        assert response['status'] == 'up_to_date' and receipt(destination)['install_dir'] == destination.as_posix()
        engine(destination, '--yes', 'uninstall')
        wait_removed(destination)
        assert all((folder/'keep.txt').read_text() == 'preserve configuration and projects' for folder in (config, data))
        checks.append(label + ' setup: start, shortcuts/uninstall name, update check and uninstall/data retention')

    old_setup = old/setup_name
    if not windows:
        old_setup.chmod(0o755)
    legacy = default.with_name('CyHub-CyInstaller')
    run(old_setup, '--silent')
    assert receipt(legacy)['install_dir'] == legacy.as_posix()
    before = (legacy/'_cyinstall/app-install.json').read_bytes()
    engine(legacy, 'check')
    engine(legacy, 'update', '--apply')
    assert (legacy/'_cyinstall/app-install.json').read_bytes() == before
    assert not default.exists()
    checks.append('An existing suffixed installation is neither renamed nor relocated by a same-version check/update')
    engine(legacy, '--yes', 'uninstall')
    wait_removed(legacy)
    run(setup, '--silent')
    assert receipt(default)['install_dir'] == default.as_posix()
    assert all((folder/'keep.txt').read_text() == 'preserve configuration and projects' for folder in (config, data))
    smoke(default, 'relocated')
    engine(default, 'verify')
    engine(default, '--yes', 'uninstall')
    wait_removed(default)
    checks.append('Supported uninstall/reinstall relocates to CyHub while preserving configuration and data')

    portable = work/'portable'
    with zipfile.ZipFile(new/f'CyHub-0.4.2-{target}-portable.zip') as archive:
        for member in archive.infolist():
            archive.extract(member, portable)
            if not windows and not member.is_dir():
                (portable/member.filename).chmod((member.external_attr >> 16) & 0o777 or 0o644)
    moved = work/'Portable moved'
    shutil.move(portable, moved)
    engine(moved, 'verify')
    smoke(moved, 'portable')
    assert receipt(moved)['portable'] and receipt(moved)['install_dir'] == '.'
    checks.append('Regenerated complete portable verifies and starts after moving its folder')
    report = {'platform': target, 'version': '0.4.2', 'nativeBinariesUnchanged': len(binaries), 'checks': checks}
    (work/'report.json').write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
