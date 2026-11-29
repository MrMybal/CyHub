---
id: overview
title: CyHub
description: Choose a starting point for projects, installations, updates and MCP guides.
section: User guide
order: 0
previous:
next: quickstart
revision: 6
---

CyHub brings applications, libraries, SDKs and extensions into a searchable desktop catalog. It helps you find a project, inspect its release and choose the appropriate way to install it or get its sources. MCP skills explain how to connect compatible projects to an AI client.

## Start here {#start}

- [Find your first project, step by step](doc:quickstart).
- [Install and launch CyHub](doc:installation#launch).
- [Find a project and check its GitHub release](doc:catalog#search).
- [Install, update and open a managed project](doc:updates#install).
- [Connect an AI client and find a project skill](doc:mcp#connect).
- [Solve an installation, update or connection problem](doc:troubleshooting).

## The workspace {#workspace}

The sidebar selects a category or a view such as **Installed apps**, **Updates** or **MCP Skills**. The toolbar switches between **List** and **Cards** and checks versions. Select a project to open its details, available actions and MCP guide.

```image
{"id":"catalog","src":"assets/catalog.png","alt":"CyHub catalog in List mode with project descriptions and a compact action toolbar","controls":"minimal"}
```

CyHub starts in English. Open **Settings → Language** to switch to French. Your preference is saved for the next launch.

Open this manual with **Help** or **F1**. It opens in the selected language.

## Choose the right workflow {#workflows}

| You want to… | Start with… | What happens |
| --- | --- | --- |
| Install or update a desktop app | [CyInstaller](doc:updates#install) | A verified package is installed after you accept its wizard. |
| Work with a library or SDK | [Git sources](doc:updates#git-sources) | A source checkout is created or advanced on its tracked branch. |
| Install an older compatible Windows package | [Legacy packages](doc:updates#legacy) | CyHub queues the package; the optional Windows service can manage shared installations. |
| Connect tools to an AI client | [MCP and skills](doc:mcp) | The client can read the catalog and project guides. |

The catalog is readable locally. GitHub descriptions, release checks, online installations and Git remote operations need a network connection. Reading this manual and the bundled skills does not.

## Read and navigate this manual {#manual}

Use the page tree for topics and **Previous / Next** for the guided path. Search at the top, or press **Ctrl+K**, to find a task or error message. Changing the manual language keeps the current page and section.

Enlarge screenshots or diagrams inside the reader, then press **Escape** to return. Diagrams also have a text explanation. The [workflow graph](doc:updates#workflow) offers a searchable text view; use **Explore graph** only when you want to pan or zoom it. **My space** stores bookmarks and notes in this browser profile.

## License {#license}

CyHub is licensed under GNU GPL version 3 (`GPL-3.0-only`) and is provided without warranty under that license. The Windows package includes the license in the `LICENSE` file beside `CyHub.exe`. Notices for bundled components are in `licenses/` and `Documentation/DocData/`.
