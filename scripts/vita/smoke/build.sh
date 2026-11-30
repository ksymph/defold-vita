#!/usr/bin/env bash
# Build the Vita 2D smoke project and, when an engine ELF is supplied, package
# it as a VPK.
#
# Usage:
#   scripts/vita/smoke/build.sh --engine <dmengine ELF> [--output <file.vpk>]
#
# Requires DYNAMO_HOME with share/java/bob-light.jar and VITASDK.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
PROJECT="$ROOT/scripts/vita/smoke/project"
ENGINE=""
OUTPUT=""

while [[ $# -gt 0 ]]; do
    case "$1" in
        --engine) ENGINE="${2:-}"; shift 2 ;;
        --output) OUTPUT="${2:-}"; shift 2 ;;
        -h|--help) sed -n '2,9p' "$0"; exit 0 ;;
        *) echo "Unknown argument: $1" >&2; exit 2 ;;
    esac
done

: "${DYNAMO_HOME:?Set DYNAMO_HOME (run scripts/build.py shell)}"
: "${VITASDK:?Set VITASDK}"
BOB_LIGHT="$DYNAMO_HOME/share/java/bob-light.jar"
[[ -f "$BOB_LIGHT" ]] || { echo "Missing $BOB_LIGHT; run build.py build_bob_light" >&2; exit 1; }

WORK="${TMPDIR:-/tmp}/defold-vita-smoke"
rm -rf "$WORK"
mkdir -p "$WORK"
cp -a "$PROJECT/." "$WORK/"
# Bob resolves /builtins; merge the engine and font builtins into the work dir.
cp -a "$ROOT/engine/engine/content/builtins/." "$WORK/builtins/"
cp -a "$ROOT/engine/font/content/builtins/." "$WORK/builtins/"

java -cp "$BOB_LIGHT" com.dynamo.bob.Bob \
    --root "$WORK" \
    --platform armv7-vita \
    --variant debug \
    --output build/default \
    build

if [[ -z "$ENGINE" ]]; then
    echo "Built smoke project in $WORK/build/default (no engine supplied, skipping VPK)"
    exit 0
fi

[[ -f "$ENGINE" ]] || { echo "Engine not found: $ENGINE" >&2; exit 1; }
OUTPUT="${OUTPUT:-$WORK/defold_vita_smoke.vpk}"
STAGE="$WORK/vpk"
rm -rf "$STAGE"
mkdir -p "$STAGE"
cp -a "$WORK/build/default/." "$STAGE/"
rm -rf "$STAGE/_BobBuildState_" "$STAGE/digest_cache" "$STAGE/game.graph.json" \
       "$STAGE"/*.shbundlec "$STAGE"/*.spc

"$VITASDK/bin/vita-elf-create" "$ENGINE" "$STAGE/dmengine.velf"
"$VITASDK/bin/vita-make-fself" -s "$STAGE/dmengine.velf" "$STAGE/eboot.bin"
"$VITASDK/bin/vita-mksfoex" -s TITLE_ID=DEFOLDSMK -d ATTRIBUTE2=12 \
    "Defold Vita 2D Smoke" "$STAGE/param.sfo"

cd "$STAGE"
"$VITASDK/bin/vita-pack-vpk" \
    -s param.sfo \
    -b eboot.bin \
    -a game.projectc=game.projectc \
    -a main=main \
    -a builtins=builtins \
    -a input=input \
    "$OUTPUT"

echo "Wrote $OUTPUT"
