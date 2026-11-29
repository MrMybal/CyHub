# CyInstaller application catalog

`../catalog.json` declares each project's permanent CyInstaller application ID and supported targets. `catalog/<project-id>/<target>.json` supplies the manifest used by the installation action. Keep the project ID and publisher's application ID stable.

The refreshed snapshots are exact copies of the public release's `cyinstaller.json`, including its trust policy and executable paths. A combined Windows/Linux manifest can be copied under both target filenames. `catalog-sources.json` records the release, published target list and SHA-256 of both the manifest and update metadata. Only expose targets with a published payload and engine in `update.json`; a source-only platform declaration is insufficient.

Publishers can replace assets under the same application tag. Recheck current asset hashes, manifest bytes, update references and SHA256SUMS instead of treating an unchanged version as an unchanged contract. The current catalog contains 31 published application contracts. CyCapture and CyAIOrchestrator retain legacy release links until their CyInstaller assets are public; do not ship unpublished installation manifests for them.

Validate release-asset hashes against GitHub metadata and check that `update.json` references the same manifest hash, application ID and repository. Use a current CyInstaller CLI for `cyinstall --json manifest validate <file>`: old binaries requiring `signing.publisher_key` do not understand the newer `signing.mode: github`. Preserve the publisher's actual trust policy. Do not invent a signing key or modify the published manifest merely to pass an older validator.

Projects tracking public prereleases need `includePrerelease: true` in the catalog. Their CyInstaller channel remains the publisher's configuration or the installed user's chosen channel. Keep source-only libraries, SDKs and plug-ins on their existing Git/download workflows.

After editing, copy the updated catalog and manifests into `build/latest/catalog.json` and `build/latest/installers/`, or generate a new application distribution. These are data changes; recompilation is unnecessary. Do not rewrite existing signed installers or release ZIPs to patch their contents. Keep temporary downloads out of the final build directory.
