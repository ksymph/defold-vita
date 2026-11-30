#!/usr/bin/env bash
# Build and install vitaGL with runtime shader caching enabled.
#
# The VitaSDK package is built without HAVE_SHADER_CACHE, so
# vglSetShaderCachePath() is a no-op and every launch recompiles all shaders.
# This script pins a known-good commit and installs a cache-enabled build into
# the active VitaSDK. Override the source directory with VITAGL_SRC.
#
# Usage:
#   export VITASDK=<vitasdk>
#   scripts/vita/build_vitagl.sh

set -euo pipefail

VITAGL_REPO="${VITAGL_REPO:-https://github.com/Rinnegatamante/vitaGL.git}"
VITAGL_COMMIT="${VITAGL_COMMIT:-ee075319f1a3220db2fd12f67ff69591e7db2ccc}"
VITAGL_SRC="${VITAGL_SRC:-$HOME/vita-build/vitaGL}"

: "${VITASDK:?Set VITASDK to the VitaSDK installation}"
command -v arm-vita-eabi-gcc >/dev/null 2>&1 || {
    echo "arm-vita-eabi-gcc not found; add \$VITASDK/bin to PATH" >&2
    exit 1
}

if [[ -d "$VITAGL_SRC/.git" ]]; then
    git -C "$VITAGL_SRC" fetch --quiet origin || true
else
    mkdir -p "$(dirname "$VITAGL_SRC")"
    git clone --quiet "$VITAGL_REPO" "$VITAGL_SRC"
fi
git -C "$VITAGL_SRC" checkout --quiet "$VITAGL_COMMIT"

make -C "$VITAGL_SRC" clean >/dev/null
make -C "$VITAGL_SRC" -j"$(nproc)" install \
    HAVE_SHADER_CACHE=1 \
    HAVE_VERTEX_LAYOUT_CACHE=1

LIB="$VITASDK/arm-vita-eabi/lib/libvitaGL.a"
CACHE_SYMBOLS="$(arm-vita-eabi-nm "$LIB" | grep -c "vgl_shader_cache_path" || true)"
if [[ "${CACHE_SYMBOLS:-0}" -eq 0 ]]; then
    echo "vitaGL installed without shader cache support" >&2
    exit 1
fi
echo "Installed cache-enabled vitaGL ($VITAGL_COMMIT) into $VITASDK"
