#!/usr/bin/env bash
# Build the Vita LuaJIT benchmark project as a VPK.
#
# Usage:
#   scripts/vita/bench/build.sh [--engine <dmengine ELF>] [--output <file.vpk>]
#
# Requires DYNAMO_HOME with share/java/bob-light.jar and VITASDK.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
PROJECT="$ROOT/scripts/vita/bench/project"
: "${DYNAMO_HOME:?Set DYNAMO_HOME (run scripts/build.py shell)}"
: "${VITASDK:?Set VITASDK}"

ENGINE="${DYNAMO_HOME}/bin/armv7-vita/dmengine_release"
OUTPUT=""

while [[ $# -gt 0 ]]; do
    case "$1" in
        --engine) ENGINE="${2:-}"; shift 2 ;;
        --output) OUTPUT="${2:-}"; shift 2 ;;
        -h|--help) sed -n '2,9p' "$0"; exit 0 ;;
        *) echo "Unknown argument: $1" >&2; exit 2 ;;
    esac
done

BOB_LIGHT="$DYNAMO_HOME/share/java/bob-light.jar"
[[ -f "$BOB_LIGHT" ]] || { echo "Missing $BOB_LIGHT; run build.py build_bob_light" >&2; exit 1; }
[[ -f "$ENGINE" ]] || { echo "Engine not found: $ENGINE" >&2; exit 1; }

WORK="${TMPDIR:-/tmp}/defold-vita-bench"
rm -rf "$WORK"
mkdir -p "$WORK"
cp -a "$PROJECT/." "$WORK/"
# Bob resolves /builtins; merge the engine and font builtins into the work dir.
cp -a "$ROOT/engine/engine/content/builtins/." "$WORK/builtins/"
cp -a "$ROOT/engine/font/content/builtins/." "$WORK/builtins/"

java -cp "$BOB_LIGHT" com.dynamo.bob.Bob \
    --root "$WORK" \
    --platform armv7-vita \
    --variant release \
    --output build/default \
    build

DEFOLD_VITA_ENGINE="$ENGINE" java -cp "$BOB_LIGHT" com.dynamo.bob.Bob \
    --root "$WORK" \
    --platform armv7-vita \
    --variant release \
    --output build/default \
    --bundle-output "$WORK/bundle" \
    bundle

BUILT="$WORK/bundle/VitaLuaJITBench/VitaLuaJITBench.vpk"
[[ -f "$BUILT" ]] || BUILT="$(find "$WORK/bundle" -name '*.vpk' -print -quit)"
[[ -f "$BUILT" ]] || { echo "VPK was not created" >&2; exit 1; }

OUTPUT="${OUTPUT:-$WORK/vita_luajit_bench.vpk}"
cp "$BUILT" "$OUTPUT"
echo "Wrote $OUTPUT"
