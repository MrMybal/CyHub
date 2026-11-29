# CyHub release integration

CyHub 0.4.2 uses CyInstaller 0.1.0 from its public release, with explicit `signing.mode: github`. There is no signing key, `--key`, external verifier or Actions dependency. `engine.lock.json` records the official archive and executable hashes. Verify an archive before extraction/execution; both packaging scripts recheck the supplied CLI/UI hashes.

The canonical `cyinstaller.json` describes Windows/Linux x64 and their portable variants. `cyinstaller-linux.json` is an identical compatibility input. Keep the identity `mrmybal.cyhub`. Installed copies retain their SDL preference/data paths. Linux's existing XDG preference directory is also declared as an extra configuration path. Portable copies resolve the generated local receipt and use `UserData/config`, `UserData/data`, `UserData/cache` and `UserData/logs` without a global registration. The engine generates `_cyinstall/`; application payloads must not contain a fabricated engine or receipt.

Build with the CMake dependency revisions in the project. Windows uses the compiler's app-local Microsoft C++ runtime and libcurl with a TLS backend. Supply `-CurlNotice` when the libcurl notice differs from the SDK notice. Keep complete dependency notices. Linux packages target Ubuntu 24.04-compatible x64; `.deb` uses verified local APT installation and declares no publisher APT repository.

Run from the repository root with the appropriate, hash-verified engines:

```powershell
./scripts/Build-CyHubInstaller.ps1 -BuildDirectory build/windows -CyInstall build/tools/cyinstall-win-x64/cyinstall.exe -OutputDirectory dist/cyinstaller/0.4.2/windows
```

```sh
bash scripts/Build-CyHubInstaller.sh build/linux build/tools/cyinstall-linux-x64/cyinstall dist/cyinstaller/0.4.2/linux
```

The engines must run on their own OS/architecture. A compatible previous GitHub-mode `update.json` may be supplied for history. Do not supply the old Ed25519 update as an ordinary mode downgrade. Merge the two platform outputs with `scripts/Merge-CyHubRelease.py`: it requires matching identity, version, manifest hash and GitHub policy, combines platform assets, and regenerates the unkeyed update metadata and checksums. Publish the entire merged set, including both complete portable archives and their portable payloads, native setups, `.deb`, engines, manifest, metadata and SHA256SUMS.

Public CyHub releases through 0.4.0 used legacy setup/ZIP distribution. Locally distributed 0.4.1 Ed25519 metadata is retained in `legacy/0.4.1/`; these are public trust documents, not private keys. Such an installed trust policy refuses an ordinary update to GitHub mode. Test and document a manual uninstall keeping configuration/data followed by the new setup; never weaken its stored trust policy. Unmanaged portable copies require a fresh portable extraction and explicit transfer of wanted user files. See the bilingual human manual's `installation#github-mode` section.

Run native CTest, real package install/update/tamper/rollback tests, portable move/isolation tests, `.deb` checks, offline CyDoc validation and Gitleaks before publication. Keep test environments/reports in ignored private build directories. Inspect workflows before pushing and publish locally with `[skip ci]` commits; never start GitHub Actions for this process.
