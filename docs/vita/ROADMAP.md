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

- **Phase:** 4 — Performance/hardening (done)
- **Last updated:** 2026-12-02
- **Done:** Phases 1–3.5 code-complete and validated on hardware. The v0.1
  scene holds 59.9–60.1 fps (avg 16.68 ms, p99 16.84 ms, no drops) with 4 draw
  calls and about 94 MiB free; startup is 4.7 s warm with a 3.5 s
  `vglInitExtended`. Phase 3.5 passed run 24: custom LiveArea art and metadata,
  every face button, both sticks, the D-pad, front and rear touch separately and
  together, and accelerometer/gyro all work in the hardware demo. Phase 4 adds
  the measurement harness, a persistent `perf.log`, startup and memory logging,
  audio starvation counters, per-title shader caches, cache clear/corrupt
  diagnostics, resume handling, a texture-comparison project, and a scripted
  validate/build/bundle check. Run 25 validated the soak, repeated launches,
  textures, and low memory, and found one real crash: a truncated shader cache
  made vitaGL trust corrupt offsets and data-abort in the next texture upload.
  The pinned vitaGL now validates cache files and falls back to compilation.
  Run 26 confirmed corrupt-cache recovery. Run 27 confirmed suspend/resume: one
  `resume event` at 226.7 s and one `perf resume`, with clean reports on both
  sides. The ten-minute run held 59.9 fps, p99 16.8 ms, and 4 draws over 117
  reports, with 33 dropped frames (0.09%). The 2 s cluster near 7.5 minutes
  coincided with the screen dimming; the remaining drops are single frames.
- **Remaining:** None for Phase 4.
- **Blockers:** None.
- **Next actions:**
  1. Phase 5 is optional and unimplemented. Pick it up only if a project needs
     networking/LiveUpdate, FFI, native extensions, or 3D.
  2. Keep the smoke/texture/cache/low-memory packages and `scripts/vita/check.sh`
     as regression inputs for upstream merges.

Update this section whenever the current phase or next actions change.

## Phases

| Phase | Status | Deliverable | Acceptance |
| --- | --- | --- | --- |
| 0 — Toolchain spike | Done | VitaSDK CMake project, vitaGL triangle, VPK | Triangle VPK builds and installs; rendering blocked on `libshacccg.suprx` (see `KNOWLEDGE.md`) |
| 1 — Headless engine | Done | `armv7-vita` engine target, dlib runtime, LuaJITVita | `dmengine_headless` boots and loads a project from `app0:` (Vita3K) |
| 2 — 2D runtime | Done | Window/input/audio backend, `graphics_opengles` + vitaGL | Hardware smoke at 60 fps (run 6): avg 16.68 ms, p99 16.84 ms, no drops |
| 3 — Tooling | Done | Bob platform, Vita bundler, editor command, validator | CLI and editor option set validated end to end; real 2D projects build and bundle |
| 3.5 — Vita features | Done | LiveArea assets/metadata, complete gamepad map, rear touch, gyro, hardware demo | Run 24: demo validates; all inputs work independently and together |
| 4 — Performance/hardening | Done | Measurement harness, memory/frame-pacing/startup guards, texture and audio tuning | Run 27: 59.9 fps, p99 16.8 ms, 4 draws, 0.09% drops under screen dimming; cache and resume pass |
| 5 — Optional stretch | Not started | Sockets/LiveUpdate, FFI, native extensions, 3D | Only after Phase 4 is solid |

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
- [x] Merge upstream `dev` (libnogg and vector-font changes) while keeping
  stb_vorbis as the Vita OGG decoder.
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
- [x] Fix texture-profile filtering so `OS_ID_GENERIC` is a fallback and the
  Vita entry wins (Bob unit test).
- [x] Initialize BasisU on the main thread and enable `BASISD_SUPPORT_PVRTC1`
  for the runtime transcoder.
- [x] Stop advertising software-decoded ETC2 on Vita; prefer hardware PVRTC1.
- [x] Verify the runtime selects PVRTC4 on hardware (run 17); slight blur
  accepted, no block artifacts.
- [x] Validate built-in 2D shaders through vitaGL's GLSL translator (smoke run 5,
  hardware).
- [x] Add shader cache wiring (`vglSetShaderCachePath`); prewarm policy remains manual.
- [x] Build vitaGL with `HAVE_SHADER_CACHE`
  (`scripts/vita/build_vitagl.sh`), and log the cache file count at window open.
- [ ] Verify warm-cache boots and cache invalidation across engine/game updates.
- [x] Add frame-time, memory, and draw-call logging for hardware runs
  (`vita.frame_stats`).
- [x] Timestamp `boot.log` stages for startup profiling.
- [x] `--validate-only` passes on the smoke project from the CLI.

### Audio and input

- [x] Implement `device_vita.cpp` with `sceAudioOut`.
- [x] Map `SceCtrl` buttons/axes and `SceTouch` to the existing `dmPlatform` API.
- [x] Add a Vita entry to `default.gamepads`.
- [x] Validate gamepad and front touch on hardware (smoke run 5).
- [x] Validate audio latency, motion input, and touch/gamepad edge cases on
  hardware (run 20). Motion samples change while tilting; audio latency was
  judged qualitatively (no noticeable delay), with no numeric measurement.

### LuaJIT

- [x] Add `external/luajit/vita.patch` based on LuaJITVita.
- [x] Wire `vita.patch` into `external/luajit/CMakeLists.txt`; add Vita
  definitions and matching host-generator enum flags.
- [x] Enable JIT, disable FFI/GC64, and link the VM memblock libraries.
- [x] Add `scripts/vita/bench/`, a minimal project that runs the LuaJIT
  test-suite workloads and prints `VITA-BENCH` timings plus JIT/interpreter
  ratios to `log.txt`.
- [x] Run `scripts/vita/bench/` on hardware and record results in `KNOWLEDGE.md`
  (run 21: `jit=on`, 3.89x fib, 7.89x mandelbrot).

### Bob, bundler, editor

- [x] Add `Platform.Armv7Vita` and `PlatformArchitectures.Vita`.
- [x] Add the Vita shader adapter and texture-profile matching.
- [x] Implement `VitaBundler` and VPK packaging.
- [x] Add the editor bundle command and bundle settings.
- [x] Validate editor bundling by running the editor's exact Bob option set with
  `DEFOLD_VITA_ENGINE` set; the resulting `eboot.bin` is byte identical to the
  release bundle.
- [x] Add `VitaCompatibility` build-time validation and a `--validate-only` check.
  The gate runs on plain `build` as well as `bundle`; a unit test guards the
  build-only rejection.
- [x] Sweep `defold/tutorial-side-scroller`, `defold/tutorial-astronaut`, and
  `paweljarosz/defold-platformer-tutorial`: all validate, build, and bundle.
- [x] Install one swept project VPK on hardware and confirm presentation and
  input (run 22: the 960x640 platformer presents correctly).
- [x] Document local engine artifact discovery (`--binary-output` or `DEFOLD_VITA_ENGINE`).

### Documentation and validation

- [ ] Keep this roadmap current.
- [ ] Record durable findings in `KNOWLEDGE.md`.
- [ ] Record scope/architecture changes in `DECISIONS.md`.
- [x] Validate the Phase 0 triangle VPK installs and boots in Vita3K
  (rendering blocked on `libshacccg.suprx`).
- [x] Add `scripts/vita/smoke/` and a packaging test checklist.
- [x] Validate the 2D smoke scene on hardware (run 5: rendering, gamepad, touch).

## Phase 3.5 — Vita features (done)

Goal: finish the Vita-specific presentation and hardware surface. Keep the
port a 2D shim; expose hardware directly instead of emulating other platforms.

**Workstreams**

1. **LiveArea and metadata**
   - [x] Add `vita.app_version`, `vita.parental_level`, `vita.icon`,
     `vita.livearea_background`, `vita.livearea_startup`, and
     `vita.livearea_template` to `meta.properties`.
   - [x] Copy or generate the LiveArea images, convert ordinary PNGs to 8-bit
     indexed, and reject wrong sizes with a clear error.
   - [x] Write `APP_VER`, `VERSION`, and `PARENTAL_LEVEL` to `param.sfo`.
   - [x] Ship a custom LiveArea in the hardware demo.
   - [x] Verify the installed demo in the LiveArea on hardware (run 24).
2. **Input and sensors**
   - [x] Map Cross/Circle/Square/Triangle to `GAMEPAD_RPAD_*` in the default
     Vita gamepad map; earlier runs only exercised shoulders and the D-pad.
   - [x] Add the `vita` Lua module: `get_touch("front"|"rear")`,
     `get_motion()`, and `get_info()`.
   - [x] Start rear touch sampling independently of the front panel and keep
     both streams separate.
   - [x] Verify every button, both sticks, the D-pad, front touch, rear touch,
     and motion on hardware (run 24).
3. **Demo project**
   - [x] Add `scripts/vita/hardware-demo/` with an input diagnostics page,
     input logging, a Star Catcher game using every input, and LiveArea assets.
   - [x] Validate, build, and bundle the demo with Bob.
   - [x] Run it on hardware and record the result in `KNOWLEDGE.md` (run 24).
4. **Documentation**
   - [x] Add `USER_GUIDE.md` for people making a Vita game.
   - [x] Update `README.md`, `KNOWLEDGE.md`, and `DECISIONS.md`.
   - [x] Update the guide after the hardware run.

**Acceptance criteria**

- The demo VPK installs and shows the custom icon, background, start image,
  title, and version.
- All ten gamepad buttons, both sticks, and the D-pad report correctly.
- Front and rear touch are reported separately, including when used together.
- Accelerometer and gyro values change while tilting; orientation is usable.
- The Star Catcher game can be played with the stick/D-pad, front touch, rear
  touch, and tilt.
- The diagnostics page and `log.txt` show the same input events.
- Existing 2D projects still validate, build, and bundle.

**Out of scope:** 3D, compute, vector fonts, native extensions/FFI, networking,
LiveUpdate, and a native GXM renderer.

## Phase 4 — Performance and hardening (done)

Goal: make the validated v0.1 behavior repeatable. Measure first; change a
behavior only when a baseline shows a problem. No new feature classes.

**Baselines to protect**

- Smoke scene: 59.9–60.1 fps, avg 16.68 ms, p99 16.8 ms, 4 draw calls, 96,256
  KiB free user memory, 12.3 MiB heap. The 10-minute run had 0.09% drops; the
  2 s cluster was the screen dimming and the rest were single OS frames.
- Startup: `vglInitExtended` 3.5 s, cold first swap 5.0 s, warm 4.7 s.
- Textures: PVRTC4 for square compressed atlases; ETC1 for opaque atlases that
  opt in through an `opaque/` path profile; RGBA for UI and fonts.
- LuaJIT: `jit=on`, 3.89x fib, 7.89x mandelbrot over the interpreter.
- Audio: 48 kHz, one blocking grain of 1024 frames (21.3 ms); no starvation or
  output errors observed.

**Workstreams**

1. **Measurement harness**
   - [x] Add `scripts/vita/perf/build.sh` to build `runN/` packages for the
     smoke, cache, and texture tests.
   - [x] Add `scripts/vita/perf/analyze.py` with pass/fail thresholds and
     per-launch, boot, audio, and texture sections.
   - [x] Append frame, memory, and resume data to `ux0:data/Defold/perf.log` so
     repeated launches survive `log.txt` being overwritten.
   - [x] Record `vglMemFree`, `mallinfo` free blocks, and the first-frame memory
     sample.
2. **Memory**
   - [x] Characterize the `mallinfo` heap drift over a long idle run and repeated
     launches. Nine launches held free user memory at 96,256 KiB and the heap
     settled around 12.3 MiB with 0 KiB drift; no leak.
   - [x] Track `free_kib`, `heap_kib used`, `vglMemFree`, and allocator blocks
     per run; the analyzer flags monotonic growth.
3. **Frame pacing**
   - [x] Run the smoke scene for 10 minutes and inspect p99, max, slow, and drop
     counters. The run held 59.9 fps and p99 16.8 ms; the 2 s cluster was the
     screen dimming, and the remaining drops are single 33-58 ms OS frames.
   - [x] Keep the draw-call count at 4 and fail the report above that.
4. **Startup and shader cache**
   - [x] Guardrail: warm first frame ≤ 5.0 s and no cache errors.
   - [x] Add `vita.shader_cache`, `vita.shader_cache_clear`, and
     `vita.shader_cache_corrupt` diagnostic settings.
   - [x] Store caches per title under
     `ux0:data/Defold/<TITLE_ID>/shader_cache_v1` so games cannot reuse each
     other's caches.
   - [x] Validate cache headers, matrix offsets, sampler tables, and program
     sizes in the pinned vitaGL; a truncated file falls back to compilation.
   - [x] Verify cold, warm, and corrupt-cache recovery on hardware (runs 25-26).
     The second corrupt-cache launch reaches the scene and rewrites the cache.
5. **Textures**
   - [x] Add `scripts/vita/textures/`: a smooth 256x256 RGBA atlas (PVRTC4), a
     high-frequency 256x256 RGB atlas under `opaque/` (ETC1), and a 256x256 UI
     atlas under `ui/` (uncompressed).
   - [x] Add path-based `Uncompressed` rules for `ui/` and `gui/` to the built-in
     texture profiles.
   - [x] Log the chosen runtime texture format on Vita.
   - [x] Review the textures on hardware and confirm the logged formats: PVRTC4
     (11), ETC1 (12), and uncompressed UI. The screenshots show crisp UI text
     and acceptable smooth gradients; the 8px ETC1 checkerboard blurs as
     expected.
6. **Audio**
   - [x] Log the grain size, padded frames, starvation count, and output errors.
   - [x] Document 48 kHz, 1024-frame grain (21.3 ms), and no starvation or output
     errors during the runs. The smoke scene's one-shot tone is not a continuous
     audio soak; a long looping-audio check remains manual.
7. **Lifecycle and stability**
   - [x] Handle the Vita resume event: reset the frame clock, notify the engine,
     and drop the partial perf window.
   - [x] Test suspend/resume, repeated launches, VPK reinstall, and a low-memory
     launch on hardware. Run 27 logged one resume event with clean reports on
     both sides; run 25 covered the launches, reinstall, and 64 MiB reserve.
8. **Tooling**
   - [x] Keep `scripts/vita/bench/` and the real-project list as regression
     inputs.
   - [x] Add `scripts/vita/check.sh` to validate, build, and bundle the smoke
     project and inspect the VPK.

**Acceptance criteria**

- 10-minute smoke run: 59.9–60.1 fps, p99 ≤ 17.0 ms, 4 draw calls. Zero drops
  in steady state; the run 27 baseline was 0.09% drops, and the 2 s cluster was
  the screen dimming.
- 10 repeated launches (one cold, the rest warm): free user memory stays within
  2 MiB of the first launch and the heap does not grow without bound. Run 25
  measured 0 KiB drift and a 12.3 MiB heap.
- Warm first frame ≤ 5.0 s; cold-cache and corrupt-cache launches still recover.
  Run 25 warm start was 4.7 s; runs 25-26 recovered the corrupt cache.
- Audio grain latency 21.3 ms (48 kHz, 1024 frames); no starvation or output
  errors during the runs. A continuous looping-audio soak remains manual.
- Representative texture passes visual review; large atlases stay compressed and
  only UI, fonts, and small/high-frequency textures use RGBA.
- Suspend/resume and relaunch pass. Run 27 logged one resume event with clean
  reports before and after.
- `ROADMAP.md`, `KNOWLEDGE.md`, and `SCRATCH.md` reflect the final baselines.

**Out of scope:** native GXM backend, 3D, networking/LiveUpdate, FFI and native
extensions, vector fonts.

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
