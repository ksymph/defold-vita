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

- **Phase:** 3 — Tooling (code-complete / awaiting manual validation)
- **Last updated:** 2026-11-30
- **Done:** Phases 1–3 code-complete. The headless engine boots from `app0:`
  and the 2D engine reaches `first SwapBuffers` on hardware. The smoke VPK and
  the bundled VPK install and launch; the LiveArea install error and the root
  shader/resource packaging are fixed. On hardware the engine now compiles
  shaders, opens audio at 48 kHz, loads the Vita gamepad map, and runs the smoke
  script. Font glyph uploads use GL_LUMINANCE because vitaGL's GL_RED path
  dereferences a null conversion callback, and unpack alignment is left at 4
  because vitaGL rejects `GL_UNPACK_ALIGNMENT`.
- **Blockers:** Full rendering/input validation is still pending. Vita3K lacks
  `libshacccg.suprx`, so it stops at shader compilation; its audio backend also
  rejects the port. Hardware is required to validate the smoke scene.
- **Next actions (manual):**
  1. Install `vita-build-appimage/run5/vita-5-bundle.vpk` (or `vita-5-smoke.vpk`)
     on hardware and verify sprites, GUI, tilemap, particles, font, sound,
     gamepad, and touch.
  2. If it fails, collect `ux0:data/Defold/boot.log`, `log.txt`, and the
     `psp2core-*.psp2dmp` dump for the next run.
  3. Run `--validate-only` and bundling from the editor with
     `DEFOLD_VITA_ENGINE` set.
  4. Measure frame pacing, memory, and shader cache behavior; then start Phase 4.

Update this section whenever the current phase or next actions change.

## Phases

| Phase | Status | Deliverable | Acceptance |
| --- | --- | --- | --- |
| 0 — Toolchain spike | Done | VitaSDK CMake project, vitaGL triangle, VPK | Triangle VPK builds and installs; rendering blocked on `libshacccg.suprx` (see `KNOWLEDGE.md`) |
| 1 — Headless engine | Done | `armv7-vita` engine target, dlib runtime, LuaJITVita | `dmengine_headless` boots and loads a project from `app0:` (Vita3K) |
| 2 — 2D runtime | Code-complete / manual | Window/input/audio backend, `graphics_opengles` + vitaGL | 2D sample runs at target frame rate |
| 3 — Tooling | Code-complete / manual | Bob platform, Vita bundler, editor command, validator | A project produces an installable VPK from CLI/editor |
| 4 — Performance/hardening | Not started | JIT tuning, shader cache/prewarm, memory and texture tuning | Stable 60 fps, no leaks, repeatable first/subsequent runs |
| 5 — Optional stretch | Not started | Sockets/LiveUpdate, FFI, native extensions, 3D | Only after v0.1 is solid |

## Workstreams

### Build and toolchain

- [x] Add `armv7-vita` to `scripts/build.py`, `BuildUtility.py`, and `build_constants.py`.
- [x] Add `sdk_vita.cmake` and `platform_vita.cmake`.
- [x] Add Vita dispatch branches to `platform.cmake` and `sdk.cmake`.
- [x] Pin VitaSDK, vitaGL, and the required tool/package versions.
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
- [ ] Add a PVRTC/ETC1 texture profile (OS_ID_VITA is defined).
- [ ] Validate built-in 2D shaders through vitaGL's GLSL translator (blocked on `libshacccg.suprx`).
- [x] Add shader cache wiring (`vglSetShaderCachePath`); prewarm policy remains manual.

### Audio and input

- [x] Implement `device_vita.cpp` with `sceAudioOut`.
- [x] Map `SceCtrl` buttons/axes and `SceTouch` to the existing `dmPlatform` API.
- [x] Add a Vita entry to `default.gamepads`.
- [ ] Validate audio latency and gamepad/touch edge cases (manual).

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
- [x] Add `VitaCompatibility` build-time validation and a `--validate-only` check.
- [x] Document local engine artifact discovery (`--binary-output` or `DEFOLD_VITA_ENGINE`).

### Documentation and validation

- [ ] Keep this roadmap current.
- [ ] Record durable findings in `KNOWLEDGE.md`.
- [ ] Record scope/architecture changes in `DECISIONS.md`.
- [x] Validate the Phase 0 triangle VPK installs and boots in Vita3K
  (rendering blocked on `libshacccg.suprx`).
- [x] Add `scripts/vita/smoke/` and a packaging test checklist.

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
