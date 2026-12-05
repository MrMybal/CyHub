<table width="100%">
  <tr>
    <td width="300" align="left" valign="top">
      <a href="Documentation/Documentation.html#/en/overview">Offline manual</a><br>
      <a href="https://github.com/MrMybal/CyHub">GitHub repository</a><br><br>
      <sub>README</sub><br>
      <a href="README.md">English</a> · <a href="README.fr.md">Français</a>
    </td>
    <td width="400" align="center" valign="middle"><img src="assets/icons/cyhub.png" width="112" alt="CyHub"></td>
    <td width="300" align="right" valign="top">
      <p><a href="LICENSE"><strong>GNU GPL v3</strong></a></p>
      <p><sub>Version</sub><br><a href="VERSION.md"><strong>0.4.3</strong></a><br><strong>IN DEVELOPMENT</strong></p>
      <p><a href="https://github.com/MrMybal/CyHub/releases/tag/v0.4.3"><strong>Windows / Linux x64 preview</strong></a></p>
    </td>
  </tr>
</table>

<h1 align="center">CyHub</h1>

CyHub brings the Cy ecosystem's applications, libraries, SDKs and extensions into one desktop catalog. Find a project, check its latest GitHub release and open its MCP guide from the same project panel.

> **IN DEVELOPMENT · 0.4.3**
>
> The Windows and Linux x64 previews include the desktop app, MCP server and offline manual. Windows also includes the legacy package update service. See the [version notes and limitations](VERSION.md).

[![CyHub catalog in List mode with project descriptions and the compact toolbar](Documentation/DocData/assets/catalog.png)](Documentation/DocData/assets/catalog.png)

## The CyHub catalog

- **62 public GitHub projects** organized by type, with descriptions, available artwork and repository links.
- Switch between **List** and **Cards**. Project details show the GitHub description, README, available showcase images and release notes.
- **Installed apps** reads CyInstaller receipts on Windows and Linux and also scans Windows installations. **Updates** delegates verified app updates to CyInstaller and checks library checkouts through Git.
- Select several compatible packages and use **Install selected** to queue them together. Unreal and VR plug-ins have their own download views.
- **33 MCP skills** to read or copy in CyHub. CyMCPSDK 0.8.0 exposes the catalog, release checks and guides through on-demand discovery over stdio and local HTTP, with native result grep and embedded Code Mode enabled by default. **Free** is the default HTTP access profile. [Local MCP profiles](Documentation/Documentation.html#/en/mcp/local)
- **Vidz Extracteur** setup from its project page for Chrome, Edge and Firefox. [Browser extension guide](Documentation/Documentation.html#/en/updates/browser-extension)

### Recommended companion apps

[CyMCPHub](https://github.com/MrMybal/CyMCPHub) brings skills, MCP servers, CLI tools and SDKs into one workspace. Use **Install CyMCPHub** to open CyInstaller when the verified package for your platform is published.

Open CyMCPHub from the CyHub toolbar to load the **CyHub** MCP source. In CyMCPHub, select that connector and choose **Skills → Collect connector skills** to add the CyHub guides to its library. [Companion guide](Documentation/Documentation.html#/en/mcp/companion)

**CyModelHub** maintains a shared local library of AI models. Compatible applications can find and reuse the same model files. Install or update it through CyInstaller when its verified release is available. [CyModelHub guide](Documentation/Documentation.html#/en/mcp/modelhub)

---

## Installation

CyHub 0.4.3 uses **GitHub mode**: HTTPS and SHA-256 checks, with no publisher cryptographic signature. See [portable copies, Debian packages and trust-policy migration](Documentation/Documentation.html#/en/installation/github-mode).

Start with the [first-project tutorial](Documentation/Documentation.html#/en/quickstart). The [troubleshooting guide](Documentation/Documentation.html#/en/troubleshooting) covers startup, detection, packages, Git and MCP connections.

Run the `*-win-x64-setup.exe` from the CyHub release for a Windows installation managed by CyInstaller. The setup supports your Windows account or all users. For a portable copy, extract the complete `*-portable.zip`, including its updater and `UserData` profile. The Windows distribution includes the [Microsoft Visual C++ x64 runtime](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist).

Windows and Linux `.run` setups propose a folder named **CyHub** and let you choose another location with suitable permissions. Program Files is optional. Existing installations keep their registered location; see [supported relocation and legacy migration](Documentation/Documentation.html#/en/installation/migration). The native `.deb` keeps `/opt/mrmybal.cyhub`.

On Linux x64, run `chmod +x CyHub-0.4.3-linux-x64-setup.run`, then `./CyHub-0.4.3-linux-x64-setup.run`. CyInstaller adds CyHub to the application menu and defaults to a per-user installation.

CyHub starts in English. **Settings** in the sidebar saves the language, download folder and GitHub startup check. Use **Help** or **F1** to open the offline manual.

On Windows, CyHub starts in the notification area at sign-in by default. **Settings** lets you disable either option. CyHub sends a notification when it finds a newer version of itself or an installed application. [Windows sign-in and tray](Documentation/Documentation.html#/en/installation/tray)

In a managed installation or complete portable copy, **Check CyHub** asks CyInstaller for a verified GitHub update. **Update CyHub** opens CyInstaller. CyHub keeps running until you accept the update. To migrate an Inno Setup installation or an older unmanaged archive, quit the old app and follow the [update and migration instructions](Documentation/Documentation.html#/en/installation/upgrade).

For catalog apps with a CyInstaller manifest, use **Install with CyInstaller** or **Update with CyInstaller**. New installations require a published verified release for the current platform. CyHub also detects apps already installed locally through CyInstaller, including from an offline setup.

Library and SDK cards link to their GitHub repository. With Git installed, **Clone with Git** creates a checkout under `Sources` in CyHub’s user data folder. **Check Git remote** compares commits on the tracked branch. **Update Git checkout** advances a clean checkout by fast-forward and preserves local changes.

## Source and build

Use Git, CMake 3.24 or later, Visual Studio 2022 with the x64 C++ tools, and the libcurl development files. Set `CURL_ROOT` at configuration time if CMake cannot locate libcurl. Run these commands from the repository root.

```powershell
cmake -S . -B build/windows -G "Visual Studio 17 2022" -A x64
cmake --build build/windows --config Release --parallel
ctest --test-dir build/windows -C Release --output-on-failure
cmake --install build/windows --config Release --prefix dist/CyHub --component CyHub
Compress-Archive -Path dist/CyHub -DestinationPath dist/CyHub-windows-x64.zip -Force
```

You can also build with Ninja from **x64 Native Tools for VS 2022**. Configure with `-G Ninja -DCMAKE_BUILD_TYPE=Release`. CMake prefers a sibling CyMCPSDK 0.8.0 checkout at revision `721df76` (including the parallel HTTP timeout fix) and fetches that revision from GitHub otherwise. Use `FETCHCONTENT_SOURCE_DIR_CYUI`, `FETCHCONTENT_SOURCE_DIR_CYMCPSDK`, `FETCHCONTENT_SOURCE_DIR_SDL3` or `FETCHCONTENT_SOURCE_DIR_MINIZ` to use specific checkouts.

Code Mode is built and enabled by default, together with the on-demand documentation index. Documents load only when requested. An optional `mcp.json` beside the executable can set `code_mode:false` or `documentation:{"enabled":false}`. Build with `-DCYMCP_BUILD_CODE_MODE=OFF` to omit the interpreter. `-DCYMCP_ENABLE_INSIGHT=ON` enables the optional shared trace runtime; set `CYHUB_TRACE_FILE` to capture. See [configuration, examples and validation](Docs/MCPIntegration.md). Use native MCP for external CLI clients; the generated CyMCPHub connector uses `--legacy-tools` for its existing skill collector.

Build packages with the official CyInstaller engine matching the target platform. Verify its archive SHA-256 against `.cyinstaller/engine.lock.json` before extracting it. The packaging scripts verify the CLI and UI hashes again. This distribution explicitly uses `signing.mode: github`, with no key or signing command.

```powershell
./scripts/Build-CyHubInstaller.ps1 -BuildDirectory build/windows -CyInstall build/tools/cyinstall-win-x64/cyinstall.exe -OutputDirectory dist/cyinstaller/0.4.3/windows
```

Use the complete portable archives for portable users. Do not add a hand-written `_cyinstall/` directory to a payload. See [release preparation](.cyinstaller/README.md) for platform merging and migration from older Ed25519 builds.

### Linux x64

Use a C++20 compiler, CMake 3.24 or later, Ninja, Git and libcurl development files. Install the display development libraries for your distribution. [SDL3 Linux dependencies](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies)

```sh
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux --parallel
ctest --test-dir build/linux --output-on-failure
bash scripts/Build-CyHubInstaller.sh build/linux build/tools/cyinstall-linux-x64/cyinstall \
  dist/cyinstaller/0.4.3/linux
```

Use the verified Linux engine and UI together. Set `CYINSTALLER_SOURCES` if its license sources are in a different directory. Only pass a previous `update.json` from a compatible GitHub-mode release.

---

## Licenses

CyHub is licensed under the [GNU General Public License version 3](LICENSE) (`GPL-3.0-only`).

Bundled components retain their licenses. The package includes their notices in `licenses/`, and the CyDoc reader includes its notice in `Documentation/DocData/`.

| Component | License | Use |
| --- | --- | --- |
| [CyUI](https://github.com/MrMybal/CyUI) and [Dear ImGui](https://github.com/ocornut/imgui) | MIT | Interface and widget rendering. |
| [SDL3](https://github.com/libsdl-org/SDL) | zlib | Windowing, input and renderer backend. |
| [CyMCPSDK](https://github.com/MrMybal/CyMCPSDK), [nlohmann/json](https://github.com/nlohmann/json) and [cpp-httplib](https://github.com/yhirose/cpp-httplib) | MIT | JSON catalog, HTTPS transport and MCP server. |
| [libcurl](https://curl.se/libcurl/) | curl | HTTPS client used by CyMCPSDK. |
| [QuickJS-NG](https://github.com/quickjs-ng/quickjs) / [CyInsightLib](https://github.com/MrMybal/CyInsightLib) | MIT | Optional embedded Code Mode / shared profiling runtime. |
| [CyInstaller](https://github.com/MrMybal/CyInstaller) | MIT | CyHub setup, verified updates and rollback. |
| [miniz](https://github.com/richgel999/miniz) and [PicoSHA2](https://github.com/okdshin/PicoSHA2) | MIT | ZIP extraction and SHA-256 verification on Windows. |
| [CyDoc 0.2.0](https://github.com/MrMybal/CyDoc/tree/9837f81) | MIT | Bilingual offline HTML manual, diagrams and workflow graph. |
| [CyMCPHub](https://github.com/MrMybal/CyMCPHub) | GPL-3.0-only | Optional companion installed separately through CyInstaller. |

## References

- [English CyHub manual](Documentation/Documentation.html#/en/overview)
- [First project](Documentation/Documentation.html#/en/quickstart)
- [Installations and updates](Documentation/Documentation.html#/en/updates/workflow)
- [Troubleshooting](Documentation/Documentation.html#/en/troubleshooting)
- [Version notes](VERSION.md)
- [CyHub repository](https://github.com/MrMybal/CyHub)

<details>
<summary>AI Usage</summary>

[Agent guide](Documentation/DocAI.md) · [Project skills](skills/)

</details>
