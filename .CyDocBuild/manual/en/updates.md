---
id: updates
title: Installations and updates
description: Update apps through CyInstaller and library checkouts through Git.
section: User guide
parent: overview
order: 4
previous: catalog
next: mcp
revision: 8
---

Use the distribution supported by each project. CyInstaller installs verified applications; Git manages library and SDK sources. Older compatible Windows packages use CyHub's own queue.

## Choose an installation workflow {#workflow}

The graph links each project type to the relevant instructions. Select a node to read its role or open **Text view: nodes and connections** to browse the same information without moving the canvas.

```graph
{"id":"project-workflow","title":"From a project to its installation","nodes":[{"id":"project","title":"Catalog project","description":"Open a project's details and identify the action offered.","x":0,"y":160,"outputs":[{"id":"app","label":"Managed app","type":"exec"},{"id":"source","label":"Library / SDK","type":"exec"},{"id":"legacy","label":"Older Windows package","type":"exec"}],"link":"doc:catalog#search"},{"id":"installer","title":"CyInstaller","description":"Install or update an app with a verified release for your platform.","x":340,"y":0,"inputs":[{"id":"in","label":"App","type":"exec"}],"link":"doc:updates#install"},{"id":"git","title":"Git sources","description":"Clone a library or advance a clean checkout by fast-forward.","x":340,"y":180,"inputs":[{"id":"in","label":"Source project","type":"exec"}],"link":"doc:updates#git-sources"},{"id":"legacy","title":"CyHub queue","description":"Queue compatible legacy Windows packages; the optional service handles shared installations.","x":340,"y":360,"inputs":[{"id":"in","label":"Legacy package","type":"exec"}],"link":"doc:updates#legacy"}],"links":[{"from":["project","app"],"to":["installer","in"]},{"from":["project","source"],"to":["git","in"]},{"from":["project","legacy"],"to":["legacy","in"]}]}
```

## Find installed apps {#detect}

CyHub reads CyInstaller receipts on Windows and Linux, including receipts created by offline setups. On Windows it also scans app registrations, shortcuts and common installation folders. The **Installed apps** view shows matching catalog projects and how CyHub found them.

Use **Scan again** after installing or removing an app. For a portable app stored in another folder, put a shortcut to its executable in the Start menu or on the desktop. An app can appear with **Version unknown** if Windows provides no usable version.

## Check releases {#check}

CyInstaller checks for verified updates to its installed apps. Set the startup check in **Settings**, use **Check for updates** for installed projects, or choose **Check with CyInstaller** from a managed app's card. Other supported apps can still show their GitHub release.

Release checks follow GitHub API limits. The bundled catalog contains public GitHub repositories.

## Install or update {#install}

For an app with a CyInstaller manifest, choose **Install with CyInstaller** or **Update with CyInstaller**. An online install needs the verified release assets for your platform. You can also run the publisher's offline setup separately and use **Scan again** to detect it.

### First managed application {#signed-app}

Have a CyInstaller-managed CyHub installation and a network connection ready. The selected app must publish a verified release for your platform.

```steps
{"items":[{"title":"Open the installer","body":"Choose **Install with CyInstaller** on the app's card and review the installation in its wizard.","result":"CyInstaller shows the selected app and installation options.","troubleshooting":"If there is no compatible manifest or verified package, see [unavailable installation](doc:troubleshooting#install)."},{"title":"Complete and detect","body":"Accept the installation in CyInstaller. Return to **Installed apps** in CyHub and use **Scan again**.","result":"The app appears with its CyInstaller installation and version."},{"title":"Check and open","body":"Use **Check with CyInstaller**. If an update is offered, choose **Update with CyInstaller** and complete the wizard. Use **Open application** to start the installed app.","result":"The card reports the installed version after a scan and opens that installation."}]}
```

## Older Windows packages {#legacy}

**Install selected** remains available for compatible legacy Windows packages. Select their checkboxes and use the toolbar action to queue them. [CyHub Updater](doc:installation#service) can manage their shared installations. This queue is separate from the CyInstaller wizard.

## Get library sources {#git-sources}

Choose **Open repository** to visit GitHub. With Git installed, **Clone with Git** makes a local copy under CyHub's user data folder. **Check Git remote** compares commits. **Update Git checkout** requires a clean working tree and advances the tracked branch only by fast-forward.

Use **Open folder** after cloning to inspect the checkout under `Sources/<project-id>`. Git checks compare commits rather than application release numbers. Commit or stash local edits before updating; if the branch has diverged or no longer tracks `origin`, resolve it with your Git tools first. See [Git troubleshooting](doc:troubleshooting#git).

## Set up Vidz Extracteur {#browser-extension}

Open **Vidz Extracteur** in the catalog and choose a browser. CyHub downloads the latest compatible GitHub package, verifies its SHA-256 and opens the extension manager of the installed browser. Use the copy button to paste the prepared path into the browser's file picker.

- **Chrome and Edge.** Turn on **Developer mode**, choose **Load unpacked** and select the folder prepared by CyHub.
- **Firefox.** In **This Firefox**, choose **Load Temporary Add-on** and select the prepared XPI. The current XPI is unsigned and stays loaded until Firefox restarts.

On other platforms, open the [Vidz Extracteur release](https://github.com/MrMybal/VidzExtractor/releases/latest) to download the package.
