#!/usr/bin/env bash
# Build one Phase 4 measurement package into runN/.
#
# Usage:
#   scripts/vita/perf/build.sh --run 25 --output-dir <runs-dir> \
#       --engine <dmengine_release> [--project smoke|textures|cache|lowmem|all] \
#       [--variant release]
#
# Outputs:
#   <runs-dir>/run25/vita-25-smoke.vpk
#   <runs-dir>/run25/vita-25-textures.vpk
#   <runs-dir>/run25/vita-25-cache.vpk
#   <runs-dir>/run25/vita-25-lowmem.vpk
# and a build.txt with the exact inputs.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
RUN=""
OUTPUT_DIR=""
ENGINE=""
PROJECT=""
VARIANT="release"

while [[ $# -gt 0 ]]; do
    case "$1" in
        --run) RUN="${2:-}"; shift 2 ;;
        --output-dir) OUTPUT_DIR="${2:-}"; shift 2 ;;
        --engine) ENGINE="${2:-}"; shift 2 ;;
        --project) PROJECT="${2:-}"; shift 2 ;;
        --variant) VARIANT="${2:-}"; shift 2 ;;
        -h|--help) sed -n '2,16p' "$0"; exit 0 ;;
        *) echo "Unknown argument: $1" >&2; exit 2 ;;
    esac
done

[[ -n "$RUN" ]] || { echo "--run is required" >&2; exit 2; }
[[ -n "$OUTPUT_DIR" ]] || { echo "--output-dir is required" >&2; exit 2; }
[[ -n "$ENGINE" ]] || { echo "--engine is required" >&2; exit 2; }
[[ -f "$ENGINE" ]] || { echo "Engine not found: $ENGINE" >&2; exit 1; }

RUN_DIR="$OUTPUT_DIR/run$RUN"
mkdir -p "$RUN_DIR"
: > "$RUN_DIR/build.txt"

build_one() {
    local name="$1"
    shift
    local output="$RUN_DIR/vita-$RUN-$name.vpk"
    echo "==> $name -> $output"
    "$ROOT/scripts/vita/smoke/build.sh" \
        --engine "$ENGINE" \
        --variant "$VARIANT" \
        --output "$output" \
        "$@"
    [[ -f "$output" ]] || { echo "Expected $output" >&2; exit 1; }
    printf '%s\n' "$output" >> "$RUN_DIR/build.txt"
}

case "$PROJECT" in
    smoke)
        build_one smoke
        ;;
    textures)
        "$ROOT/scripts/vita/textures/build.sh" \
            --engine "$ENGINE" \
            --variant "$VARIANT" \
            --output "$RUN_DIR/vita-$RUN-textures.vpk"
        printf '%s\n' "$RUN_DIR/vita-$RUN-textures.vpk" >> "$RUN_DIR/build.txt"
        ;;
    cache)
        build_one cache --setting vita.shader_cache_corrupt=1 \
            --setting "project.title=Vita Cache Test" \
            --title "Vita Cache Test" --title-id DEFOLDCCH
        ;;
    lowmem)
        build_one lowmem --setting vita.test_reserve_mb=64 \
            --setting "project.title=Vita Low Memory" \
            --title "Vita Low Memory" --title-id DEFOLDLOW
        ;;
    all)
        build_one smoke
        "$ROOT/scripts/vita/textures/build.sh" \
            --engine "$ENGINE" \
            --variant "$VARIANT" \
            --output "$RUN_DIR/vita-$RUN-textures.vpk"
        printf '%s\n' "$RUN_DIR/vita-$RUN-textures.vpk" >> "$RUN_DIR/build.txt"
        build_one cache --setting vita.shader_cache_corrupt=1 \
            --setting "project.title=Vita Cache Test" \
            --title "Vita Cache Test" --title-id DEFOLDCCH
        build_one lowmem --setting vita.test_reserve_mb=64 \
            --setting "project.title=Vita Low Memory" \
            --title "Vita Low Memory" --title-id DEFOLDLOW
        ;;
    *)
        echo "--project must be smoke, textures, cache, lowmem, or all" >&2
        exit 2
        ;;
esac

{
    echo "run=$RUN"
    echo "date=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "engine=$ENGINE"
    echo "variant=$VARIANT"
    echo "project=$PROJECT"
    echo "git=$(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || echo unknown)"
} > "$RUN_DIR/build-info.txt"

echo "Built run $RUN in $RUN_DIR"
