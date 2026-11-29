---
id: mcp
title: MCP and skills
description: Connect CyHub to an AI client and read a project guide.
section: User guide
parent: overview
order: 5
previous: updates
next: troubleshooting
revision: 10
---

## Connect an MCP client {#connect}

MCP lets a compatible AI client read CyHub's catalog and bundled integration guides. A skill is a Markdown guide; reading it does not connect the client to the described application's own server.

Choose one connection:

| Mode | Client configuration | Lifetime |
| --- | --- | --- |
| stdio | Absolute path to `CyHubMCP.exe` on Windows or `CyHubMCP` on Linux, in the CyHub package. | The client launches its own server process. |
| Local HTTP | The URL shown in **Settings → Local MCP**. Add a Bearer token when required by the chosen profile. | Keep the CyHub desktop app running. |

Save the connection in your client and request `list_projects` with `{ "query": "CyDoc" }`. **Expected result:** a project list containing CyDoc. Use the returned project ID in subsequent calls. If the connection fails, see [MCP troubleshooting](doc:troubleshooting#mcp).

The server uses [CyMCPSDK 0.7.5](https://github.com/MrMybal/CyMCPSDK/commit/35d2d4fd85982d3d0ba278594e85fa37f325b4f2).

- `list_projects`: projects, categories, detected installations, known versions and skill IDs.
- `check_project_update`: CyInstaller update information, Git commit comparison or GitHub release, according to the project.
- `list_project_skills`: project IDs with a bundled guide.
- `get_project_skill`: the selected project's Markdown guide.

Use an ID returned by the list methods to request an update check or a skill. The tools are read-only. CyHub also offers `search_skills` and `get_skill` for clients that import skills.

## Local HTTP and access profiles {#local}

The local MCP server listens on `127.0.0.1`. Its port is assigned at each launch. CyMCPHub can discover it through its local TCP scan. The public `/.well-known/cymcp` announcement provides the server name, version, MCP path and token requirement. It contains no tool catalogue or credentials.

| Profile | Local MCP access |
| --- | --- |
| Free (default) | No token and no added operation policy. |
| Local controlled | No token. Only read-only operations. |
| Token only | Bearer token. No added operation policy. |
| Protected | Bearer token. Only read-only operations. |

CyHub saves the selected profile and applies it immediately. For a token profile, use **Copy MCP token** in Settings and provide it to the client as a Bearer token. The token is generated at launch and kept in memory. The stdio connection remains available to clients that launch `CyHubMCP.exe`.

## Use a project skill {#skills}

Choose **MCP Skills**, select a project, and click **Read skill**. Copy the Markdown or open the corresponding `skills/<name>/SKILL.md` file from the package. Each guide describes how to find and connect to that project's own tools.

## Install and connect CyMCPHub {#companion}

[CyMCPHub](https://github.com/MrMybal/CyMCPHub) is the recommended companion for finding skills, MCP servers, CLI tools and SDKs in one place.

1. Choose **Install CyMCPHub** in the toolbar to open the CyInstaller wizard. It needs the verified package for your platform.
2. Choose **Open CyMCPHub** in CyHub. This starts CyMCPHub with the read-only **CyHub** connector.
3. In CyMCPHub, select the **CyHub** connector under **MCP servers**, then choose **Skills → Collect connector skills** to add the guides to its library.

**Expected result:** CyMCPHub's library contains the guides returned by CyHub. To use another project's tools, follow its collected guide to connect that project's server.

Choose **Check with CyInstaller** on the CyMCPHub card to look for a verified update.

If CyMCPHub is already running, quit it from its tray menu and open it again from CyHub to load the connector or use the new version. The CyMCPHub library and settings stay in its user profile.

## How the connections fit together {#connections}

```diagram
{"type":"sequence","title":"Read a project guide through CyHub","description":"The client reads the catalog and a bundled guide from CyHub. Connecting to the project's tools is a separate step described in that guide.","actors":[{"id":"client","label":"MCP client"},{"id":"hub","label":"CyHub server"},{"id":"project","label":"Project server"}],"messages":[{"from":"client","to":"hub","label":"list_project_skills"},{"from":"hub","to":"client","label":"Project IDs","reply":true},{"from":"client","to":"hub","label":"get_project_skill(id)"},{"from":"hub","to":"client","label":"Markdown guide","reply":true},{"from":"client","to":"project","label":"Connect as the guide explains"}]}
```

## Share AI models with CyModelHub {#modelhub}

[CyModelHub](https://github.com/MrMybal/CyModelHub) keeps a shared local catalog of AI models. Compatible applications can use the same files after a model has been registered or installed once.

Choose **CyModelHub** in the toolbar to open it or find its catalog card. **Read skill** explains how to connect its MCP server and look up existing models. Use CyInstaller to install or update it when its verified package is available.
