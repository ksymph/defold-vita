#!/usr/bin/env bash
# Build the Phase 4 texture-comparison project with texture compression.
#
# Usage:
#   scripts/vita/textures/build.sh --engine <dmengine ELF> [--output <file.vpk>]
#
# The project shows a smooth RGBA atlas (PVRTC4), a high-frequency RGB atlas
# (ETC1), and a UI atlas under ui/ (uncompressed). Cross/Square/Circle/Triangle
# switch between the three full-size views and the side-by-side view.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
exec "$ROOT/scripts/vita/smoke/build.sh" \
    --project-dir "$ROOT/scripts/vita/textures/project" \
    --title "Defold Vita Texture Test" \
    --title-id DEFOLDTEX \
    --texture-compression \
    "$@"
