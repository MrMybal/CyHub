# CyHub changelog

## 0.4.2 - 2026-11-29

- Repackage the same validated binaries with the normal CyHub installation folder and a selectable destination; existing installations retain their registered location.
- Use CyInstaller 0.1.0 in explicit GitHub mode, with HTTPS and SHA-256 and no signing key.
- Add complete Windows/Linux portable distributions, per-copy data and updater state, Linux `.run` and `.deb` packages without a publisher APT repository.
- Preserve startup confirmation, graceful shutdown, update relaunch and rollback; isolate portable instances and reject data paths outside their folder.
- Refresh 31 published CyInstaller catalog entries, including CyMCPHub 0.3.5 and the CyTools apps, and retain Git delivery for libraries and SDKs. Keep legacy release links where CyInstaller assets are not published.
- Update the English/French offline manual and describe the reinstall needed for earlier Ed25519 installations.

## 0.4.1 - 2026-11-26

- CyInstaller installs and updates CyHub through signed releases.
- CyMCPSDK 0.7.5 adds local HTTP discovery and selectable access profiles. Free is the default.
- Windows notification area, launch at sign-in and a title bar integrated into CyHub.
- Public project catalog refresh and browser setup for Vidz Extracteur.
