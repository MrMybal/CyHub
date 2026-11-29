# CyHub release integration

CyHub 0.4.2 uses CyInstaller 0.1.0 from its public release, with explicit `signing.mode: github`. There is no signing key, `--key`, external verifier or Actions dependency. `engine.lock.json` records the official archive and executable hashes. Verify an archive before extraction/execution; both packaging scripts recheck the supplied CLI/UI hashes.

The canonical `cyinstaller.json` describes Windows/Linux x64 and their portable variants. `cyinstaller-linux.json` is an identical compatibility input. Keep the identity `mrmybal.cyhub`. Installed copies retain their SDL preference/data paths. Linux's existing XDG preference directory is also declared as an extra configuration path. Portable copies resolve the generated local receipt and use `UserData/config`, `UserData/data`, `UserData/cache` and `UserData/logs` without a global registration. The engine generates `_cyinstall/`; application payloads must not contain a fabricated engine or receipt.

The installation defaults are `{programs}/CyHub` and `{programfiles}/CyHub`, preserving their parent locations. Keep `app.name: CyHub` and `install.allow_custom_dir: true`; Windows and Linux `.run` users can choose a different writable location within the selected scope. The `.deb` retains `/opt/mrmybal.cyhub`. Existing installations keep their recorded directory. Relocation uses controlled uninstall/reinstall with configuration/data preserved, never a folder rename or a fabricated receipt. Follow [CyInstaller's current integration instructions](https://github.com/MrMybal/CyInstaller/blob/960b8029a94987bc4b35a4f36707170c9ca90e78/AGENTS.md).

Build with the CMake dependency revisions in the project. Windows uses the compiler's app-local Microsoft C++ runtime and libcurl with a TLS backend. Supply `-CurlNotice` when the libcurl notice differs from the SDK notice. Keep complete dependency notices. Linux packages target Ubuntu 24.04-compatible x64; `.deb` uses verified local APT installation and declares no publisher APT repository.

Run from the repository root with the appropriate, hash-verified engines:

```powershell
./scripts/Build-CyHubInstaller.ps1 -BuildDirectory build/windows -CyInstall build/tools/cyinstall-win-x64/cyinstall.exe -OutputDirectory dist/cyinstaller/0.4.2/windows
```

```sh
bash scripts/Build-CyHubInstaller.sh build/linux build/tools/cyinstall-linux-x64/cyinstall dist/cyinstaller/0.4.2/linux
```

For a packaging-only correction, reuse the validated application payloads, verify their release SHA-256, extract them without fabricating `_cyinstall/`, and refresh the affected README, scripts and offline documentation. Keep all application executables/libraries byte-identical and retain their version. The packaging scripts accept these prepared payloads without a CMake build tree:

```powershell
./scripts/Build-CyHubInstaller.ps1 -AppDirectory build/repackage/windows-app -Version 0.4.2 -CyInstall build/tools/cyinstall-win-x64/cyinstall.exe -OutputDirectory dist/repacked/windows
```

```sh
bash scripts/Build-CyHubInstaller.sh --app-dir build/repackage/linux-app --version 0.4.2 build/tools/cyinstall-linux-x64/cyinstall dist/repacked/linux
```

Regenerate all affected setups, portable archives/payloads, Debian packages, manifest, update metadata and checksums together. Compare every binary hash with the validated release. Test default and custom destinations, occupied-directory refusal, startup, same-version update behavior, uninstall/data retention and controlled relocation from an older suffixed path. Same-version repackaging does not trigger a normal version upgrade: existing users can retain their installed path or use controlled uninstall/reinstall with configuration/data preserved. A repair of the earlier package can still require its original payload hash; do not bypass that check or alter its receipt. Replace the current release assets only after validation; do not retag application binaries or generate a new application version for this correction.

The engines must run on their own OS/architecture. A compatible previous GitHub-mode `update.json` may be supplied for history. Do not supply the old Ed25519 update as an ordinary mode downgrade. Merge the two platform outputs with `scripts/Merge-CyHubRelease.py`: it requires matching identity, version, manifest hash and GitHub policy, combines platform assets, and regenerates the unkeyed update metadata and checksums. Publish the entire merged set, including both complete portable archives and their portable payloads, native setups, `.deb`, engines, manifest, metadata and SHA256SUMS.

Public CyHub releases through 0.4.0 used legacy setup/ZIP distribution. Locally distributed 0.4.1 Ed25519 metadata is retained in `legacy/0.4.1/`; these are public trust documents, not private keys. Such an installed trust policy refuses an ordinary update to GitHub mode. Test and document a manual uninstall keeping configuration/data followed by the new setup; never weaken its stored trust policy. Unmanaged portable copies require a fresh portable extraction and explicit transfer of wanted user files. See the bilingual human manual's `installation#github-mode` section.

Run native CTest, real package install/update/tamper/rollback tests, portable move/isolation tests, `.deb` checks, offline CyDoc validation and Gitleaks before publication. Keep test environments/reports in ignored private build directories. Inspect workflows before pushing and publish locally with `[skip ci]` commits; never start GitHub Actions for this process.
