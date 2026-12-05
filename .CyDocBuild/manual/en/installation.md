---
id: installation
title: Installation
description: Install CyHub, choose settings and manage its own updates on Windows or Linux.
section: User guide
parent: overview
order: 2
previous: quickstart
next: catalog
revision: 13
---

## Launch CyHub {#launch}

Download the setup for your system from the [CyHub releases](https://github.com/MrMybal/CyHub/releases). Use the Windows x64 offline setup or the Linux x64 `.run` package when available for that release.

```steps
{"items":[{"title":"Install on Windows","body":"Run `*-win-x64-setup.exe` and choose installation for your account or all users. Launch **CyHub** from the Start menu.","result":"The catalog opens. CyInstaller has registered this installation for verified updates.","troubleshooting":"If the app fails to open, check the runtime below and the [startup guide](doc:troubleshooting#startup)."},{"title":"Choose your settings","body":"Open **Settings** to choose the language, download folder and startup version checks.","result":"The interface uses your chosen language and retains the setting after restarting."}]}
```

The proposed installation folder is **CyHub**. Windows and Linux `.run` setups let you choose another folder or parent directory with the permissions required by the selected scope; Program Files is not required. The native `.deb` keeps its package-owned location under `/opt/mrmybal.cyhub`.

The app uses the [Microsoft Visual C++ x64 runtime](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist). For portable use, choose the complete **portable ZIP**, described below. The Windows distribution includes the Microsoft C++ runtime files. The offline setup installs the CyInstaller engine and registers CyHub for verified updates.

## Linux x64 {#linux}

Make the downloaded setup executable, then run it from a terminal:

```sh
chmod +x CyHub-0.4.3-linux-x64-setup.run
./CyHub-0.4.3-linux-x64-setup.run
```

CyInstaller defaults to your user account and adds CyHub to the application menu. Open it there. Use the exact filename of your download if it differs. The Windows tray and CyHub Updater service described below apply to Windows.

## Notification area and Windows sign-in {#tray}

CyHub starts in the Windows notification area when you sign in. Use **Open CyHub**, **Hide CyHub**, or **Quit CyHub** from the icon's menu. **Settings** lets you disable the tray icon or sign-in launch and choose whether closing the window leaves CyHub running.

When automatic checks are enabled, CyHub asks CyInstaller to check its own version and checks GitHub for catalog apps. It sends a notification when it first finds a newer version. Click the Windows notification to open CyHub. Disable sign-in launch before moving or deleting a portable copy.

## Optional Windows service for older packages {#service}

CyHub Updater is the optional Windows service for shared legacy catalog packages. You do not need it for CyInstaller-managed updates to CyHub or other apps. To install this service from a package that includes the scripts, run `Install-CyHub.ps1` from an administrator PowerShell x64 window.

The sidebar shows **Service running** when CyHub Updater is running. The update service uses the Windows LocalService account. It continues a requested update after the app window closes.

Run `Uninstall-CyHubService.ps1` as administrator to remove the service. The app, catalog and managed versions stay in their existing folders.

## Update CyHub itself {#upgrade}

An existing GitHub-mode CyHub 0.4.2 installation can update normally to 0.4.3 through CyInstaller, retaining its registered directory and user data.

1. Click **Check CyHub** below the version in the sidebar. CyInstaller checks the verified release metadata.
2. Click **Update CyHub** to open CyInstaller. It verifies, installs and relaunches the app after you accept.
3. CyHub confirms its restart after initialization. CyInstaller can offer a rollback after failed starts.

**Expected result:** CyHub reopens and shows the new version in its sidebar. If **Get CyInstaller setup** appears instead of the check action, follow the migration instructions below.

## Migrate from Inno Setup or a portable copy {#migration}

Quit the old CyHub, including its notification-area instance. Back up its settings and user files outside the program folder. If the normal **CyHub** destination is occupied by an Inno Setup installation, run its verified uninstaller first, keeping configuration and data. Check that the destination is available before running the CyInstaller offline setup with the same Windows scope. Keep unrelated user files; adding an installer suffix does not resolve an occupied destination.

CyHub continues to use the existing Windows preferences and per-user data directories. Back up custom catalog entries and user data before migration. Legacy program files remain in their original folder. Keep the CyHub Updater service if it manages shared catalog packages.

An existing CyInstaller installation keeps its registered folder, including an older `CyHub-CyInstaller` location. Changing the proposed folder does not relocate it. To change its location, back up user files, quit CyHub, uninstall **keeping configuration and data**, wait for uninstallation to finish, then install in an available **CyHub** folder with the same scope and trust policy. Check the restored settings before removing the backup. Do not rename an installed folder or edit its receipt or registry paths. Complete portable copies retain the separate move behavior described below.

The corrected 0.4.2 packages reuse the same application binaries and version. A normal update check therefore does not offer a newer version or move an existing installation. To adopt the corrected package now, use the controlled reinstall above.

## Portable copies {#portable}

Extract the complete `CyHub-0.4.3-win-x64-portable.zip` or `CyHub-0.4.3-linux-x64-portable.zip` into its own folder. Launch `CyHub.exe` on Windows or `CyHub` on Linux. Keep `_cyinstall/` and `CyInstallerUpdate` with the app. These files and the portable receipt are supplied by the archive.

Settings live in `UserData/config`; downloads, Git sources and managed project data live in `UserData/data`. The copy uses its own updater and keeps these folders during updates and rollback. You can move the complete folder before or after an update. Another portable copy and an installed CyHub keep their own settings. Windows sign-in registration is reserved for installed copies.

Use **Check CyHub** and **Update CyHub**, or the bundled **CyInstallerUpdate**, to update this copy directly. Close normally when the updater asks; closing the update dialog with **Later** leaves CyHub running. After restart, CyHub displays the previous version and confirms successful initialization.

## Linux Debian package {#debian}

On Ubuntu 24.04 x64 or a compatible system, install the downloaded local package:

```sh
sudo apt install ./CyHub-0.4.3-linux-x64.deb
```

No publisher APT repository is added. CyHub checks and downloads updates through its own CyInstaller engine; applying a package update uses APT on the verified local `.deb` and requests administrator rights. A `.run` installation keeps its existing CyInstaller installation format.

## GitHub mode and older trust policies {#github-mode}

CyHub 0.4.3 uses CyInstaller's **GitHub mode**: the configured public repository, HTTPS and SHA-256 checks provide the distribution checks. This release has no publisher signature or signing key. Catalog applications retain their publishers' individual trust policies.

The preview follows the **beta** channel. Installed settings remain in the existing Windows AppData folders or Linux XDG data folder. Updating does not move them into a portable profile.

An installation that previously adopted Ed25519 or a root authority refuses an ordinary update to GitHub mode. This includes locally distributed CyHub 0.4.1 Ed25519 builds. Back up the CyHub configuration and data outside the program folder, quit CyHub and its tray instance, then uninstall that old installation **keeping configuration and data**. Run the new offline setup in the same scope, using an empty destination. Verify the settings before removing the backup. Do not delete or edit trust records to bypass the refusal. Older Inno Setup copies use the separate-folder migration above.

For an older unmanaged portable ZIP, extract the new portable archive into a distinct folder and copy only the wanted CyHub settings into `UserData/config/settings.json`, and wanted project/source files into `UserData/data`. Keep the original copy until you have checked the result.
