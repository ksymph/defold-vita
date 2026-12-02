#!/usr/bin/env bash
# Build the Vita 2D smoke project and, when an engine ELF is supplied, package
# it as a VPK.
#
# Usage:
#   scripts/vita/smoke/build.sh --engine <dmengine ELF> [--output <file.vpk>]
#                                [--project-dir <dir>] [--variant debug|release]
#                                [--setting section.key=value ...]
#                                [--title <name>] [--title-id <ABCDEFGHI>]
#                                [--texture-compression]
#
# Requires DYNAMO_HOME with share/java/bob-light.jar and VITASDK.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
PROJECT="$ROOT/scripts/vita/smoke/project"
ENGINE=""
OUTPUT=""
TC_ARG=""
VARIANT="debug"
SETTINGS=()
TITLE="Defold Vita 2D Smoke"
TITLE_ID="DEFOLDSMK"

while [[ $# -gt 0 ]]; do
    case "$1" in
        --engine) ENGINE="${2:-}"; shift 2 ;;
        --output) OUTPUT="${2:-}"; shift 2 ;;
        --project-dir) PROJECT="${2:-}"; shift 2 ;;
        --variant) VARIANT="${2:-}"; shift 2 ;;
        --setting) SETTINGS+=("${2:-}"); shift 2 ;;
        --title) TITLE="${2:-}"; shift 2 ;;
        --title-id) TITLE_ID="${2:-}"; shift 2 ;;
        --texture-compression) TC_ARG="--tc"; shift ;;
        -h|--help) sed -n '2,13p' "$0"; exit 0 ;;
        *) echo "Unknown argument: $1" >&2; exit 2 ;;
    esac
done

: "${DYNAMO_HOME:?Set DYNAMO_HOME (run scripts/build.py shell)}"
: "${VITASDK:?Set VITASDK}"
BOB_LIGHT="$DYNAMO_HOME/share/java/bob-light.jar"
[[ -f "$BOB_LIGHT" ]] || { echo "Missing $BOB_LIGHT; run build.py build_bob_light" >&2; exit 1; }
[[ -d "$PROJECT" ]] || { echo "Project not found: $PROJECT" >&2; exit 1; }

WORK="${TMPDIR:-/tmp}/defold-vita-smoke"
rm -rf "$WORK"
mkdir -p "$WORK"
cp -a "$PROJECT/." "$WORK/"
# Bob resolves /builtins; merge the engine and font builtins into the work dir.
cp -a "$ROOT/engine/engine/content/builtins/." "$WORK/builtins/"
cp -a "$ROOT/engine/font/content/builtins/." "$WORK/builtins/"

if [[ ${#SETTINGS[@]} -gt 0 ]]; then
    python3 - "$WORK/game.project" "${SETTINGS[@]}" <<'PY'
import sys

path = sys.argv[1]
overrides = {}
for item in sys.argv[2:]:
    if "=" not in item or "." not in item.split("=", 1)[0]:
        raise SystemExit("--setting must be section.key=value: " + item)
    key, value = item.split("=", 1)
    section, name = key.split(".", 1)
    overrides.setdefault(section, {})[name] = value

with open(path, "r", encoding="utf-8") as handle:
    lines = handle.read().splitlines()

# Find the keys that already exist so we replace instead of duplicating them.
existing = {}
section = None
for line in lines:
    stripped = line.strip()
    if stripped.startswith("[") and stripped.endswith("]"):
        section = stripped[1:-1]
        existing.setdefault(section, set())
    elif section is not None and "=" in stripped and not stripped.startswith("#"):
        existing[section].add(stripped.split("=", 1)[0].strip())

out = []
section = None
written = set()
for line in lines:
    stripped = line.strip()
    if stripped.startswith("[") and stripped.endswith("]"):
        section = stripped[1:-1]
        out.append(line)
        # Add missing keys right after the section header.
        for name, value in overrides.get(section, {}).items():
            if name not in existing.get(section, set()):
                out.append(f"{name} = {value}")
                written.add((section, name))
        continue
    if section in overrides and "=" in stripped and not stripped.startswith("#"):
        name = stripped.split("=", 1)[0].strip()
        if name in overrides[section]:
            out.append(f"{name} = {overrides[section][name]}")
            written.add((section, name))
            continue
    out.append(line)

for section_name, values in overrides.items():
    missing = [(name, value) for name, value in values.items()
               if (section_name, name) not in written]
    if missing:
        out.append(f"[{section_name}]")
        for name, value in missing:
            out.append(f"{name} = {value}")

with open(path, "w", encoding="utf-8") as handle:
    handle.write("\n".join(out) + "\n")
PY
fi

java -cp "$BOB_LIGHT" com.dynamo.bob.Bob \
    --root "$WORK" \
    --platform armv7-vita \
    --variant "$VARIANT" \
    --output build/default \
    $TC_ARG \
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
       "$STAGE/build_input_data.json"

"$VITASDK/bin/vita-elf-create" "$ENGINE" "$STAGE/dmengine.velf"
"$VITASDK/bin/vita-make-fself" -s "$STAGE/dmengine.velf" "$STAGE/eboot.bin"
"$VITASDK/bin/vita-mksfoex" -s TITLE_ID="$TITLE_ID" -d ATTRIBUTE2=12 \
    "$TITLE" "$STAGE/param.sfo"

cd "$STAGE"

# Include every compiled top-level resource (shader_*.spc, _generated_*.sprite,
# game.projectc, and the resource folders). The engine resolves them from app0:/.
PACK_ARGS=(-s param.sfo -b eboot.bin)
for entry in *; do
    case "$entry" in
        _BobBuildState_|digest_cache|game.graph.json|build_input_data.json|dmengine|dmengine.velf|eboot.bin|param.sfo|sce_sys|*.vpk)
            continue
            ;;
    esac
    PACK_ARGS+=(-a "$entry=$entry")
done
"$VITASDK/bin/vita-pack-vpk" "${PACK_ARGS[@]}" "$OUTPUT"

echo "Wrote $OUTPUT"
