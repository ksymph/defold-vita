# Vita roadmap

## Vision

A community homebrew target that runs Defold 2D games on a real PS Vita at
960×544, with a small, maintainable platform layer rather than a hard fork.

- Target tuple: `armv7-vita`
- Graphics: vitaGL over `sceGxm`, through Defold's existing `graphics_opengles`
- Scripting: LuaJITVita, JIT enabled, FFI disabled in v1
- Packaging: VPK with `eboot.bin`, `param.sfo`, and Defold's `game.*` archives
- Platform: homebrew only; no PSN/store or official Sony SDK path

## v0.1 definition of done

A 2D Defold project can be built as a VPK and run on hardware with:

- sprites, atlases, tilemaps, GUI, particle FX, bitmap fonts, and sound;
- gamepad, front touch, and basic motion input;
- PVRTC/ETC1 textures and cached shaders;
- stable frame pacing at 960×544;
- no 3D, native extension, LiveUpdate, or networking dependencies;
- clear build-time errors for unsupported project features.

## Current status

- **Phase:** 3 — Tooling (code-complete; CLI validated)
- **Last updated:** 2026-11-30
- **Done:** Phases 1–3 code-complete. The headless engine boots from `app0:`
  and the 2D engine runs on hardware. Run 5 launches without a crash: GUI text
  renders, the engine opens a 48 kHz sound device, the smoke script runs, and
  gamepad and front-touch events reach it. Run 6 adds gated frame stats and
  measures the smoke scene at 59.9–60.1 fps (avg 16.68 ms, p99 16.84 ms, no
  drops, 3 draw calls) with about 94 MiB free. Run 7 builds with `--tc`; the
  steady-state numbers are unchanged. Run 8 links a cache-enabled vitaGL built
  by `scripts/vita/build_vitagl.sh`, but its added vertex-layout cache rendered
  a black scene with only the GUI text. Run 9 matches the packaged vitaGL's
  `NO_DEBUG=1` and enables only the shader cache. The original smoke scene was
  invisible by construction: black clear color, a black sprite atlas, and
  tilemap tile index 0 (empty). Run 10 uses a bright checkerboard atlas, tile 1
  in a 2x2 block, a dark blue clear color, and a one-second tone; hardware now
  shows the background, sprite, tilemap, and GUI text. The shader cache works:
  `shader_cache_v1` held 12 files, the warm first frame is 4.7 s, and the 12.3 s
  scene-load stall is gone. Run 11 confirms the one-second tone; particles are
  now started from the first update because the component does not exist during
  script init. The install, LiveArea, root shader/resource packaging, shader
  compilation, gamepad map, and font glyph upload problems are fixed. Font glyph
  uploads use GL_LUMINANCE because vitaGL's GL_RED path dereferences a null
  conversion callback, and unpack alignment is left at 4 because vitaGL rejects
  `GL_UNPACK_ALIGNMENT`.
- **Remaining for v0.1:** make particles render and confirm the tone, confirm
  the compressed-texture path actually selects a compressed format, measure
  release pacing and the idle heap drift, validate editor bundling and
  `--validate-only`, check motion input and audio latency, and run the LuaJIT
  benchmark.
- **Blockers:** None on hardware. Vita3K still lacks `libshacccg.suprx` and
  rejects the audio port, so it cannot validate shaders or sound.
- **Next actions:**
  1. Install `vita-build-appimage/run12/vita-12-bundle.vpk`. The one-second tone
     now plays; the particle `play_particlefx` post moved from `init` to the
     first update, because the component does not exist yet during script init.
     Report whether particles appear and send `log.txt`.
  2. If particles still do not render, the `ParticleFX diag` lines now show the
     play result, created component count, start, and submitted item count.
  3. Confirm the compressed-texture path selects PVRTC/ETC1 at runtime; add a
     one-time format log if the profile falls back to RGBA.
  4. Build and measure a release bundle, validate editor bundling, sweep real
     2D projects, then start Phase 4.

Update this section whenever the current phase or next actions change.

## Phases

| Phase | Status | Deliverable | Acceptance |
| --- | --- | --- | --- |
| 0 — Toolchain spike | Done | VitaSDK CMake project, vitaGL triangle, VPK | Triangle VPK builds and installs; rendering blocked on `libshacccg.suprx` (see `KNOWLEDGE.md`) |
| 1 — Headless engine | Done | `armv7-vita` engine target, dlib runtime, LuaJITVita | `dmengine_headless` boots and loads a project from `app0:` (Vita3K) |
| 2 — 2D runtime | Done | Window/input/audio backend, `graphics_opengles` + vitaGL | Hardware smoke at 60 fps (run 6): avg 16.68 ms, p99 16.84 ms, no drops |
| 3 — Tooling | In progress | Bob platform, Vita bundler, editor command, validator | CLI bundling validated end to end on hardware; editor path pending |
| 4 — Performance/hardening | Not started | JIT tuning, shader cache/prewarm, memory and texture tuning | Stable 60 fps, no leaks, repeatable first/subsequent runs |
| 5 — Optional stretch | Not started | Sockets/LiveUpdate, FFI, native extensions, 3D | Only after v0.1 is solid |

## Workstreams

### Build and toolchain

- [x] Add `armv7-vita` to `scripts/build.py`, `BuildUtility.py`, and `build_constants.py`.
- [x] Add `sdk_vita.cmake` and `platform_vita.cmake`.
- [x] Add Vita dispatch branches to `platform.cmake` and `sdk.cmake`.
- [x] Pin VitaSDK, vitaGL, and the required tool/package versions.
- [x] Build and install a pinned, cache-enabled vitaGL
  (`scripts/vita/build_vitagl.sh`); `sdk_vita.cmake` warns on a cacheless build.
- [x] Build and package the Phase 0 triangle VPK (`scripts/vita/spike/`).
- [x] Verify cross-builds of LuaJIT, Box2D, mbedtls, zlib, and enabled font/audio deps.
- [ ] Add Vita output naming, stripping, and artifact installation (deferred).

### Runtime and platform

- [x] Add `DM_PLATFORM_NAME_VITA` and the `__vita__` branch in `platform.h`.
- [x] Implement `sys_vita.cpp` paths and filesystem glue.
- [x] Add POSIX fallback tags and Vita thread/mutex/time/file-descriptor support.
- [x] Stub sockets for v1 and make `dLib::FeaturesSupported` report no networking.
- [x] Implement `platform_window_vita.cpp` and disable the auxiliary GL context.
- [x] Add Vita logging, null crash handling, and unsupported profiler handling.

### Graphics, shaders, textures

- [x] Add the Vita branch to the OpenGL ES headers and version detection.
- [x] Build `graphics_opengles` for Vita without compute support.
- [x] Add Vita to Bob's GLES shader adapter and prefer `LANGUAGE_GLES_SM100`.
- [x] Add a PVRTC/ETC1 texture profile (OS_ID_VITA is defined).
- [x] Exercise `--tc` compressed builds on hardware (run 7).
- [ ] Verify the runtime selects PVRTC/ETC1 instead of the RGBA fallback.
- [x] Validate built-in 2D shaders through vitaGL's GLSL translator (smoke run 5,
  hardware).
- [x] Add shader cache wiring (`vglSetShaderCachePath`); prewarm policy remains manual.
- [x] Build vitaGL with `HAVE_SHADER_CACHE` and `HAVE_VERTEX_LAYOUT_CACHE`
  (`scripts/vita/build_vitagl.sh`), and log the cache file count at window open.
- [ ] Verify warm-cache boots and cache invalidation across engine/game updates.
- [x] Add frame-time, memory, and draw-call logging for hardware runs
  (`vita.frame_stats`).

### Audio and input

- [x] Implement `device_vita.cpp` with `sceAudioOut`.
- [x] Map `SceCtrl` buttons/axes and `SceTouch` to the existing `dmPlatform` API.
- [x] Add a Vita entry to `default.gamepads`.
- [x] Validate gamepad and front touch on hardware (smoke run 5).
- [ ] Validate audio latency, motion input, and touch/gamepad edge cases (manual).

### LuaJIT

- [x] Add `external/luajit/vita.patch` based on LuaJITVita.
- [x] Wire `vita.patch` into `external/luajit/CMakeLists.txt`; add Vita
  definitions and matching host-generator enum flags.
- [x] Enable JIT, disable FFI/GC64, and link the VM memblock libraries.
- [ ] Run the LuaJITVita benchmark on hardware and record results in `KNOWLEDGE.md` (manual).

### Bob, bundler, editor

- [x] Add `Platform.Armv7Vita` and `PlatformArchitectures.Vita`.
- [x] Add the Vita shader adapter and texture-profile matching.
- [x] Implement `VitaBundler` and VPK packaging.
- [x] Add the editor bundle command and bundle settings.
- [ ] Validate editor bundling and `--validate-only` with `DEFOLD_VITA_ENGINE` set.
- [x] Add `VitaCompatibility` build-time validation and a `--validate-only` check.
- [x] Document local engine artifact discovery (`--binary-output` or `DEFOLD_VITA_ENGINE`).

### Documentation and validation

- [ ] Keep this roadmap current.
- [ ] Record durable findings in `KNOWLEDGE.md`.
- [ ] Record scope/architecture changes in `DECISIONS.md`.
- [x] Validate the Phase 0 triangle VPK installs and boots in Vita3K
  (rendering blocked on `libshacccg.suprx`).
- [x] Add `scripts/vita/smoke/` and a packaging test checklist.
- [x] Validate the 2D smoke scene on hardware (run 5: rendering, gamepad, touch).

## Parked ideas

- Native GXM backend for performance or licensing reasons.
- Sockets and LiveUpdate over Wi-Fi.
- FFI and statically linked native extensions.
- 3D support, PBR, skinning, compute, and vector fonts.
- SDL2 as an input/audio shim instead of direct VitaSDK calls.

Move an idea out of this list only when it becomes an active phase or ADR.

## Update protocol

- Change the status table and the **Current status** block together.
- Mark items done only when the acceptance criterion is met.
- If a task is blocked, add the reason and a link to the relevant `KNOWLEDGE.md` note.
- Keep dates and status words consistent: `Not started`, `Next`, `In progress`,
  `Blocked`, `Done`, `Deferred`.
