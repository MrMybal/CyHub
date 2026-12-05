# CyHub agent guide

- CyMCPSDK 0.8.0 uses on-demand `cy_tools_search` → `cy_tools_describe` → `cy_tools_call`.
  Discover category counts with `view:"categories"`; use `projects.*` and `skills.*`.
  The generated CyMCPHub connector uses native MCP `--legacy-tools` for skill import.
- Code Mode and the on-demand documentation index are enabled by default.
  An optional `mcp.json` beside the executables can set `code_mode:false` or
  `documentation.enabled:false`. `CYMCP_BUILD_CODE_MODE=OFF` omits the interpreter.
  See [integration and examples](../Docs/MCPIntegration.md) in the source checkout.
- Grep is native: provide `grep` in `cy_tools_call`, then continue with the retained
  `resource.uri`, `nextCursor` and identical grep options through `cy_resources_grep`.
  Never repeat an executed command to page its result.
- When documentation is enabled, `view:"documentation"` discovers links only.
  Read registered `cyhub://documentation/ai` and `cyhub://documentation/manual`
  resources explicitly; follow manifest/chunk links. CyDoc file links are not fetched.
- CyInsight is opt-in. The executable owns one session before all producers; use
  static trace names and never include arguments, scripts, URLs or results.

- Read [the project README](../README.md) for Windows build and packaging commands.
- [The catalog](../catalog.json) defines project IDs, asset names, entry points and skill folders. Keep project IDs stable because the updater uses them to locate managed versions.
- [Project skills](../skills/) describe connections to individual applications. [The CyHub MCP service](../src/mcp_service.cpp) implements the read-only catalog, skills and update-check tools; [the stdio entry point](../src/mcp.cpp) and desktop app expose it.
- Change the [English and French sources](../.CyDocBuild/manual/) together. Keep page IDs and explicit anchors stable. Generate the reader with the [CyDoc build instructions](../.CyDocBuild/README.md).
- Open [the generated reader](../Documentation/Documentation.html#/en/overview) from disk and keep its `DocData` folder together with the HTML.
- The reader is CyDoc 0.2.0 at commit `9837f81`. Keep user help in the manual, build instructions in `.CyDocBuild/README.md` and AI instructions in this sidecar. Do not index this file in the manual.
- Keep the complete English and French editions in sync, including tutorial results, troubleshooting, diagram descriptions and graph text. Preserve the five original page IDs and their anchors when reorganizing. See the [quickstart](../Documentation/Documentation.html#/en/quickstart) and [troubleshooting](../Documentation/Documentation.html#/en/troubleshooting) for user-facing paths.
