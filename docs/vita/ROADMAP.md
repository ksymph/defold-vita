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

- **Phase:** 0 — Toolchain spike (next)
- **Last updated:** 2026-11-29
- **Blockers:** none
- **Next actions:**
  1. Pin VitaSDK and vitaGL versions; verify the local build environment.
  2. Add the `armv7-vita` CMake dispatch, SDK module, and platform module.
  3. Build a vitaGL triangle and install a VPK on hardware or Vita3K.
  4. Port the LuaJITVita patch to Defold's pinned LuaJIT revision.

Update this section whenever the current phase or next actions change.

## Phases

| Phase | Status | Deliverable | Acceptance |
| --- | --- | --- | --- |
| 0 — Toolchain spike | Next | VitaSDK CMake project, vitaGL triangle, VPK | Triangle renders at 960×544 on hardware/Vita3K |
| 1 — Headless engine | Not started | `armv7-vita` engine target, dlib runtime, LuaJITVita | `dmengine_headless` boots and loads a project from `app0:` |
| 2 — 2D runtime | Not started | Window/input/audio backend, `graphics_opengles` + vitaGL | 2D sample runs at target frame rate |
| 3 — Tooling | Not started | Bob platform, Vita bundler, editor command, validator | A project produces an installable VPK from CLI/editor |
| 4 — Performance/hardening | Not started | JIT tuning, shader cache/prewarm, memory and texture tuning | Stable 60 fps, no leaks, repeatable first/subsequent runs |
| 5 — Optional stretch | Not started | Sockets/LiveUpdate, FFI, native extensions, 3D | Only after v0.1 is solid |

## Workstreams

### Build and toolchain

- [ ] Add `armv7-vita` to `scripts/build.py`, `BuildUtility.py`, and `build_constants.py`.
- [ ] Add `sdk_vita.cmake` and `platform_vita.cmake`.
- [ ] Add Vita dispatch branches to `platform.cmake` and `sdk.cmake`.
- [ ] Verify cross-builds of LuaJIT, Box2D, mbedtls, zlib, and enabled font/audio deps.
- [ ] Add Vita output naming, stripping, and artifact installation.

### Runtime and platform

- [ ] Add `DM_PLATFORM_NAME_VITA` and the `__vita__` branch in `platform.h`.
- [ ] Implement `sys_vita.cpp` paths and filesystem glue.
- [ ] Add POSIX fallback tags and Vita thread/mutex/time/file-descriptor support.
- [ ] Stub sockets for v1 and make `dLib::FeaturesSupported` report no networking.
- [ ] Implement `platform_window_vita.cpp` and disable the auxiliary GL context.
- [ ] Add Vita logging, null crash handling, and unsupported profiler handling.

### Graphics, shaders, textures

- [ ] Add the Vita branch to the OpenGL ES headers and version detection.
- [ ] Build `graphics_opengles` for Vita without compute support.
- [ ] Add Vita to Bob's GLES shader adapter and prefer `LANGUAGE_GLES_SM100`.
- [ ] Add `OS_ID_VITA` and a PVRTC/ETC1 texture profile.
- [ ] Validate built-in 2D shaders through vitaGL's GLSL translator.
- [ ] Add shader cache/prewarm strategy.

### Audio and input

- [ ] Implement `device_vita.cpp` with `sceAudioOut`.
- [ ] Map `SceCtrl` buttons/axes and `SceTouch` to the existing `dmPlatform` API.
- [ ] Add a Vita entry to `default.gamepads`.
- [ ] Validate audio latency and gamepad/touch edge cases.

### LuaJIT

- [ ] Add `external/luajit/vita.patch` based on LuaJITVita.
- [ ] Add Vita definitions and the `-fshort-enums` host generator flag.
- [ ] Enable JIT, disable FFI/GC64, and link the VM memblock libraries.
- [ ] Run the LuaJITVita benchmark on hardware and record results in `KNOWLEDGE.md`.

### Bob, bundler, editor

- [ ] Add `Platform.Armv7Vita` and `PlatformArchitectures.Vita`.
- [ ] Add the Vita shader adapter and texture-profile matching.
- [ ] Implement `VitaBundler` and VPK packaging.
- [ ] Add the editor bundle command and bundle settings.
- [ ] Add `VitaCompatibility` build-time validation and a `--validate-only` check.
- [ ] Document local engine artifact discovery.

### Documentation and validation

- [ ] Keep this roadmap current.
- [ ] Record durable findings in `KNOWLEDGE.md`.
- [ ] Record scope/architecture changes in `DECISIONS.md`.
- [ ] Maintain a small on-device smoke project and test checklist.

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
