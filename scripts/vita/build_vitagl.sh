#!/usr/bin/env bash
# Build and install vitaGL with runtime shader caching enabled.
#
# The VitaSDK package is built with NO_DEBUG=1 and without HAVE_SHADER_CACHE, so
# vglSetShaderCachePath() is a no-op and every launch recompiles all shaders.
# Match the package's NO_DEBUG setting, add the shader cache, and disable the
# vitaGL splashscreen so it cannot hold the shader patcher during startup.
# Apply the shader-cache validation patch so a truncated cache file falls back
# to compilation instead of trusting corrupt offsets.
# Override the make flags with VITAGL_MAKE_FLAGS if a different combination is
# needed.
#
# Usage:
#   export VITASDK=<vitasdk>
#   scripts/vita/build_vitagl.sh

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
VITAGL_REPO="${VITAGL_REPO:-https://github.com/Rinnegatamante/vitaGL.git}"
VITAGL_COMMIT="${VITAGL_COMMIT:-ee075319f1a3220db2fd12f67ff69591e7db2ccc}"
VITA_MISC="${VITA_MISC:-$HOME/Workspace/games/vita/defold-vita-misc}"
VITAGL_SRC="${VITAGL_SRC:-$VITA_MISC/vitaGL}"
VITAGL_MAKE_FLAGS="${VITAGL_MAKE_FLAGS:-NO_DEBUG=1 HAVE_SHADER_CACHE=1 NO_SPLASHSCREEN=1}"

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
git -C "$VITAGL_SRC" checkout --quiet --force "$VITAGL_COMMIT"
git -C "$VITAGL_SRC" reset --hard --quiet "$VITAGL_COMMIT"

PATCH_FILE="$ROOT/scripts/vita/patches/vitagl-shader-cache-validation.patch"
[[ -f "$PATCH_FILE" ]] || { echo "Missing $PATCH_FILE" >&2; exit 1; }
git -C "$VITAGL_SRC" apply --whitespace=nowarn "$PATCH_FILE"

make -C "$VITAGL_SRC" clean >/dev/null
make -C "$VITAGL_SRC" -j"$(nproc)" install $VITAGL_MAKE_FLAGS

LIB="$VITASDK/arm-vita-eabi/lib/libvitaGL.a"
CACHE_SYMBOLS="$(arm-vita-eabi-nm "$LIB" | grep -c "vgl_shader_cache_path" || true)"
if [[ "${CACHE_SYMBOLS:-0}" -eq 0 ]]; then
    echo "vitaGL installed without shader cache support" >&2
    exit 1
fi
echo "Installed cache-enabled vitaGL ($VITAGL_COMMIT) into $VITASDK"
