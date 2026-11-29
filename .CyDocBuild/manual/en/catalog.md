---
id: catalog
title: Catalog
description: Find projects by name, description, or category and add your own entries.
section: User guide
parent: overview
order: 3
previous: installation
next: updates#detect
revision: 5
---

## Find a project {#search}

Choose **Projects** or a category, and switch between **List** and **Cards** in the toolbar. Search by name, description or repository. The search matches both English and French descriptions, including accented words typed without accents.

Select a project to see its complete GitHub description, README, showcase link and available screenshots, and release notes. **VR applications** lists desktop tools. **Unreal plug-ins** and **VR plug-ins** offer release downloads or source archives.

Choose **MCP Skills** to see projects with an integration guide. Each guide can be opened or copied from the project panel. See [MCP and skills](doc:mcp).

## Pick a view {#views}

| View | Use it to… |
| --- | --- |
| Projects or a category | Discover projects, including those not installed. |
| Installed apps | Review detected installations and use **Scan again** after a change. |
| Updates | Check installed projects for newer versions. |
| MCP Skills | Find bundled integration guides. |

The action shown on a project depends on its distribution and detected installation. An application with a verified manifest uses CyInstaller; a library or SDK uses Git. A repository link alone does not mean an installable package exists. See [installation workflows](doc:updates#workflow).

## Add a project {#customize}

Edit `catalog.json` in the package with the app closed. Use a stable lowercase `id`, a `name`, a `category` and a `description`. Add `descriptionEn` to supply an English translation. If available, set `repo` to the GitHub owner and repository separated by a slash. To associate an icon, place a PNG named after the project ID in `assets/icons`. To associate a guide, set `skill` to its folder name under `skills`.

For a managed Windows x64 package, use `windowsX64.asset` for the release asset name and `windowsX64.entry` for the executable path inside the ZIP or the local name of a portable EXE or wheel. The variable `{version}` expands from the release tag. Set `includePrerelease` to `true` if the project tracks prereleases.

To update the catalog used by the Windows service, run the installer again from the package with the modified catalog.
