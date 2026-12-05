---
id: mcp
title: MCP and skills
description: Connect CyHub to an AI client and read a project guide.
section: User guide
parent: overview
order: 5
previous: updates
next: troubleshooting
revision: 12
---

## Connect an MCP client {#connect}

MCP lets a compatible AI client read CyHub's catalog and bundled integration guides. A skill is a Markdown guide; reading it does not connect the client to the described application's own server.

Choose one connection:

| Mode | Client configuration | Lifetime |
| --- | --- | --- |
| stdio | Absolute path to `CyHubMCP.exe` on Windows or `CyHubMCP` on Linux, in the CyHub package. | The client launches its own server process. |
| Local HTTP | The URL shown in **Settings → Local MCP**. Add a Bearer token when required by the chosen profile. | Keep the CyHub desktop app running. |

Save the connection in your client. Request `cy_tools_search` with `{"view":"categories"}`, then search `{"category":"projects"}`. Load the selected schema with `cy_tools_describe` and call `cy_tools_call` with `{"name":"projects.list","arguments":{"query":"CyDoc"}}`. **Expected result:** a project list containing CyDoc. Use the returned project ID in subsequent calls. If the connection fails, see [MCP troubleshooting](doc:troubleshooting#mcp).

The server uses [CyMCPSDK 0.8.0](https://github.com/MrMybal/CyMCPSDK/commit/721df76c33e49d7d7b05bb55dc388e2b2207184b). Its discovery, call, resource and embedded JavaScript tools keep application schemas out of the initial tool list. The `projects` category contains two functions and `skills` contains four:

- `projects.list`: projects, categories, detected installations, known versions and skill IDs.
- `projects.check_update`: CyInstaller update information, Git commit comparison or GitHub release, according to the project.
- `skills.list`: project IDs with a bundled guide.
- `skills.read`: the selected project's Markdown guide.

Use an ID returned by the list methods to request an update check or a skill. The tools are read-only. `skills.search` and `skills.get` support skill import. The generated CyMCPHub connector uses `--legacy-tools` to retain the six previous native MCP names, including `search_skills` and `get_skill`.

## Filter a result and continue reading {#grep}

Add `"grep":{"text":"id","limit":1,"context_lines":1}` to a `cy_tools_call` request for `skills.list`. **Expected result:** one matching line with context and a private retained result URI. For another page, use `cy_resources_grep` with that `resource.uri`, `cursor:nextCursor` and the same options. Continue reading the retained result without calling the original function again. Filtering runs in the SDK without an external program; private results expire.

## Documentation and embedded Code Mode {#optional}

Code Mode and the documentation index are enabled by default in CyHub 0.4.3. Both executables can read an optional `mcp.json` beside the application; set `"documentation":{"enabled":false}` to disable the index. Discover the AI guide and manual links with `cy_tools_search({"view":"documentation"})`. This lists metadata only. Read the registered `cyhub://documentation/ai` guide or `cyhub://documentation/manual` complete manual data explicitly with `cy_resources_read`. Follow chunk links for large documents. CyDoc reader links open the offline reader and do not imply an MCP download. Custom index entries can describe Markdown, HTML, PDF, OpenAPI or other formats.

The distributed builds include the interpreter and enable `cy_tools_execute` by default. Set `"code_mode":false` in `mcp.json` to use the five gateway tools. `cy_tools_execute` chains calls inside CyHub and returns only the selected final value. Example: `const items = await tools.call('skills.search',{query:'CyHub'}); const guide = await tools.call('skills.get',{skill_id:items.items[0].id}); return {id:guide.id,characters:guide.content.length};`. No Node.js or helper process is needed. A binary without the interpreter rejects activation explicitly; the default five tools remain available. External CLI clients use their own native MCP configuration. Legacy tool mode and Code Mode cannot be enabled together.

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
{"type":"sequence","title":"Read a project guide through CyHub","description":"The client reads the catalog and a bundled guide from CyHub. Connecting to the project's tools is a separate step described in that guide.","actors":[{"id":"client","label":"MCP client"},{"id":"hub","label":"CyHub server"},{"id":"project","label":"Project server"}],"messages":[{"from":"client","to":"hub","label":"cy_tools_call: skills.list"},{"from":"hub","to":"client","label":"Project IDs","reply":true},{"from":"client","to":"hub","label":"cy_tools_call: skills.read(id)"},{"from":"hub","to":"client","label":"Markdown guide","reply":true},{"from":"client","to":"project","label":"Connect as the guide explains"}]}
```

## Share AI models with CyModelHub {#modelhub}

[CyModelHub](https://github.com/MrMybal/CyModelHub) keeps a shared local catalog of AI models. Compatible applications can use the same files after a model has been registered or installed once.

Choose **CyModelHub** in the toolbar to open it or find its catalog card. **Read skill** explains how to connect its MCP server and look up existing models. Use CyInstaller to install or update it when its verified package is available.
