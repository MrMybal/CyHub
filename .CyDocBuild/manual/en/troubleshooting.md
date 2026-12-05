---
id: troubleshooting
title: Solve a problem
description: Diagnose startup, detection, installation, Git, MCP and offline help problems.
section: User guide
parent: overview
order: 6
previous: mcp
next:
revision: 3
---

Start with the symptom below. Read the message shown on the project card before retrying: a failed network check, missing package and unknown installed version need different remedies.

## CyHub does not open, or seems to stay running {#startup}

**Check:** on Windows, look for CyHub in the notification area. Closing its window can leave it running, depending on Settings. If it never starts, check that the complete package was installed and that the Microsoft Visual C++ x64 runtime is present.

**Remedy:** choose **Open CyHub** from its tray menu. Use **Quit CyHub** before replacing a portable copy or migrating. For a missing runtime, use the link in [installation](doc:installation#launch).

**Expected result:** the catalog window opens. Set the preferred close and sign-in behavior in [Settings](doc:installation#tray).

## An installed app is missing or has an unknown version {#detection}

**Check:** clear the catalog search and open **Installed apps**. CyInstaller receipts are read on Windows and Linux. Extra registration, shortcut and folder scanning applies to Windows.

**Remedy:** use **Scan again** after installing. For a Windows portable app outside the scanned locations, add a Start-menu or desktop shortcut to its executable and scan again. A catalog match is still required.

**Expected result:** the project appears with its detection source. **Version unknown** means the app was found without a usable version; it does not establish that an update is needed. See [detection](doc:updates#detect).

## A release check fails or finds no package {#releases}

**Check:** read the card's error and open the repository to verify network access. GitHub API limits can interrupt checks. A project may have source code without a release or without a package for your platform.

**Remedy:** retry the check after the reported limit or connectivity problem clears. For a verified app, use **Check with CyInstaller**; for a library, use **Check Git remote**. Consult the publisher's release assets when the expected platform package is missing.

**Expected result:** the check shows available release or commit information, or confirms that no compatible package is published. A repository tag alone is not an installable app.

## Install or update is unavailable {#install}

**Check:** identify the action in the [workflow graph](doc:updates#workflow). **No CyInstaller manifest for this platform** and **Installation requires a published CyInstaller release** point to distribution requirements. **Install CyHub with CyInstaller to manage this application** means the engine is unavailable in this CyHub copy.

**Remedy:** use the appropriate verified setup, or [migrate CyHub](doc:installation#migration) if it is a legacy/portable installation. After running an application's offline setup, scan again. CyHub Updater is only the [optional service for legacy Windows packages](doc:installation#service).

**Expected result:** CyInstaller opens for a supported verified package. If that package is not published, use the repository/release link to follow the publisher's instructions.

## A Git clone or update stops {#git}

**Check:** confirm Git is installed and available to CyHub. Use **Open folder** on an existing checkout and inspect `git status`. Updates require a clean checkout, the expected repository and a branch tracking `origin`.

**Remedy:** commit or stash local changes using your Git tools. Resolve a diverged branch or incorrect tracking there before retrying. A clone needs a destination that does not already exist; inspect any existing folder before choosing what to do with it.

**Expected result:** **Check Git remote** compares local and remote commits. **Update Git checkout** advances only by fast-forward, without discarding local edits. See [Git sources](doc:updates#git-sources).

## The MCP client cannot connect or import guides {#mcp}

**Check:** for stdio, confirm the absolute executable path. For HTTP, keep CyHub running and copy the current URL from **Settings → Local MCP**. Its port and token change after a restart; token profiles require the current Bearer token.

**Remedy:** update the client's connection, reconnect and request `cy_tools_search` with `{"view":"categories"}`, then describe and call `projects.list` through the gateway. If CyMCPHub lacks the CyHub connector, quit it from its tray menu and reopen it from CyHub, then collect connector skills. Its generated connector selects `--legacy-tools` for the existing importer. A collected skill describes another server; connect that server separately to use its tools.

**Expected result:** the client lists CyHub projects or guides. See [connection options](doc:mcp#connect) and [access profiles](doc:mcp#local).

## Help is missing, or a page or image is blank {#help}

**Check:** the application folder must contain `Documentation/Documentation.html` and the complete `Documentation/DocData/` directory. Open that HTML directly in a browser with JavaScript enabled.

**Remedy:** restore the complete Documentation folder from the same package, keeping its structure. Use **Help / F1** again, or open the HTML manually. Clear search filters if a topic appears absent. Browser profile storage controls whether bookmarks and notes persist.

**Expected result:** the manual opens locally, both language choices are present, and screenshots and graphs work without a server or Internet connection.
