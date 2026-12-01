#!/usr/bin/env bash
# Build the Vita hardware playground and package it with the normal Vita bundler.
#
# Usage:
#   scripts/vita/hardware-demo/build.sh [--engine <dmengine ELF>] [--output <file.vpk>]
#                                        [--variant debug|release]
#
# Requires DYNAMO_HOME with share/java/bob-light.jar and VITASDK.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
PROJECT="$ROOT/scripts/vita/hardware-demo/project"
ENGINE="${DYNAMO_HOME:-}/bin/armv7-vita/dmengine_release"
OUTPUT=""
VARIANT="release"

while [[ $# -gt 0 ]]; do
    case "$1" in
        --engine) ENGINE="${2:-}"; shift 2 ;;
        --output) OUTPUT="${2:-}"; shift 2 ;;
        --variant) VARIANT="${2:-}"; shift 2 ;;
        -h|--help) sed -n '2,10p' "$0"; exit 0 ;;
        *) echo "Unknown argument: $1" >&2; exit 2 ;;
    esac
done

: "${DYNAMO_HOME:?Set DYNAMO_HOME (run scripts/build.py shell)}"
: "${VITASDK:?Set VITASDK}"
BOB_LIGHT="$DYNAMO_HOME/share/java/bob-light.jar"
[[ -f "$BOB_LIGHT" ]] || { echo "Missing $BOB_LIGHT; run build.py build_bob_light" >&2; exit 1; }
[[ -f "$ENGINE" ]] || { echo "Engine not found: $ENGINE" >&2; exit 1; }

WORK="${TMPDIR:-/tmp}/defold-vita-hardware-demo"
rm -rf "$WORK"
mkdir -p "$WORK"
cp -a "$PROJECT/." "$WORK/"
# Bob resolves /builtins; merge the engine and font builtins into the work dir.
cp -a "$ROOT/engine/engine/content/builtins/." "$WORK/builtins/"
cp -a "$ROOT/engine/font/content/builtins/." "$WORK/builtins/"

java -cp "$BOB_LIGHT" com.dynamo.bob.Bob \
    --root "$WORK" \
    --platform armv7-vita \
    --variant "$VARIANT" \
    --output build/default \
    --validate-only

java -cp "$BOB_LIGHT" com.dynamo.bob.Bob \
    --root "$WORK" \
    --platform armv7-vita \
    --variant "$VARIANT" \
    --output build/default \
    build

DEFOLD_VITA_ENGINE="$ENGINE" java -cp "$BOB_LIGHT" com.dynamo.bob.Bob \
    --root "$WORK" \
    --platform armv7-vita \
    --variant "$VARIANT" \
    --output build/default \
    --bundle-output "$WORK/bundle" \
    bundle

BUILT="$WORK/bundle/VitaHardwarePlayground/VitaHardwarePlayground.vpk"
[[ -f "$BUILT" ]] || BUILT="$(find "$WORK/bundle" -name '*.vpk' -print -quit)"
OUTPUT="${OUTPUT:-$WORK/vita_hardware_playground.vpk}"
cp "$BUILT" "$OUTPUT"
echo "Wrote $OUTPUT"
