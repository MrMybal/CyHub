# CyHub 0.4.3

[Français](VERSION.fr.md) · [README](README.md)

**Status:** In development. Windows x64 and Linux x64 preview.

[Downloads](https://github.com/MrMybal/CyHub/releases/tag/v0.4.3)

## Changes

- CyMCPSDK 0.8.0 with on-demand discovery, category counts and native paginated result grep.
- Embedded Code Mode enabled by default: chain read-only APIs in the application and return selected results, without Node.js or a helper runtime.
- Documentation index enabled by default, with explicit lazy MCP reads of the AI guide and complete bilingual CyDoc manual.
- Runtime configuration and a build without the interpreter remain available. Existing CyMCPHub skill collection uses native MCP compatibility.
- Optional shared CyInsight traces, static labels and no application payload in captures.
- Locally rebuilt Windows/Linux binaries, updated documentation, complete installers, portable archives and Linux Debian package.

Existing 0.4.2 GitHub-mode installations update normally through CyInstaller, preserving installation and user-data paths. The verified CyInstaller 0.1.1 engine remains in GitHub mode.

## Migration and limits

An older Ed25519/root installation refuses an ordinary downgrade to GitHub mode. Back up data, uninstall the old installation keeping configuration/data, then use the new offline setup. See [the full migration guide](Documentation/Documentation.html#/en/installation/github-mode). Old unmanaged portable archives require a new portable extraction and explicit transfer of wanted settings/data.

Online checks need public release assets and follow GitHub limits. Windows installation scanning and the legacy service remain Windows features. The `.deb` uses APT on a verified local package; no publisher APT repository is configured. Builds target Windows x64 and Ubuntu 24.04-compatible Linux x64; macOS and ARM are not distributed.
