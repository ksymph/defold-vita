#!/usr/bin/env bash
# Scripted Phase 4 tooling check: validate, build, and bundle the smoke project
# through the same Bob paths the editor uses, then inspect the VPK.
#
# Usage:
#   scripts/vita/check.sh --engine <dmengine_release>
#
# Requires DYNAMO_HOME and VITASDK. Also validates the texture-test project.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
ENGINE=""

while [[ $# -gt 0 ]]; do
    case "$1" in
        --engine) ENGINE="${2:-}"; shift 2 ;;
        -h|--help) sed -n '2,10p' "$0"; exit 0 ;;
        *) echo "Unknown argument: $1" >&2; exit 2 ;;
    esac
done

: "${DYNAMO_HOME:?Set DYNAMO_HOME (run scripts/build.py shell)}"
: "${VITASDK:?Set VITASDK}"
[[ -n "$ENGINE" ]] || { echo "--engine is required" >&2; exit 2; }
[[ -f "$ENGINE" ]] || { echo "Engine not found: $ENGINE" >&2; exit 1; }

BOB_LIGHT="$DYNAMO_HOME/share/java/bob-light.jar"
[[ -f "$BOB_LIGHT" ]] || { echo "Missing $BOB_LIGHT; run build.py build_bob_light" >&2; exit 1; }

WORK="${TMPDIR:-/tmp}/defold-vita-check"
prepare() {
    local project="$1"
    rm -rf "$WORK"
    mkdir -p "$WORK"
    cp -a "$project/." "$WORK/"
    cp -a "$ROOT/engine/engine/content/builtins/." "$WORK/builtins/"
    cp -a "$ROOT/engine/font/content/builtins/." "$WORK/builtins/"
}

bob() {
    java -cp "$BOB_LIGHT" com.dynamo.bob.Bob --root "$WORK" --platform armv7-vita "$@"
}

echo "==> validate smoke"
prepare "$ROOT/scripts/vita/smoke/project"
bob --validate-only

echo "==> build smoke"
bob --variant release --output build/default --texture-compression build

echo "==> bundle smoke"
DEFOLD_VITA_ENGINE="$ENGINE" bob \
    --architectures armv7-vita \
    --variant release \
    --output build/default \
    --bundle-output "$WORK/bundle" \
    --texture-compression \
    --strip-executable \
    --with-symbols \
    bundle

VPK="$(find "$WORK/bundle" -name '*.vpk' -print -quit)"
[[ -n "$VPK" ]] || { echo "Bundle produced no VPK" >&2; exit 1; }
echo "==> inspect $VPK"
for entry in eboot.bin sce_sys/param.sfo game.projectc game.arci game.arcd game.dmanifest; do
    unzip -l "$VPK" | grep -q " $entry$" || {
        echo "VPK is missing $entry" >&2
        unzip -l "$VPK" >&2
        exit 1
    }
done

echo "==> validate texture project"
prepare "$ROOT/scripts/vita/textures/project"
bob --validate-only

echo "Tooling check passed: $VPK"
