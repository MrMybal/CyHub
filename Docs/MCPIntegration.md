# CyHub MCP integration — CyMCPSDK 0.8.0

CyHub pins SDK commit `721df76c33e49d7d7b05bb55dc388e2b2207184b`.
The desktop application serves loopback HTTP; `CyHubMCP` serves stdio.
Both use the same service, access profiles, operation schemas and cancellation contexts.
No AI provider or CLI adapter is embedded in CyHub: configure a client's native MCP
connection, using its supported syntax. The SDK's Codex app-server dynamic tools
are an alternative for hosts embedding that adapter; CyHub does not expose one.

## Discover and call

Default bootstrap: `cy_tools_search`, `cy_tools_describe`, `cy_tools_call`,
`cy_resources_read`, `cy_resources_grep` and `cy_tools_execute`. A build without Code Mode retains the first five. Application schemas load on demand.
These are real read-only APIs; descriptions remain searchable in full.

| Category | Functions | Previous native MCP names |
| --- | --- | --- |
| `projects` (2) | `projects.list`, `projects.check_update` | `list_projects`, `check_project_update` |
| `skills` (4) | `skills.list`, `skills.read`, `skills.search`, `skills.get` | `list_project_skills`, `get_project_skill`, `search_skills`, `get_skill` |

Call `cy_tools_search({"view":"categories"})` for groups/counts,
then `cy_tools_search({"category":"projects","query":"GitHub"})`.
Load the selected schema with `cy_tools_describe({"name":"projects.check_update"})`.
Call `cy_tools_call({"name":"skills.search","arguments":{"query":"CyHub"}})`.
Follow search `nextCursor` with identical filters, view and category.

For clients requiring the previous six tools directly, start `CyHubMCP --legacy-tools`
or set `legacy_tools:true`. CyHub's generated CyMCPHub connector explicitly selects
this native MCP compatibility mode so its existing skill collector keeps working.
Legacy mode exposes the original schemas and routes calls through the same protected
registry. It has no gateway tools, grep or Code Mode; MCP documentation resources
remain available if enabled. Legacy mode and Code Mode are mutually exclusive.

## Configuration

Both executables optionally read `mcp.json` beside the executable, before starting
MCP. The stdio executable also accepts `--config FILE`. A missing file uses defaults;
invalid configuration fails explicitly. Restart after changing it. The desktop's
existing access profile remains independently configurable in Settings.

```json
{
  "code_mode": true,
  "legacy_tools": false,
  "documentation": {"enabled": true}
}
```

Code Mode and documentation are enabled by default in CyHub 0.4.3, without a configuration file. `legacy_tools` remains disabled. Set `code_mode:false` or `documentation:{"enabled":false}` to disable either feature. A build with `CYMCP_BUILD_CODE_MODE=OFF` automatically defaults to ToolGateway. Configuration examples are in `examples/`; the explicit no-interpreter example is `mcp-no-code-mode.json`.
`documentation.entries`, when omitted, selects the four bundled links: AI guide,
English and French CyDoc readers, and complete machine-readable manual data.
An explicit empty array disables the index. Custom entries replace the default list:

```json
{"documentation":{"enabled":true,"entries":[
  {"id":"ai","title":"CyHub AI guide","uri":"cyhub://documentation/ai","kind":"ai","format":"markdown","mime_type":"text/markdown","language":"en"},
  {"id":"reference","title":"API reference","uri":"https://example.invalid/api.json","kind":"app","format":"openapi"}
]}}
```

Required entry fields: `id`, `title`, `uri`. Optional: `kind` (`ai`/`app`), `format`,
`mime_type`, `description`, `language`, `version`. The SDK validates metadata bounds,
unique IDs and URI syntax. Formats include `cydoc`, `markdown`, `html`, `pdf`, `openapi`
and custom labels. Links never grant file/network access or trigger downloads.

## Native result grep

```json
{"name":"skills.list","arguments":{},"grep":{"text":"id","ignore_case":true,"limit":1,"context_lines":1}}
```

Pass this to `cy_tools_call`. CyMCPSDK executes the command once, retains its result
privately, and returns matching lines plus bounded context. It uses no external
executable. Matching is literal, with optional ASCII case folding; limits are 1–100
matches and 0–5 context lines. Offsets are UTF-8 bytes and lines start at 1.

Continue using `cy_resources_grep` with the returned `resource.uri`, `nextCursor`
and every original grep option. Read `readUri` for a bounded source chunk. Never
rerun the command to continue reading; `ResultFilterFailed` can occur after an
operation already completed. No automatic replay is performed.

Private results belong to `CallContext.principal`, expire after five minutes by
default, and have bounded memory quotas. Grep cursors expire after 60 seconds.
Authenticated HTTP calls share the credential's principal; Free mode is a shared
local principal. These profiles preserve the SDK's ownership model. Use an
authenticated profile when the loopback API requires authentication.

## Embedded Code Mode

`CYMCP_BUILD_CODE_MODE=ON` and runtime Code Mode are the defaults. Set `code_mode:false` for a runtime fallback, or build with `-DCYMCP_BUILD_CODE_MODE=OFF` to omit the interpreter. An explicit `code_mode:true` can re-enable a compiled interpreter.
CyHub links `CyMCP::CodeMode` and selects `CodeModeGateway`; otherwise it selects
`ToolGateway`. Enabling Code Mode in a binary built without it returns `Unsupported`.
It adds the sixth bootstrap tool `cy_tools_execute`:

```json
{"code":"const items = await tools.call('skills.search',{query:input.query}); const guide = await tools.call('skills.get',{skill_id:items.items[0].id}); return {id:guide.id,characters:guide.content.length};","input":{"query":"CyHub"}}
```

The result contains only `result` and the completed native `calls` count. Intermediate
values stay in the application-owned VM. See `examples/skill-summary.js`.
`tools.search`, `tools.describe`, native grep in `tools.call`, `resources.read` and
`resources.grep` use the shared gateway and registry. Large final values become
private chunked resources. JS runs in-process, with statically linked QuickJS-NG:
no Node.js, shell, helper process, native modules, implicit network or filesystem API.
Fresh VMs retain SDK limits (64 MiB memory, 256 KiB stack, five seconds active CPU,
64 pending calls); native handlers run sequentially within an execution. Separate
executions can run concurrently. Cancellation remains cooperative and does not undo
completed operations. Native policies and input/output schemas apply to every call.

## Documentation and resources

`cy_tools_search({"view":"documentation","kind":"ai"})` lists metadata only.
`query` and `cursor` paginate the index without loading bodies. `readable:true`
means the shared resource registry grants a read; a CyDoc `file:` link alone remains
`readable:false`. Registered resources, also listed through MCP `resources/list`:

- `cyhub://documentation/ai`: `Documentation/DocAI.md`.
- `cyhub://documentation/manual`: CyDoc `DocData/manifest.json`, containing all
  English/French pages with text, HTML, headings and anchors.

Use `cy_resources_read` or MCP `resources/read`; follow `firstUri`/`nextUri` in
manifests for full content. The native grep can search these public text resources.
Only file metadata is captured at startup. Reads are bounded, cancellable and confined
to the bundled manual. A changed file or redirected symlink invalidates its snapshot;
restart to load the new manual. Missing optional files remain unreadable links.
Custom links do not register arbitrary local files or expose the workspace.

## CyInsight and platforms

`-DCYMCP_ENABLE_INSIGHT=ON` enables host and SDK traces through `CyMCP::Insight`.
The SDK requires shared CyInsightLib 0.1.1, pinned to
`bc844721f2c1be0d037cc506be4f7d0d921329a4`. Override its source using
`FETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB`, or use an ABI-compatible shared package
with `CYMCP_INSIGHT_FETCH=OFF`. A static runtime is rejected by the SDK.

Set `CYHUB_TRACE_FILE` to an explicit UTF-8 output path before launching either
executable. One session belongs to the application, starts before producers and
stops after workers and services are destroyed. No capture is opened otherwise.
Scope names are static; arguments, scripts, links, tokens and results are never
added to traces. SDK diagnostics use fixed messages. Keep captures private.
The disabled build has no CyInsight dependency. Enabled packages deploy the common
runtime plus its MIT license; Code Mode packages include QuickJS-NG's MIT notice.

CyHub's existing desktop targets are Windows and Linux. The added gateway, grep,
documentation and interpreter integration uses portable C++20 with no new OS APIs.
The SDK supports these facilities on Android (NDK 26+, C11 for QuickJS); this does
not establish an Android desktop/installer port of CyHub. Keep all dependency source
overrides and target toolchains separate for cross-compilation.

## Validation

Configure two separate build directories with `CYMCP_BUILD_CODE_MODE=ON` and `OFF`.
Build, then run `ctest --test-dir BUILD -C Release --output-on-failure --parallel 8`.
CyHub tests cover profiles/authentication, discovery, category/function pagination,
native schemas, paginated retained grep, document discovery/read, compatibility,
concurrent calls and VMs, and explicit rejection of unavailable Code Mode.
`CYMCP_BUILD_TESTS=ON` additionally enables upstream SDK contract tests.
Run Gitleaks on tracked source and Git history with redaction enabled.
