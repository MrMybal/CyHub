# CyHub 0.4.2

[Français](VERSION.fr.md) · [README](README.md)

**Status:** In development. Windows x64 and Linux x64 preview.

[Downloads](https://github.com/MrMybal/CyHub/releases/tag/v0.4.2)

## Changes

- CyInstaller 0.1.0 in explicit GitHub mode: public GitHub, HTTPS and SHA-256, without a publisher signature or signing key.
- Windows offline setup and complete portable archive; Linux `.run`, local `.deb` and complete portable archive. Portable payloads and matching engines accompany the release.
- Portable settings, downloads and source checkouts stay under the copy's `UserData` folder. Its local updater works after moving the complete folder and preserves data during updates and rollback.
- Separate Windows portable instances and installed settings; portable copies do not register Windows sign-in launch.
- Catalog of 62 projects, including 31 published CyInstaller application declarations and the CyTools applications; current CyMCPHub 0.3.5 manifest and Windows/Linux packages.
- Corrected 0.4.2 packaging proposes the CyHub folder and preserves directory choice, reusing the exact validated native binaries. Existing installations keep their registered path.
- Bilingual CyDoc 0.2.0 manual, first-project tutorial, troubleshooting, MCP diagram and installation workflow graph.
- Existing local HTTP/stdio MCP, Windows tray and legacy package service remain available.

## Migration and limits

An older Ed25519/root installation refuses an ordinary downgrade to GitHub mode. Back up data, uninstall the old installation keeping configuration/data, then use the new offline setup. See [the full migration guide](Documentation/Documentation.html#/en/installation/github-mode). Old unmanaged portable archives require a new portable extraction and explicit transfer of wanted settings/data.

Online checks need public release assets and follow GitHub limits. Windows installation scanning and the legacy service remain Windows features. The `.deb` uses APT on a verified local package; no publisher APT repository is configured. Builds target Windows x64 and Ubuntu 24.04-compatible Linux x64; macOS and ARM are not distributed.
