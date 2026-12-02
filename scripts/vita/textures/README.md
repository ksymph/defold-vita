# Vita texture comparison

A small 960x544 project that shows the three Vita texture paths:

| Texture | Path | Expected runtime format |
| --- | --- | --- |
| Smooth 256x256 RGBA | `main/smooth_rgba.png` | PVRTC4 (format 11) |
| High-frequency 256x256 RGB | `main/opaque/detail_rgb.png` | ETC1 (format 12) |
| Crisp 256x256 UI RGBA | `main/ui/ui_rgba.png` | Uncompressed RGBA |

The project uses `game.texture_profiles`:

- `**/ui/**` selects `Uncompressed`.
- `**/opaque/**` selects `Opaque`, which lists ETC1 first.
- Everything else selects `Default`, which lists PVRTC4 first.

Build with texture compression and the release engine:

```sh
export DYNAMO_HOME=<dynamo_home>
export VITASDK=<vitasdk>
scripts/vita/textures/build.sh \
    --engine "$DYNAMO_HOME/bin/armv7-vita/dmengine_release" \
    --output /tmp/vita-textures.vpk
```

Regenerate the images with `python3 scripts/vita/textures/generate_textures.py`
(requires Pillow).

On the console:

- The initial view shows all three at 0.68 scale.
- Cross shows the smooth RGBA texture full size.
- Square shows the ETC1 texture full size.
- Circle shows the uncompressed UI texture full size.
- Triangle returns to the side-by-side view.

Check that UI text and 1px rules stay crisp, and that the smooth gradients do not
show block artifacts. The 8px checkerboard is a worst case and may blur.

The engine logs `Vita texture: <path> format=<n>` for the two transcoded atlases.
Uncompressed textures do not log that line. `scripts/vita/perf/analyze.py
--expect-textures` checks the formats when the final `log.txt` is supplied.

The engine clears desktop BC/ASTC formats on Vita, so the opaque atlas should
report ETC1 (format 12) on both hardware and Vita3K. A BC1 (format 17) line
means the format-support guard is missing or stale.
