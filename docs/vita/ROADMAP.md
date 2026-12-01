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

- **Phase:** 4 — Performance/hardening (planned)
- **Last updated:** 2026-11-30
- **Done:** Phases 1–3 code-complete. Every v0.1 feature class is validated on
  hardware: sprites, tilemaps, GUI and DF fonts, particles, OGG audio, gamepad,
  front touch, and shader caching. The scene holds 59.9–60.1 fps (avg 16.68 ms,
  p99 16.84 ms, no drops) with 4 draw calls and about 94 MiB free. The
  cache-enabled vitaGL holds 12 shader files, cuts the warm first frame to
  4.7 s, and removes the 12.3 s scene-load stall. The compressed-texture path
  now initializes BasisU on the main thread before resource jobs, and the
  transcoder is built with PVRTC1 support; run 14 crashed because the main and
  worker threads raced on the function-local static guard. Run 15 no longer
  crashed and rendered correctly, but selected ETC2; vitaGL decodes ETC2 to
  uncompressed RGBA in software. Runs 16-17 disabled all ETC2 detection paths,
  and run 17 selected PVRTC4 with acceptable slight blur and no block
  artifacts. Release run 18 reaches the first frame in 5.7 s; timestamped
  `boot.log` shows `vglInitExtended` taking 3.5 s and the first swap at 5.66 s.
  Run 19 with `NO_SPLASHSCREEN=1` keeps the same 3.58 s init but reaches the
  first swap at 4.69 s (first frame 4704 ms) and holds 59.9 fps. Startup
  optimization is pinned here; the remaining 3.5 s is GXM init and is accepted.
  Three MIT 2D tutorial projects (side-scroller, astronaut, platformer) validate,
  build, and bundle unchanged; the only findings are display-size warnings,
  the shared default title id, and desktop-oriented input bindings. The Vita gate
  now also runs on a plain `build`, not just `bundle` and `--validate-only`.
  Run 20 confirmed accelerometer samples while tilting the console. Run 21
  confirmed JIT is on, with 3.89x (`fib`) and 7.89x (`mandelbrot`) speedups over
  the interpreter. Run 22 confirmed the 960x640 platformer presents correctly.
  Install, LiveArea, root shader/resource packaging, gamepad mapping, and font
  glyph uploads are fixed; font glyphs use GL_LUMINANCE because vitaGL's GL_RED
  path dereferences a null conversion callback, and unpack alignment is left at
  4 because vitaGL rejects `GL_UNPACK_ALIGNMENT`.
- **Remaining for v0.1:** none. Audio latency was checked qualitatively (the
  one-second tone plays without a noticeable delay); no numeric latency was
  captured. 1280x720/1280x768 presentation is still unverified.
- **Blockers:** None on hardware. Vita3K still lacks `libshacccg.suprx` and
  rejects the audio port, so it cannot validate shaders or sound.
- **Next actions:**
  1. Build the repeat-run measurement harness described in the Phase 4 plan.
  2. Characterize memory across cold launches and a long idle run.
  3. Record the first Phase 4 baseline before changing behavior.
  4. Keep startup, texture, and JIT policies pinned unless a measured regression
     appears.

Update this section whenever the current phase or next actions change.

## Phases

| Phase | Status | Deliverable | Acceptance |
| --- | --- | --- | --- |
| 0 — Toolchain spike | Done | VitaSDK CMake project, vitaGL triangle, VPK | Triangle VPK builds and installs; rendering blocked on `libshacccg.suprx` (see `KNOWLEDGE.md`) |
| 1 — Headless engine | Done | `armv7-vita` engine target, dlib runtime, LuaJITVita | `dmengine_headless` boots and loads a project from `app0:` (Vita3K) |
| 2 — 2D runtime | Done | Window/input/audio backend, `graphics_opengles` + vitaGL | Hardware smoke at 60 fps (run 6): avg 16.68 ms, p99 16.84 ms, no drops |
| 3 — Tooling | Done | Bob platform, Vita bundler, editor command, validator | CLI and editor option set validated end to end; real 2D projects build and bundle |
| 4 — Performance/hardening | Planned | Measurement harness, memory/frame-pacing/startup guards, texture and audio tuning | Plan in this file; stable 60 fps, bounded memory, repeatable first/subsequent runs |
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

## Phase 4 — Performance and hardening (planned)

Goal: make the validated v0.1 behavior repeatable. Measure first; change a
behavior only when a baseline shows a problem. No new feature classes.

**Baselines to protect**

- Smoke scene: 59.9–60.1 fps, avg 16.68 ms, p99 about 16.8 ms, no drops,
  4 draw calls, about 94 MiB free user memory.
- Startup: `vglInitExtended` 3.5 s, warm first frame 4.7 s.
- Textures: PVRTC4 for large RGBA, ETC1 for RGB, RGBA fallback otherwise.
- LuaJIT: `jit=on`, 3.89x fib, 7.89x mandelbrot over the interpreter.
- Audio: 48 kHz, one blocking grain.

**Workstreams**

1. **Measurement harness**
   - Add a repeat-run script or checklist that preserves `boot.log`, `log.txt`,
     and the `perf` lines under an incrementing `runN/` directory.
   - Define pass/fail thresholds from the baselines above before tuning.
2. **Memory**
   - Characterize the `mallinfo` heap drift over a long idle run and repeated
     cold launches. Distinguish a leak from allocator retention.
   - Track `free_kib`, `heap_kib used`, and `vglMemFree` per run; investigate
     any monotonic growth.
3. **Frame pacing**
   - Run the smoke scene for 10 minutes and inspect p99, max, slow, and drop
     counters. Investigate frames above 20 ms.
   - Keep the draw-call count at 4.
4. **Startup and shader cache**
   - Guardrail only: warm first frame ≤ 5.0 s and no cache errors.
   - Verify recovery from a missing or partially written cache.
   - Bump the `shader_cache_v1` suffix if the format or build flags change.
5. **Textures**
   - Add a representative 256x256 atlas to the smoke scene or a separate
     project; compare PVRTC4 against RGBA on it.
   - Keep UI, fonts, and small/high-frequency textures uncompressed with
     path-based profiles.
   - Consider offline PVRTC generation in Bob only if runtime transcode cost or
     quality demands it.
6. **Audio**
   - Record the grain size and the resulting latency; listen for underruns over
     a long run.
   - Change the grain or buffering only with a measured latency or glitch
     improvement.
7. **Lifecycle and stability**
   - Test suspend/resume, repeated launches, VPK reinstall, and a low-memory
     launch. Confirm the scene recovers without a restart.
8. **Tooling**
   - Keep `scripts/vita/bench/` and the real-project list as regression inputs.
   - Add a scripted validate/build/bundle check for the smoke project.

**Acceptance criteria**

- 10-minute smoke run: 59.9–60.1 fps, p99 ≤ 17.0 ms, no dropped frames,
  4 draw calls.
- 10 cold launches: free user memory stays within 2 MiB of the first launch and
  the heap does not grow without bound; document the observed allocator
  behaviour.
- Warm first frame ≤ 5.0 s; cold-cache and corrupt-cache launches still recover.
- No audio underruns or glitches in 10 minutes; grain latency documented.
- Representative texture passes visual review; large atlases stay compressed and
  only UI, fonts, and small/high-frequency textures use RGBA.
- Suspend/resume and relaunch pass.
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
