# Vita performance and hardening harness

Phase 4 measures before it changes behavior. The engine appends frame, memory,
and startup data to files on the console; this directory builds the measurement
packages and turns the pulled files into a pass/fail report.

## Files on the console

| File | Contents |
| --- | --- |
| `ux0:data/Defold/perf.log` | Appended across launches. `=== launch`, `First presented frame`, `perf` reports, `perf start`/`perf mem`, and `perf resume` lines. |
| `ux0:data/Defold/boot.log` | Appended before the engine log exists. Cache counts before/after init, `vglInitExtended`, first swap, resume events. |
| `ux0:data/Defold/log.txt` | Overwritten each launch. Startup marker, first-frame memory, texture formats, audio counters, errors. Periodic `perf` reports are only in `perf.log`. |

`perf.log` is written only when `vita.frame_stats = 1`. It is capped at 512 KiB
and restarted on the next launch after that.

## Build a run

```sh
export DYNAMO_HOME=<dynamo_home>
export VITASDK=<vitasdk>
scripts/vita/perf/build.sh --run 25 --output-dir <runs-dir> \
    --engine "$DYNAMO_HOME/bin/armv7-vita/dmengine_release" --project all
```

`--project` is `smoke`, `textures`, `cache`, `lowmem`, or `all`. The output
directory gets `run25/vita-25-smoke.vpk`, `run25/vita-25-textures.vpk`,
`run25/vita-25-cache.vpk`, and `run25/vita-25-lowmem.vpk`, plus `build.txt` and
`build-info.txt`.

## Suggested hardware session

1. **Cold and warm launches.** Delete
   `ux0:data/Defold/DEFOLDSMK/shader_cache_v1` in VitaShell. Launch the smoke
   VPK, wait for the scene, close it. Launch it again and let it run. This gives
   a cold and a warm `boot.log` block.
2. **Ten cold launches for memory.** Launch the smoke VPK ten times, letting each
   reach the scene for a few seconds, then close it. Every launch appends a
   `perf start` line to `perf.log`.
3. **Ten-minute soak.** Launch the smoke VPK and leave it for ten minutes.
   Press the PS button once and resume to exercise the resume path. Close it.
4. **Cache recovery.** Launch the cache VPK (`DEFOLDCCH`) once to populate its
   cache, close it, then launch it again. The second launch truncates the cache
   before init and must still reach the scene.
5. **Textures.** Launch the texture VPK (`DEFOLDTEX`). Check the side-by-side
   view, then Cross/Square/Circle/Triangle for the full-size smooth, ETC1, and
   UI views. Crisp UI text should stay sharp; the high-frequency checkerboard may
   blur.
6. **Low memory.** Launch the low-memory VPK (`DEFOLDLOW`). It reserves 64 MiB
   before graphics init. Confirm the scene still loads and runs, then close it.

Copy `perf.log` and `boot.log` from `ux0:data/Defold/` into the run directory
after the session. Also copy `log.txt` as `log-soak.txt` after the ten-minute
soak and as `log-textures.txt` after the texture test, because `log.txt` is
overwritten on every launch.

## Analyze

```sh
# Smoke launches only (cold/warm, ten launches, ten-minute soak).
scripts/vita/perf/analyze.py <runs-dir>/run25 \
    --title "Vita 2D Smoke" --title-id DEFOLDSMK \
    --log log-soak.txt --output report-smoke.md

# Cache-recovery launches.
scripts/vita/perf/analyze.py <runs-dir>/run25 \
    --title "Vita Cache Test" --title-id DEFOLDCCH \
    --output report-cache.md

# Texture formats.
scripts/vita/perf/analyze.py <runs-dir>/run25 \
    --title "Vita Texture Test" --title-id DEFOLDTEX --expect-textures \
    --log log-textures.txt --output report-textures.md

# Low-memory launch.
scripts/vita/perf/analyze.py <runs-dir>/run25 \
    --title "Vita Low Memory" --title-id DEFOLDLOW --output report-lowmem.md
```

The script writes `report.md` and exits non-zero when a guard fails.

## Initial guardrails

| Guard | Default |
| --- | --- |
| Minimum average fps per report | 59.5 |
| Maximum p99 frame time | 17.0 ms |
| Dropped frames | 0 in steady state; 0.1% budget for a long soak |
| Draw calls | 4 |
| Warm first swap | 5000 ms |
| Free-memory drift across launches | 2048 KiB |
| Free-memory drop within the longest run | 4096 KiB |
| Heap growth within the longest run | 4096 KiB |
| Audio starvations / errors | 0 / 0 |
| Smooth texture format | RGBA PVRTC4 |
| Opaque texture format | RGB ETC1 |
| UI texture | uncompressed |

The memory and audio limits are starting points; adjust them only after a
hardware run shows normal allocator or mixer behavior. Record the observed
values in `docs/vita/KNOWLEDGE.md`.

For a ten-minute run, use `--max-drops 35` to allow the 0.1% budget. A screen
dim or system overlay can produce a short cluster that still trips the per-report
p99 check; note the time and review the steady-state reports around it. The
run 27 baseline had 33 drops in 117 reports and the only cluster was the screen
dimming.

## Notes

- The smoke VPK uses `write_log_file = 2`, so `log.txt` is available for the
  final launch.
- `vita.shader_cache_clear = 1` forces a cold launch on every start.
  `vita.shader_cache_corrupt = 1` truncates existing cache files before init.
  Both are diagnostic settings; leave them at `0` for normal builds. The pinned
  vitaGL validates cache files and recompiles a truncated one; apply
  `scripts/vita/patches/vitagl-shader-cache-validation.patch` through
  `scripts/vita/build_vitagl.sh`.
- Vita3K does not write shader cache files, so cold/warm/corrupt recovery must be
  checked on hardware.
- The texture VPK builds with `--tc` and uses `game.texture_profiles` to select
  PVRTC4 for the smooth atlas, ETC1 for the opaque atlas, and RGBA for the UI
  atlas.
