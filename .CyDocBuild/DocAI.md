# CyHub agent guide

- Read [the project README](../README.md) for Windows build and packaging commands.
- [The catalog](../catalog.json) defines project IDs, asset names, entry points and skill folders. Keep project IDs stable because the updater uses them to locate managed versions.
- [Project skills](../skills/) describe connections to individual applications. [The CyHub MCP service](../src/mcp_service.cpp) implements the read-only catalog, skills and update-check tools; [the stdio entry point](../src/mcp.cpp) and desktop app expose it.
- Change the [English and French sources](../.CyDocBuild/manual/) together. Keep page IDs and explicit anchors stable. Generate the reader with the [CyDoc build instructions](../.CyDocBuild/README.md).
- Open [the generated reader](../Documentation/Documentation.html#/en/overview) from disk and keep its `DocData` folder together with the HTML.
- The reader is CyDoc 0.2.0 at commit `9837f81`. Keep user help in the manual, build instructions in `.CyDocBuild/README.md` and AI instructions in this sidecar. Do not index this file in the manual.
- Keep the complete English and French editions in sync, including tutorial results, troubleshooting, diagram descriptions and graph text. Preserve the five original page IDs and their anchors when reorganizing. See the [quickstart](../Documentation/Documentation.html#/en/quickstart) and [troubleshooting](../Documentation/Documentation.html#/en/troubleshooting) for user-facing paths.
