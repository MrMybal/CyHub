# Build the CyHub manual

The reader uses [CyDoc 0.2.0, commit 9837f81](https://github.com/MrMybal/CyDoc/tree/9837f815cdaa67e3206f68e15d04f4700f040dbf). CyHub's own version is 0.4.2. Read CyDoc's `ai/README.md`, `UPDATE.md`, `INTEGRATION.md` and `AUTHORING.md` at that revision before changing the integration.

Use Node.js 22 or later and a prepared checkout of that revision, or a local package built from it. CyDoc 0.2.0 is not published on the npm registry. Prepare its dependencies and distribution following its integration guide (`npm ci`, `npm run build`; `npm pack` for an archive). Keep package installations in this private workspace if using one.

From the CyHub root, point `CYDOC_SOURCE_DIR` to the prepared checkout or extracted/installed package directory, then run:

```powershell
$env:CYDOC_SOURCE_DIR = (Resolve-Path ../CyDoc).Path
node .CyDocBuild/build.mjs build
node .CyDocBuild/build.mjs check
node .CyDocBuild/verify.mjs
```

For a package installed under this workspace, set the variable to `.CyDocBuild/node_modules/cydoc` instead. The wrapper checks the package version, copies the project-specific agent sidecar and MIT notice, and records the reader reference under `DocData/cydoc-version.json`. Both `build` and `check` write the export.

Edit `manual/en` and `manual/fr` together. Advance English `revision` and French `sourceRevision` after reviewing a changed translation. Preserve page IDs, explicit anchors, media IDs and graph node/port IDs. The original `overview`, `installation`, `catalog`, `updates` and `mcp` addresses remain public. `parent` controls the tree; `previous` and `next` define the reading path independently. Keep the bilingual quickstart and troubleshooting pages focused on user tasks.

All manual assets live in `assets/`. `catalog.png` and `catalogue.png` are copies of the real captures under `../assets/screenshots/`; update the copies together when those captures change. `cyhub.png` is the existing application logo from `../assets/icons/`. Authored paths stay `assets/...`; the export resolves them under `DocData/`. Enable only `image` and `graph`; static diagrams require no reader module. Do not patch generated bundles or manifests.

Distribute the complete `../Documentation/` directory: `Documentation.html`, `DocData/` and `DocAI.md`. Source/build instructions stay here, and assistant instructions stay in the sidecar, outside navigation and search. CMake already copies and installs this whole directory. Help and F1 already open the encoded local file URL at `#/en/overview` or `#/fr/overview`; those destinations remain valid.

`verify.mjs` checks translation symmetry, links, reading paths, assets, notices, help routes and optional preservation against a prior manifest:

```powershell
node .CyDocBuild/verify.mjs --baseline path/to/previous-manifest.json
```

Also open `Documentation/Documentation.html` directly through `file://` when possible: test navigation, search, language switching, screenshots, graph exploration/text view and diagram enlargement at desktop and narrow widths. Escape must close enlarged views. No server, CDN, desktop takeover or GitHub Actions is needed. Verification output belongs outside the human manual.

For automated browser checks, run `node .CyDocBuild/verify-browser.mjs`. It uses installed Chrome in headless mode, an isolated temporary profile and blocked HTTP/HTTPS, and saves its report and screenshots under the ignored `build/cydoc-review/` directory. Set `CYDOC_BROWSER` to the absolute browser executable path to use a different Chromium installation. These checks do not launch CyHub or validate native Help/F1 dispatch.
