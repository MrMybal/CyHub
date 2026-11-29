#!/usr/bin/env bash
set -euo pipefail

if (( $# < 3 || $# > 4 )); then
    echo "Usage: bash $0 BUILD_DIR CYINSTALL OUTPUT_DIR [PREVIOUS_UPDATE_JSON]" >&2
    exit 2
fi

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
build=$(realpath -e -- "$1")
engine=$(realpath -e -- "$2")
output=$(realpath -m -- "$3")
engine_sources=$(realpath -e -- "${CYINSTALLER_SOURCES:-$repo/../CyInstaller}")

python3 - "$repo/.cyinstaller/engine.lock.json" "$(dirname -- "$engine")" <<'PY'
import hashlib, json, sys
from pathlib import Path
lock=json.loads(Path(sys.argv[1]).read_text())['platforms']['linux-x64']['executables']
for name, expected in lock.items():
    if hashlib.sha256((Path(sys.argv[2])/name).read_bytes()).hexdigest()!=expected:
        raise SystemExit('CyInstaller SHA-256 mismatch: '+name)
PY
if [[ ! -x "$engine" || ! -x "$(dirname -- "$engine")/cyinstall-ui" ]]; then
    echo "Place the executable cyinstall-ui next to cyinstall before packaging." >&2
    exit 2
fi

version=$(sed -n 's/^CMAKE_PROJECT_VERSION:STATIC=\([0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*\)$/\1/p' "$build/CMakeCache.txt")
if [[ -z "$version" || ! -x "$build/bin/CyHub" ]]; then
    echo "Compile the Linux release build before creating the installer." >&2
    exit 2
fi

stage=$(mktemp -d -- "${TMPDIR:-/tmp}/cyhub-release.XXXXXXXX")
trap 'case "$stage" in "${TMPDIR:-/tmp}"/cyhub-release.*) rm -rf -- "$stage" ;; esac' EXIT
app="$stage/app"
manifest="$stage/manifest/cyinstaller.json"
mkdir -p -- "$stage/manifest/assets" "$stage/output" "$output"
cp -- "$repo/.cyinstaller/cyinstaller-linux.json" "$manifest"
cp -- "$repo/assets/branding/cyhub.ico" "$stage/manifest/assets/"
cp -- "$repo/LICENSE" "$stage/manifest/assets/LICENSE.txt"

cmake --install "$build" --config Release --component CyHub --prefix "$app"
notices="$app/licenses/CyInstaller"
mkdir -p -- "$notices"
cp -- "$engine_sources/LICENSE" "$engine_sources"/licenses/*.txt "$notices/"
"$engine" manifest validate "$manifest"
args=(release --manifest "$manifest" --changelog "$repo/CHANGELOG.md"
      --app-dir "$app" --version "$version" --out "$stage/output" --platform linux-x64 --no-websetup)
if (( $# == 4 )); then
    args+=(--previous "$(realpath -e -- "$4")")
fi
"$engine" "${args[@]}"
cp -a -- "$stage/output/." "$output/"
