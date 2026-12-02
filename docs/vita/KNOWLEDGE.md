# Vita knowledge base

Durable technical notes for the Vita fork. Keep this factual and compact. Put
investigations in `SCRATCH.md`; put decisions in `DECISIONS.md`.

## Target facts

| Item | Value |
| --- | --- |
| CPU | 4× ARM Cortex-A9, ARMv7-A, NEON/VFP; ~333/444 MHz; typically 3 cores for apps |
| GPU | PowerVR SGX543MP4+; OpenGL ES 2.0-class; no compute, Vulkan, Metal, or DX |
| RAM | 512 MB main + 128 MB VRAM; user app gets 256 MB by default |
| User RAM limit | `ATTRIBUTE2=12` in `param.sfo` raises the budget to ~365 MiB |
| VRAM | ~112 MiB usable CDRAM; the rest is system-reserved |
| Display | 960×544, landscape |
| Input | Buttons, dual analog sticks, front touch, rear touch, gyro/accelerometer |
| Audio | Stereo output via `sceAudioOut` |
| Toolchain | VitaSDK (community), `arm-vita-eabi-gcc`, CMake |
| Output | ELF → `.velf` → `eboot.bin` → `.vpk` |
| Distribution | Homebrew on hacked consoles; no PSN/store path |

Useful SDK calls: `sceDisplay`, `sceCtrl`, `sceTouch`, `sceMotion`, `sceAudioOut`,
`sceIo`, `sceKernel`, `sceNet`/`sceNetCtl`, `scePower`, `sceAppMgr`.

## Fork architecture

The target is a normal public platform, not the private-vendor console path.

```text
Defold 2D runtime
  → dmPlatform Vita window/input backend
  → graphics_opengles
  → vitaGL
  → sceGxm
```

Key locations:

| Concern | Location |
| --- | --- |
| CMake dispatch | `scripts/cmake/platform.cmake`, `scripts/cmake/sdk.cmake` |
| Vita platform/SDK modules | `scripts/cmake/platform_vita.cmake`, `scripts/cmake/sdk_vita.cmake` |
| Window/input | `engine/platform/src/platform_window_vita.cpp` |
| Paths/filesystem | `engine/dlib/src/dlib/sys_vita.cpp` |
| Sockets (stub in v1) | `engine/dlib/src/dlib/socket_vita.cpp` |
| Audio | `engine/sound/src/devices/device_vita.cpp` |
| GL compatibility | `engine/graphics/src/opengl/graphics_opengl_defines.h`, `graphics_opengl.cpp` |
| LuaJIT | `external/luajit/` and `external/luajit/vita.patch` |
| Bob platform | `com.dynamo.cr/com.dynamo.cr.bob/src/com/dynamo/bob/Platform.java` |
| Vita bundler | `com.dynamo.cr/.../bundle/VitaBundler.java` |
| Feature validation | `com.dynamo.cr/.../vita/VitaCompatibility.java` |
| Editor bundle command | `editor/resources/bundle.editor_script` |
| App manifest platform | `editor/src/clj/editor/app_manifest.clj` |

Keep shared-code edits to narrow platform guards. Prefer setting
`DEFOLD_PLATFORM_*` variables in `platform_vita.cmake` over adding branches to many
modules.

## Build and toolchain

### Pinned toolchain (Phase 0)

| Component | Pin |
| --- | --- |
| VitaSDK channel | `2026.08` (`vitasdk-core-2026.08.1-1`, built 2026-08-25) |
| Compiler | `arm-vita-eabi-gcc` 15.2.0 |
| vitaGL | `vita/vitaGL 0.0.0.r1539.gee07531-1` (commit `ee07531`) |
| Support packages | `vitaShaRK 1.7`, `SceShaccCgExt 1.0.1-2`, `libmathneon r11`, `zlib 1.4`, `libzip 1.12.1` |
| CMake | 4.x (validated with 4.5.1) |
| Host configure tools | Ninja, JDK 25, protoc, Python 3 |

Install into a prefix outside the repository, then verify the tools:

```sh
VITASDK_CHANNEL=2026.08 bash bootstrap-vitasdk.sh --install-dir "$HOME/vitasdk"
export VITASDK="$HOME/vitasdk"
export PATH="$VITASDK/bin:$PATH"
yes | vdpm install vita/vitaGL vita/zlib vita/libzip
```

`vdpm` prompts even in scripts; pipe `yes` or call its pacman entry point with
`--noconfirm`. The vitaGL package does not declare zlib/libzip, although its
immediate-mode sample links them.

Required tools, all present in the pinned channel:
`arm-vita-eabi-gcc`, `arm-vita-eabi-g++`, `vita-elf-create`, `vita-make-fself`,
`vita-mksfoex`, `vita-pack-vpk`.

### Host environment (system-level AppImage)

- Use the system CMake (4.x), Ninja, Python 3, GNU patch/ar/ld.
- 64-bit host builds use LLVM clang with the system headers; no custom glibc
  sysroot is needed.
- The LuaJIT 32-bit VM generator still uses the i686 musl toolchain through
  `qemu-i386`; set `DEFOLD_LUAJIT_HOST_RUNNER` for that path.
- Keep `VITASDK` on the pinned `$HOME/vitasdk` (2026.08). The system
  `/usr/local/vitasdk` is an older 2026-05 SDK; do not mix the two.
- `JAVA_HOME` must point to a full JDK (`javac`, `jar`), not a JRE-only install.

### CMake dispatch

- `TARGET_PLATFORM=armv7-vita`; `TARGET_PLATFORM_OS=vita`.
- `sdk.cmake` / `platform.cmake` dispatch to `sdk_vita.cmake` and
  `platform_vita.cmake` as a public platform, not via
  `DEFOLD_IS_PRIVATE_VENDOR`.
- `sdk_vita.cmake` resolves `VITASDK` (CMake variable, then environment, then
  `$HOME/vitasdk` and `/usr/local/vitasdk`), sets VitaSDK's
  `share/vita.toolchain.cmake`, and verifies the compiler/packaging tools.
- `platform_vita.cmake` sets:
  - `DM_PLATFORM_VITA` and `DM_HOSTFS=""`
  - `DEFOLD_PLATFORM_GRAPHICS_LIBS=graphics_opengles`
  - `DEFOLD_PLATFORM_GRAPHICS_SYMBOLS=GraphicsAdapterOpenGLES`
  - `DEFOLD_PLATFORM_SUPPORTS_COMPUTE=OFF`
  - `DEFOLD_PLATFORM_SUPPORTS_FPIC=OFF`
  - ARMv7-A/NEON/Cortex-A9 flags, `-Wl,-q`, and the initial system stub list
- Add `-Wl,-q` so `vita-elf-create` can read relocations.
- The standard `main.cpp` path should work; add a Vita-specific entry only if the
  toolchain or startup sequence requires it.
- Build one generic Vita engine for v1. Do not build per-project engines or a
  separate 2D-only engine until the validator and packaging are stable.

Phase 0 configures the dispatch with a reduced target set, because the full
engine still needs external packages built for `armv7-vita`:

```sh
cmake -S . -B /tmp/vita-build/defold-sdk-only -G Ninja \
  -DTARGET_PLATFORM=armv7-vita \
  -DVITASDK="$HOME/vitasdk" \
  -DDEFOLD_SDK_ROOT=/tmp/vita-build/sdk \
  -DDEFOLD_SKIP_BOB_LIGHT=ON \
  -DDEFOLD_ENGINE_LIB_SET=target \
  -DDEFOLD_SELECTED_ENGINE_LIBS=sdk \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo
```

This passes and selects `arm-vita-eabi-gcc/g++` 15.2.0. The default
`DEFOLD_ENGINE_LIB_SET=all` stops at `defold_import_external` for
`ext/lib/armv7-vita/liblz4.a`; building the external set for Vita is Phase 1
work.

### Phase 0 triangle spike

Source and packaging rules live in `scripts/vita/spike/`. Build out of tree:

```sh
cmake -S scripts/vita/spike -B /tmp/vita-spike-build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/vita-spike-build
```

The build runs this chain and writes `vita_triangle.vpk`:

```sh
vita-elf-create vita_triangle vita_triangle.velf
vita-make-fself -s vita_triangle.velf eboot.bin
vita-mksfoex -s TITLE_ID=DEFOLDSPK "Defold Vita Triangle Spike" param.sfo
vita-pack-vpk -s param.sfo -b eboot.bin vita_triangle.vpk
```

It links `vitaGL`, `stdc++`, `vitashark`, `SceShaccCgExt`, `SceShaccCg_stub`,
the Sce stub libraries, and `zip`/`z`/`m`. The VPK is minimal: it contains
`sce_sys/param.sfo` and `eboot.bin`, with no LiveArea/icon assets.

Validation status (2026-11-30): the VPK installs and boots in the Vita3K
continuous build (`--frontend sdl --backend-renderer OpenGL`), but
`vglInitExtended` fails because `ur0:/data/libshacccg.suprx` is absent. No PUP or
firmware was available, so this was **emulator install/boot validation only**,
not rendering validation. Copying a console-dumped `libshacccg.suprx` into
`ur0:data` is not enough: Vita3K reports `Invalid SELF ... still encrypted`
without a firmware install to decrypt system modules. Rendering needs real
hardware or Vita3K with an installed firmware (which provides a usable
`libshacccg.suprx`).

### Phase 1 headless build and boot

`build.py` can now build the Vita external set:

```sh
./scripts/build.py --platform=armv7-vita --skip-tests build_ext
```

For the headless engine, configure with `DEFOLD_VITA_HEADLESS=ON` and
`DEFOLD_ENGINE_LIB_SET=target` (see `platform_vita.cmake`). The build produces
`dmengine_headless`; `vita-elf-create`/`vita-make-fself` convert it to
`eboot.bin`. A minimal project built with Bob (game.projectc + compiled
resources under `app0:`) boots in Vita3K with:

```sh
Vita3K --console --backend-renderer OpenGL --log-level 1 <app>.vpk
```

The emulator run loads `game.projectc`, resources, input bindings, and the main
collection from `app0:`. This is emulator validation only; it does not exercise
`vitaGL` or audio output.

## Runtime services

### Paths and files

- `app0:/` is the read-only VPK mount: game data, `game.projectc`, `game.arc*`.
- `ux0:data/<titleid>/` is writable: saves, logs, shader cache, crash data.
- Override `dmSys::GetResourcesPath` and `GetApplicationPath` to return `app0:/`;
  do not rely on `argv[0]`.
- `GetApplicationSupportPath`/`GetSavePath` return `ux0:data/<titleid>`.
- `GetLogPath` returns `ux0:data/<titleid>/logs`.
- Use `dmSys::ResourceExists`/`LoadResource` rather than assuming POSIX `fopen`
  semantics on `app0:`.

### Threads and sockets

- Reuse the POSIX thread, mutex, condition-variable, time, and file-descriptor
  implementations; patch Vita-specific gaps such as `pthread_setname_np`.
- v1 has no networking. Provide a `socket_vita.cpp` with a stub `GetIfAddresses`
  and make `dLib::FeaturesSupported` report no socket features.
- Disabling sockets cleanly disables the TCP log server, editor service, HTTP,
  LiveUpdate, and mDNS. This is intentional for v1.
- If networking is added later, initialize `sceNet`/`sceNetCtl` and use SceNet.

### Audio

- `sceAudioOut` provides stereo output; feed it from Defold's mixer.
- The `MAIN` output port only accepts 48000 Hz. Open it at 48 kHz and let the
  mixer resample; 44.1 kHz returns `SCE_AUDIO_OUT_ERROR_INVALID_SAMPLE_FREQ`.
- The device logs `Vita audio: 48000 Hz, grain N frames (M ms), stereo` at open,
  a `queued/padded/starvations/errors` summary about once a minute, and a final
  summary at close. A starvation is a gap over 1.5x the grain duration between
  queue calls, which means the mixer missed its deadline. `padded` counts short
  frames that were zero-filled to the grain size. The first 50 grains are
  ignored while the mixer and audio port settle, so startup does not count as an
  underrun.
- Keep WAV and OGG decoders; Opus is optional.
- Upstream builds OGG support from libnogg (`external/libnogg/decoder.cmake`).
  Vita keeps `decoder_stb_vorbis.cpp` and exports `AudioDecoderStbVorbis`
  instead. On Vita, `SOUND_INSTALL_TARGETS` omits `decoder_ogg_nosimd` and
  `ENGINE_VORBIS_LIB` is forced to `decoder_ogg`; upstream's SIMD feature is
  disabled, which would otherwise select the non-SIMD target.
- When merging upstream, `StbVorbisGetInfo` must match the decoder interface,
  which returns `Result` (keep both the libnogg `decoder_vorbis.cpp` and the
  Vita `decoder_stb_vorbis.cpp`).
- Avoid OpenAL in v1; it adds a dependency without a clear Vita benefit.

### Input

- Map `SceCtrl` buttons and analog axes to Defold's joystick API.
- Map front touch to Defold touch. Rear touch is exposed separately through
  `vita.get_touch("rear")`; it is deliberately not merged into the standard
  touch stream.
- Add a `platform: vita` mapping to `default.gamepads`. Cross/Circle/Square/
  Triangle map to `GAMEPAD_RPAD_DOWN/RIGHT/LEFT/UP`; Defold calls the face-button
  cluster the "right pad". Earlier runs did not exercise these because the Vita
  map only covered shoulders, D-pad, and stick clicks.
- Set `input.use_accelerometer = 1` to enable `sceMotionStartSampling`. Samples
  arrive in `on_input` as `action_id == nil` with
  `action.source == hash("accelerometer")` and `acc_x`/`acc_y`/`acc_z`; the
  smoke script prints them about once every 30 input frames. Run 20 produced
  changing values while tilting the console, so motion is wired correctly.
  Values are in m/s² (`acceleration * 9.80665`).
- Keyboard/mouse APIs can return zero/false.
- Safe area is the full 960×544 screen.
- Run 24 validated the hardware demo: custom LiveArea icon/background/start
  image, title and version, all ten buttons, both sticks, the D-pad, front and
  rear touch separately and together, and accelerometer/gyro. It also validated
  the Star Catcher game using stick/D-pad, front touch, rear touch, and tilt.

### Vita Lua module

`engine/engine/src/script/script_vita.cpp` registers a Vita-only `vita` module
in the shared Lua state:

- `vita.get_touch("front"|"rear")` returns an array of touches with `id`, `x`,
  `y`, `u`, `v`, and `force`. `x`/`y` use the 960×544 bottom-left screen space;
  `u`/`v` are normalized 0..1 with the same origin. The module starts sampling
  for a panel on first use, so rear touch does not require a project setting.
- `vita.get_motion()` returns `acceleration` (m/s²), `angular_velocity` (rad/s),
  `orientation` (quaternion), and `timestamp`, or `nil` if sampling fails. It
  starts motion sampling on first use, independently of `input.use_accelerometer`.
- `vita.get_info()` returns `device` (`vita` or `vita_tv`), `model`, and
  `firmware`. Firmware strings can be spoofed.
- The module is registered only for `armv7-vita`; other platforms should guard
  calls with `if vita and vita.get_motion then`.
- Keep touch and motion reads on the main thread. `sceTouchPeek` and
  `sceMotionGetState` are cheap and non-destructive, so polling every frame is
  fine.

### Lifecycle

- The Vita reports only the resume half of a suspend/resume cycle through
  `sceAppMgrReceiveSystemEvent`. The window backend polls it once per frame and,
  on `SCE_APPMGR_SYSTEMEVENT_ON_RESUME`, logs `resume event`, drops the partial
  perf window, and calls the engine's iconify-restored and focus-gained
  callbacks. The iconify callback resets `m_PreviousFrameTime`, so the first
  post-resume frame does not carry the whole suspension as its delta.
- Only handle the event when the frame loop has actually stalled for more than
  500 ms. Vita3K's stub leaves the event pending and returns it every call; a
  `while` drain loop hangs, and handling every return resets the clock every
  second. The gap check makes the emulator ignore the repeated event while a
  real suspend/resume still fires once.
- `boot.log` also records `resume event`, so a hardware run can confirm the path
  fired.

### Crash, profiler, debugger

- Use null backtrace/file handling, like the console targets.
- Use `profiler_unsupported.cpp`; exclude Remotery.
- `engine_service_null` is acceptable for v1. Editor hot reload and DAP debugging
  require working sockets and are out of scope.
- For crashes, collect `.psp2dmp` and resolve with `vita-parse-core` and the
  unstripped ELF.

## Graphics

### Backend

Use `graphics_opengles`; do not write a new `dmGraphics` backend in v1.

- Add a `__vita__` branch to `graphics_opengl_defines.h` including `<vitaGL.h>`.
- Ensure `GL_ES_VERSION_2_0` is defined for Vita.
- Ensure `m_IsGles3Version` is 0; vitaGL is GLES2-class.
- The window backend owns `vglInit*`; the graphics backend does not create EGL.
- `OpenGLGetDefaultFramebufferId` returns 0.
- Build `graphics_opengles` without `DM_HAVE_OPENGL_COMPUTE_SUPPORT`.
- Report no auxiliary GL context. vitaGL expects all GL calls on the thread that
  initialized it.

### vitaGL behavior

- Pin a known-good vitaGL commit. Do not track master.
- The VitaSDK `vdpm` package is built with `NO_DEBUG=1` and without
  `HAVE_SHADER_CACHE`, so `vglSetShaderCachePath` only logs a warning and every
  launch recompiles all shaders. Run `scripts/vita/build_vitagl.sh` to install a
  pinned build with `NO_DEBUG=1`, `HAVE_SHADER_CACHE=1`, and
  `NO_SPLASHSCREEN=1`; `sdk_vita.cmake` warns when the installed archive lacks
  the cache symbol.
- Do not enable `HAVE_VERTEX_LAYOUT_CACHE=1` with Defold yet: a build that added
  it and omitted `NO_DEBUG=1` produced a black screen with only the GUI text
  visible (run 8). Keep the package's `NO_DEBUG=1` setting and change one flag
  at a time.
- Useful build options: `HAVE_SHADER_CACHE=1`; consider `NO_DEBUG=1` and avoid
  aggressive speedhacks until the 2D path is stable.
- Initialize with `vglInitExtended` or `vglInitWithCustomThreshold`; set a RAM
  threshold that leaves room for Defold and game data.
- Call `vglSetSemanticBindingMode(VGL_MODE_POSTPONED)`.
- Set `vglSetShaderCachePath("ux0:data/Defold/<TITLE_ID>/shader_cache_v1")` before
  init. The title id comes from `sceAppMgrAppParamGetString(0, 12, ...)`, so two
  games cannot reuse each other's cache after a title switch.
- Vsync: use `vglWaitVblankStart(GL_TRUE)`. Swap with
  `vglSwapBuffers(GL_FALSE)`; the boolean is common-dialog state, not vsync.
- Runtime shader compilation uses Sony's `libshacccg.suprx`. It must exist on the
  console; do not bundle it. Document it as a user prerequisite.
- Shader compilation can be slow and sensitive to heap pressure. The window
  backend sets the per-title cache path before `vglInitExtended` and logs the
  number of cache files before and after init. Prewarm policy is still a Phase 4
  task.
- Diagnostic project settings: `vita.shader_cache = 0` disables the cache,
  `vita.shader_cache_clear = 1` deletes it before init on every launch, and
  `vita.shader_cache_corrupt = 1` truncates existing cache files to an invalid
  payload. The last two exist to test cold and corrupt-cache recovery; leave them
  at `0` normally.
- The pinned vitaGL carries
  `scripts/vita/patches/vitagl-shader-cache-validation.patch`. Run 25's second
  cache-test launch truncated the cache files to eight bytes; the unpatched
  `unserialize_shader` trusted the matrix-uniform count, underflowed the program
  size, and data-aborted in the next texture upload. The patch validates the
  header, matrix offsets, sampler table, and program size, falls back to
  compilation on a bad file, and rewrites it. `scripts/vita/build_vitagl.sh`
  applies the patch after checking out the pinned commit. The build uses
  `NO_DEBUG=1`, so vitaGL's own rejection log is compiled out; confirm recovery
  by the launch reaching the scene and the cache being rewritten.

### Frame stats

Set `vita.frame_stats = 1` (default `0`) and optionally
`vita.frame_stats_interval` (seconds, default `5`) in `game.project`. The engine
then logs `perf` lines with frame time avg/p99/max, fps, slow (>1.5x target) and
dropped (>2x target) frame counts, draw calls, free memory, and heap use. Intended
for hardware measurement; it is off by default. Start it after the log file is
open; reporting begins after the first presented frame.

The same lines are appended to `ux0:data/Defold/perf.log`, which survives
`log.txt` being overwritten on each launch. It also records `=== launch` markers,
`First presented frame`, `perf start` (first-frame memory), `perf mem` (with
`vglMemFree` and allocator free blocks), and `perf resume`. The file is capped at
512 KiB and restarted on the next launch after that. Use
`scripts/vita/perf/analyze.py` to turn the file into a pass/fail report; see
`scripts/vita/perf/README.md`.

The first 60 frames after startup or resume are excluded from the pacing
samples so resource loading does not dominate the first report. Periodic
reports are written to `perf.log` only; `log.txt` keeps the startup marker,
`First presented frame`, and first-frame memory. A writer thread owns
`perf.log`: the main thread queues lines under a mutex, and the thread does the
`fputs`/`fflush` work. `report_ms` in the perf line measures the report body
(qsort and memory queries), and `mem_ms` isolates the memory query; neither
includes the file write. On run 25 the double `log.txt` and `perf.log` flush
caused about one dropped frame per five-second report; run 26 still had one drop
in about 50 seconds with one flush per report, so the writer thread moves the
remaining filesystem latency off the frame thread.

### Emulator checks

Vita3K is useful for validating wiring, not performance. The Phase 4 smoke,
texture, and low-memory VPKs reach the first swap there, write `perf.log` and
`boot.log` with the correct title id, report PVRTC4/ETC1, exercise the low-memory
reserve, and run the texture-test script. `vglMemFree` returns a bogus ~2 GB and
frame timing is emulator-only, so use hardware for every baseline.

Vita3K also leaves `sceAppMgrReceiveSystemEvent` pending and returns the same
`ON_RESUME` every call. That is why the window backend requires a >500 ms frame
loop stall before handling the event; do not replace it with a `while` drain.

Vita3K does not write shader cache files, so cold/warm/corrupt cache recovery
must be checked on hardware. Use `run26` or a later run for that path.

### Performance baseline

- Debug smoke scene, 960x544: 59.9-60.1 fps, avg 16.68 ms, p99 16.84 ms, no
  dropped frames. Run 13 draws the sprite, tilemap, particles, and GUI text in
  4 draw calls.
- Cold shader compilation dominated the early builds: 5.9 s to the first frame
  plus a 12.3 s scene-load stall, identical on cold and warm launches because
  the packaged vitaGL lacked `HAVE_SHADER_CACHE`. With the pinned cache-enabled
  build, `shader_cache_v1` holds 12 files, the warm first frame is 4.7 s, and
  the stall is gone. The remaining startup cost is resource loading.
- The original smoke scene was invisible by construction: black clear color, a
  black sprite atlas, and tilemap tile index 0. Runs 10-13 use a bright
  checkerboard atlas, tile 1 in a 2x2 block, a dark blue clear color, and a
  one-second tone.
- Run 17 selects hardware PVRTC4 for the square atlases (the `Transcoding:`
  log reports format 11). The 64x64 checkerboard shows slight blur but no block
  artifacts; that is accepted. It is a worst-case quality test, so do not tune
  formats against it alone.
- Free user memory is about 94 MiB. `mallinfo` heap use drifts upward while free
  system memory stays flat; the 1 s report interval did not change the rate.
  Track a longer idle run before calling it a leak.
- `boot.log` prefixes each stage with milliseconds since the first boot entry;
  use it together with `First presented frame` to separate graphics init from
  resource/texture loading. Release run 18 measured
  `[40 ms] calling vglInitExtended`, `[3564 ms] returned`, `[3624 ms]
  OpenWindow done`, `[5660 ms] first SwapBuffers`. Run 19 with
  `NO_SPLASHSCREEN=1` still spends 3.58 s in `vglInitExtended` but reaches the
  first swap at 4.69 s (`First presented frame after 4704 ms`), so the
  splashscreen cost about 1 s after init, not inside it. The 3.5 s is
  GXM/shader-patcher initialization and is accepted; do not chase it further.
  Warm release pacing is unchanged at 59.9 fps (avg 16.68 ms, 4 draws).
- Run 25 (hardware, 2026-12-01): the smoke scene held 59.9 fps, p99 16.8 ms,
  and 4 draws. Free user memory was 96,256 KiB at the end of every launch and
  the heap settled around 12.3 MiB, with 0 KiB drift across nine launches. The
  cold first swap was 5.0 s, warm 4.68-4.73 s, and the cache held 8 files. The
  texture test logged PVRTC4 (11) and ETC1 (12), with no transcode line for the
  UI atlas; smooth gradients, the alpha ramp, and crisp UI text passed visual
  review, while the 8px ETC1 checkerboard blurred as expected. The 64 MiB
  low-memory launch still reached the scene.
- The run 25 soak showed about one dropped frame per five-second report once
  `perf.log` grew. The logger was flushing both `log.txt` and `perf.log` for the
  pacing and memory lines. It now excludes the first 60 frames, writes periodic
  reports only to `perf.log`, and flushes once per report.
- Run 26 (hardware, 2026-12-02): corrupt-cache recovery passed. Both
  `DEFOLDCCH` launches had 8 cache files before init, logged
  `shader cache corrupted for test`, and reached first swap at about 4.8 s; the
  second launch no longer crashed. Pacing improved to one 56 ms frame in about
  50 seconds, so the periodic flush was still occasionally visible. The smoke
  launch had no `resume event` after the requested PS press.
- Run 27 (hardware, 2026-12-02): suspend/resume works. `boot.log` recorded one
  `resume event` at 226.7 s and `perf.log` one `perf resume`; the reports
  before and after are clean. The ten-minute smoke run held 59.9 fps, p99
  16.8 ms, and 4 draws over 117 reports, with 33 dropped frames (about 0.09%).
  Most were single 33-58 ms frames; a 2 s cluster around report 90 reached
  388-770 ms. `report_ms` was about 0.8 ms and `mem_ms` about 0.5 ms, so the
  logger body is not the cause and moving file writes to a writer thread did not
  remove the single drops. The cluster timing suggests a system overlay, screen
  dim, or memory-card stall rather than a renderer regression. Run 27 is the
  current hardware baseline; the 2 s cluster is the one remaining item to
  explain.

### Shaders

- Defold's SM100 path emits GLSL ES 1.00, which vitaGL translates to Cg.
- Bob maps Vita to the GLES adapter and emits only `LANGUAGE_GLES_SM100`;
  SM300 is not usable.
- `shader.exclude_gles_sm100` defaults to 1 for new projects. Bob must ignore it
  for Vita, otherwise the shader desc is empty and every material fails to load.
- `graphics_opengles` is built without `DM_HAVE_OPENGL_COMPUTE_SUPPORT`.
  `graphics_opengl_defines.h` supplies the GLES3 constants/entry points that the
  backend references but does not use on the 2D path.
- Keep generated shader variants small and avoid dead helper functions with unused
  sampler parameters; they can trigger translator/compiler failures.
- Watch for vitaGL translator differences such as `mod()` semantics. Patch
  vitaGL only if a built-in shader actually hits the issue.

### Textures

- Vita supports PVRTC and ETC1; vitaGL also exposes PVRTC v2.
- Defold's Basis transcoder can output PVRTC1 4bpp and ETC1.
- Add `OS_ID_VITA` and a Vita texture profile: PVRTC4 for square RGBA, ETC1 for
  RGB, RGBA fallback for non-square alpha textures.
- `OS_ID_GENERIC` matches every target, so the profile builder treats it as a
  fallback and drops it when the profile has an entry for the target OS. Without
  that, the generic uncompressed RGBA alternative is kept ahead of the Vita
  entry and the loader picks it, so `--tc` has no runtime effect.
- With the Vita entry selected, Bob emits UASTC RGBA/RGB alternatives and the
  runtime transcodes them to PVRTC4/ETC1. The existing `Transcoding:` log line
  prints the chosen graphics format. `basis_transcoder` must be built with
  `BASISD_SUPPORT_PVRTC1=1`; the previous build disabled it.
- Do not advertise `TEXTURE_FORMAT_RGBA_ETC2` on Vita even though vitaGL lists
  `GL_COMPRESSED_RGBA8_ETC2_EAC`. vitaGL decodes ETC2 to uncompressed RGBA in
  software, which wastes memory and produces artifacts (run 15). ETC2 support is
  set from both the `GL_ARB_ES3_compatibility` check and the
  `GL_COMPRESSED_TEXTURE_FORMATS` enumeration, and `m_RGB8ETC2Support` also
  makes ETC1 payloads use ETC2 internal formats. Disable all three on Vita so
  the loader keeps hardware PVRTC4 for square RGBA and ETC1 for RGB.
- Clear BC1/BC3/BC4/BC5/BC7 and ASTC from `m_TextureFormatSupport` on Vita after
  the extension scan. vitaGL can inherit desktop format advertisement, and
  `GetSupportedCompressionFormatForType` checks BC1 before ETC1. The texture
  test reported BC1 (17) in Vita3K before this guard and ETC1 (12) after it.
- Typical Vita usage: PVRTC 4bpp for RGBA (the PowerVR-native format), ETC1 for
  opaque RGB, and uncompressed RGBA for UI, fonts, and small or high-frequency
  textures. PVRTC is lossy and bleeds high-contrast edges; a magnified 64x64
  checkerboard is a worst-case test, not representative art. Use larger,
  smoother atlases and keep text/UI uncompressed. Tools such as PVRTexTool also
  do colour bleeding/padding before PVRTC encoding, which the runtime UASTC
  transcode does not.
- Initialize the BasisU tables eagerly from `OpenGLInitialize` on the main
  thread (`dmGraphics::TranscoderInitialize`). Texture transcoding also runs on
  resource job threads; a function-local static guard makes the Vita C++ runtime
  throw `__gnu_cxx::__recursive_init_error` when two threads reach it at once
  (run 14). Avoid function-local statics on worker-thread paths.
- Prefer square power-of-two atlases. PVRTC1 is not suitable for every non-square
  texture; uncompressed RGBA costs VRAM.
- Keep textures ≤2048 where possible; the GPU can do larger, but memory and
  cache behavior are worse.
- The default profile lists PVRTC4 before ETC1, so square RGB and RGBA atlases
  both choose PVRTC4 (`RGB_PVRTC_4BPPV1`/`RGBA_PVRTC_4BPPV1`). ETC1 is used when
  a profile puts `TEXTURE_FORMAT_RGB_ETC1` first, as the texture test's
  `opaque/` profile does. Do not put ETC1 first in a profile that also receives
  RGBA art: `pickOptimalFormat` does not drop alpha for ETC1.
- The built-in profile has an `Uncompressed` profile and path rules for `**/ui/**`
  and `**/gui/**`. Use those directories (or add your own path rules) for UI
  atlases that must stay crisp. Fonts are generated as uncompressed textures and
  do not use the texture profile.
- Vita builds log `Vita texture: <path> format=<n>` for every transcoded texture.
  Format 11 is RGBA PVRTC4, 12 is RGB ETC1, and uncompressed textures do not emit
  the line. `scripts/vita/textures/` is the reference project. Vita3K may report
  BC1 (17) for the ETC1 atlas because its GL context advertises desktop formats;
  use hardware logs for the acceptance check.

### What v1 avoids

Blocking 3D resources avoids the hard parts of Defold's modern renderer:

- GPU uniform buffers (`LightBuffer`, PBR) are unavailable on GLES2.
- Skinned models require `RGBA32F` bind-pose textures.
- Vector fonts require `RGBA16F` and `R32UI`.
- Instancing, MRT, 3D/array textures, MSAA resolve, and compute are unavailable or
  unreliable.
- PBR materials and 3D lighting assume features that are not practical here.

Do not implement emulation for these in v1. Reject the resources at build time.

## LuaJIT

Use the LuaJITVita port rather than disabling JIT.

- The patch adds `LUAJIT_OS_PSP2`, VM memblock allocation, mcode freeing, VM domain
  handling, short-enum host fixes, and optional FFI callback fixes.
- `external/luajit/vita.patch` is ported from `DrakonPL/LuaJITVita` branch
  `ljv/v2.1` (upstream base `63c8f1a9`) onto Defold's pinned revision
  `3e223cb8a41cff3b92931acb846af7b67a5d2537`. It touches 12 source files and
  applies cleanly to the pristine archive.
- `external/luajit/CMakeLists.txt` applies `vita.patch` **before** `defold.patch`
  for `armv7-vita`; `git apply` is strict about the post-defold context.
- Targets use `LUAJIT_OS=LUAJIT_OS_PSP2`, `LUAJIT_DISABLE_GC64`,
  `LUAJIT_USE_SYSMALLOC`, and `LUAJIT_DISABLE_FFI`. Do **not** set
  `LUAJIT_DISABLE_JIT`.
- The host VM generator must use the same enum layout as the target. Vita forces
  `-fno-short-enums` (see ADR-0011); `LUAJIT_HOST_EXTRA_CFLAGS` carries the same
  flag to `buildvm`.
- `DEFOLD_LUAJIT_HOST_RUNNER` can prefix the host generator with an emulator when
  the build host cannot execute 32-bit binaries. It is optional and empty on
  normal hosts.
- `scripts/vita/bench/` builds a small project that runs the LuaJIT test-suite
  workloads (`fib`, `mandelbrot`, `nbody`, `spectral_norm`, `binary_trees`,
  `fannkuch`) and prints `VITA-BENCH` lines to `log.txt`. `fib` and
  `mandelbrot` also run with `jit.off()` at the same size, so the log reports an
  interpreter-to-JIT ratio. Build it with `scripts/vita/bench/build.sh
  --engine <dmengine_release>`; the screen stays dark and results are only in
  the log.
- Run 21 on hardware reports `lua=Lua 5.1 jit=on` and these timings (milliseconds,
  `os.clock`): `fib(28)=119.0`, `mandelbrot(128)=54.6`, `nbody(8000)=76.1`,
  `spectral_norm(96)=69.1`, `binary_trees(8)=173.5`, `fannkuch(7)=7.5`. At equal
  size the JIT is 3.89x the interpreter for `fib(24)` and 7.89x for
  `mandelbrot(80)`, so JIT is active and worth keeping.
- Link the kernel/module libraries needed for VM memblocks, plus `pthread` and `m`.
- Limits: ~16 MB VM space total, up to 8 MB mcode, one thread running JIT code.
- Bundle `jit/*.lua` only if using `jit.util`/`jit.p`.
- Keep an interpreter fallback (`jit.off()` or a build flag) for isolating crashes.

## Bob, bundler, editor

- Add `Platform.Armv7Vita` and `PlatformArchitectures.Vita`.
- Add `OS_ID_VITA` to `graphics_ddf.proto`.
- Add Vita to the GLES shader adapter mapping.
- `VitaBundler` converts the engine ELF to `.velf`/`eboot.bin`, creates `param.sfo`,
  writes LiveArea assets, and packs the VPK. It requires the `VITASDK` tools on
  `PATH`/in `VITASDK`.
- LiveArea project settings live in `[vita]`: `icon`,
  `livearea_background`, `livearea_startup`, and `livearea_template`. Missing
  images/templates fall back to generated placeholders. Custom images must match
  128×128, 840×500, and 280×158; the bundler fails with a clear error otherwise.
- LiveArea PNGs must be 8-bit indexed and non-interlaced. The bundler copies
  already-indexed PNGs unchanged and converts ordinary PNGs to a 3-3-2 indexed
  palette. Prefer supplying indexed art to avoid quantisation.
- `vita.app_version` defaults to `project.version`, is normalized to `MM.mm`,
  and is written as both `APP_VER` and `VERSION`. `vita.parental_level` is
  written as `PARENTAL_LEVEL`; `ATTRIBUTE2=12` stays fixed.
- `project.developer` and `project.publisher` are Defold metadata, not
  `param.sfo` fields. Put them in LiveArea art or a custom template if they need
  to be visible on the console.
- The VPK contains `eboot.bin`, `param.sfo`, LiveArea assets, `game.projectc`,
  `game.arci`, `game.arcd`, and `game.dmanifest`.
- Engine discovery: `<binary-output>/armv7-vita/dmengine`, `DEFOLD_VITA_ENGINE`,
  then Bob's local cache. There are no Defold-hosted Vita artifacts.
- `--validate-only [--allow-unsupported]` runs `VitaCompatibility` without a
  build. Bundle-time validation is the same gate.
- The editor has a Vita bundle command; set `DEFOLD_VITA_ENGINE` in the editor
  process for v1 because there is no editor-side engine download path.
- The editor invokes `resolve build bundle` with
  `--platform armv7-vita --architectures armv7-vita --variant release
  --output build/default_bundle/ --bundle-output <dir> --texture-compression
  --strip-executable --with-symbols`. Running that exact option set from the
  CLI with `DEFOLD_VITA_ENGINE` produces a VPK whose `eboot.bin` is byte
  identical to the normal release bundle. Vita ignores `--strip-executable`
  and `--with-symbols`; `VitaBundler` does its own ELF conversion.
- Add a `vita` context to `template.appmanifest` and Vita entries to
  `app_manifest.clj` when editor support is added.
- `scripts/vita/check.sh` runs the CLI validate/build/bundle path and inspects
  the VPK for `eboot.bin`, `param.sfo`, `game.projectc`, `game.arci`,
  `game.arcd`, and `game.dmanifest`. Run it after Bob or bundler changes.
- `scripts/vita/perf/build.sh` builds `runN/` packages; `analyze.py` reads
  `perf.log`, `boot.log`, and the saved `log.txt` files. Keep `scripts/vita/bench/`
  and the swept real-project list as regression inputs.

## Feature validation

`VitaCompatibility` runs before Bob compiles for `armv7-vita`, again before
bundling, and through `--validate-only`. It fails with a list of offending
resources and is the authoritative gate. The result is cached per `Project`, so
the editor's `resolve build bundle` invocation scans once.

Start with these rules:

| Pattern | Severity |
| --- | --- |
| `.model`, `.gltf`, `.glb`, `.mesh`, `.rig` | error |
| `.compute` | error |
| light resources | error |
| `.font` with `vector_font_mode: VECTOR_FONT_MODE_VECTOR` | error |
| `.render_target` with 3D/cubemap/array/float or multiple attachments | error |
| `.go`/`.collection` with Model, Mesh, Rig, or Light components | error |
| 3D `.collisionobject` | error |
| native extension manifest/dependency | error |
| `liveupdate.enabled = 1` | error |
| portrait orientation | error |
| display size not 960×544 | warning |
| texture larger than 2048 | warning |

Provide an explicit `--allow-unsupported` developer option, off by default. Do not
try to disable every unsupported property in the editor UI; the build gate plus a
pre-bundle validation command is the intended v1 design.

### Real-project sweep

- `defold/tutorial-side-scroller` (`bbd8e0e4`), `defold/tutorial-astronaut`
  (`56c5794b`), and `paweljarosz/defold-platformer-tutorial` (`da14d881`) are
  MIT 2D projects that validate, build, and bundle unchanged. They cover
  sprites, atlases, tilemaps, GUI, bitmap/DF fonts, particles, Box2D, and OGG.
- Do not expect desktop input bindings to be playable. The swept projects use
  `KEY_*` and mouse triggers, and side-scroller maps only gamepad up/down. The
  gate does not rewrite bindings.
- Display sizes other than 960x544 are warning-only. The original size is still
  passed to `vglInitExtended`; scaling and letterboxing are not implemented.
  The 960x640 platformer presents correctly on hardware (run 22); 1280x720 and
  1280x768 projects are still unverified.
- Projects without a `[vita]` section share the default `TITLE_ID=DEFOLDVIT`.
  Set `[vita] title_id = ABCDEFGHI` when installing several at once.
- Out-of-tree builds must merge `engine/engine/content/builtins` and
  `engine/font/content/builtins` into the project root; there is no installed
  builtins archive.
- Projects without `project.write_log_file` leave the previous
  `ux0:data/Defold/log.txt` in place. Run 22's log was still run 21's benchmark
  output; rely on the screen check or set `write_log_file = 2`.

## Vita homebrew practices

- Pin VitaSDK and vitaGL versions in documentation and build scripts.
- Use Vita3K for fast iteration, but verify rendering, memory, and timing on real
  hardware.
- Deploy with VitaShell FTP or `vitacompanion`; replacing `eboot.bin` is faster than
  reinstalling the VPK.
- Log with `sceClibPrintf` and/or a file under `ux0:data`; there is no useful
  stdout.
- Query free memory with `sceKernelGetFreeMemorySize` and `vglMemFree`; do not assume
  the full 512 MB is available.
- Do not force CPU/GPU clocks; leave them to the user unless there is a measured,
  opt-in reason.
- `libshacccg.suprx` is required for vitaGL shader compilation. It is a user
  prerequisite and must not be bundled.

## Pitfalls

| Pitfall | Symptom | Handling |
| --- | --- | --- |
| vitaGL version drift | Compiles but renders nothing | Pin the commit; verify include/lib paths |
| `vglSwapBuffers` boolean misuse | Wrong dialog/vsync behavior | Boolean is common-dialog state; use `vglWaitVblankStart` for vsync |
| `vglInitExtended` return misuse | Splash spins forever, engine reports window-open failure | It returns the resolution-fallback flag, not success; `GL_FALSE` is normal success |
| 32-bit LiveArea PNGs | VPK install fails with `0x8010113D` | Supply 8-bit indexed, non-interlaced PNGs at the required sizes (`icon0` 128x128, `bg0` 840x500, `startup` 280x158). `VitaBundler` converts ordinary PNGs and rejects wrong sizes, but pre-indexed art avoids quantisation |
| Manual VPK omits root resources | Materials/particles fail to load; game object instantiation fails | Include top-level `shader_*.spc`, `_generated_*.spritec`, and all compiled root files, or use `VitaBundler` |
| `exclude_gles_sm100` default | `.spc` has no shader entries; `Unable to get a valid shader from a ShaderDesc` | Bob forces `LANGUAGE_GLES_SM100` for `OS_ID_VITA` regardless of the project setting |
| `MAIN` audio port at 44.1 kHz | `sceAudioOutOpenPort` returns `0x80260008` | The MAIN port requires 48000 Hz; report 48 kHz from the device and let the mixer resample |
| Vita gamepad platform mismatch | `.gamepadsc` is 0 bytes; engine logs "No gamepad map found" and uses the raw fallback | Normalize both `vita` and `armv7-vita` to `vita` in `GamepadConverter` |
| vitaGL `GL_RED` subimage | Crash at PC 0 in `glTexSubImage2D` during the first font glyph upload | Map `TEXTURE_FORMAT_LUMINANCE`/`LUMINANCE_ALPHA` to `GL_LUMINANCE`/`GL_LUMINANCE_ALPHA` on Vita; vitaGL has no `U8_R` write callback |
| vitaGL `glPixelStorei` | `GL_INVALID_ENUM` and debug assert during texture upload | vitaGL only supports `GL_UNPACK_ROW_LENGTH`; leave `GL_UNPACK_ALIGNMENT` at 4 and rely on its tightly packed row handling |
| No early hardware logs | Splash hang with no diagnostics | Window backend appends to `ux0:data/Defold/boot.log` before/after vitaGL init |
| GL calls from worker threads | Random crashes/glitches | Disable Defold's auxiliary GL context; keep GL on the init thread |
| GLES2 has no UBOs | 3D lighting/PBR fail or draw nothing | Block 3D in v1; do not emulate UBOs |
| Float textures unavailable | Skinned models/vector fonts fail | Block models and vector fonts |
| Missing `-fshort-enums` host flag | Data abort at first JIT trace | Build host tools with the Vita enum layout |
| LuaJIT VM exhaustion | JIT allocation failures after a while | FFI off, reasonable `maxmcode`, single-thread JIT |
| `app0:` treated as writable | Save/cache failures | Use `ux0:data/<titleid>` |
| `argv[0]` assumptions | Resource paths wrong | Override `GetResourcesPath`/`GetApplicationPath` |
| No stdout | No logs during bring-up | `sceClibPrintf` and file logging |
| VitaSDK vitaGL without shader cache | `vglSetShaderCachePath` is a no-op; every launch recompiles shaders (5.9 s + 12.3 s stall) | Run `scripts/vita/build_vitagl.sh`; `sdk_vita.cmake` warns when the symbol is missing |
| Concurrent first texture transcode | Abort with `__gnu_cxx::__recursive_init_error` in `dmGraphics::Transcode`; resource job and main threads race on the function-local static | Initialize BasisU eagerly from `OpenGLInitialize` (`dmGraphics::TranscoderInitialize`); avoid function-local statics on worker paths |
| `render.*` in a game script | "You can only access render.* functions ... from a render script instance" and the rest of `init` is skipped | Keep render APIs in `.render_script`; use `sys.get_config_*` or `window.*` elsewhere |
| ParticleFX play from `init` | Component has not been created yet; the play message is lost and no particle instance exists | Post from the first `update` frame, after all components exist |
| ParticleFX message name | `msg.post("#id", "play_particlefx")` is silently dropped; the DDF name is `play_particle_fx` | Use `particlefx.play("#id")` or the exact `play_particle_fx` message id |
| Shared shader cache path | A second game reuses or corrupts another title's cache | Store caches under `ux0:data/Defold/<TITLE_ID>/shader_cache_v1`; the window backend derives the title id from `sceAppMgrAppParamGetString(0, 12, ...)` |
| ETC1 listed before PVRTC4 for RGBA art | Alpha is lost because ETC1 has no alpha and `pickOptimalFormat` does not drop it | Use a separate `opaque/` path profile for ETC1; keep PVRTC4 first in profiles that also receive RGBA |
| Desktop BC/ASTC formats advertised on Vita | The runtime picks BC1 before ETC1 and the GPU cannot sample it | Clear BC1/BC3/BC4/BC5/BC7 and ASTC from `m_TextureFormatSupport` on Vita after the extension scan |
| Truncated vitaGL shader cache | Data abort in `_glCompressedTexImage2D` on the next texture upload after a corrupt-cache launch | Apply `scripts/vita/patches/vitagl-shader-cache-validation.patch` and rebuild vitaGL with `scripts/vita/build_vitagl.sh` |
| `log.txt` overwritten per launch | A multi-launch test loses earlier runs | Read the appended `perf.log` and `boot.log`; save `log.txt` after the run you care about |
| `sceAppMgrReceiveSystemEvent` in a `while` loop | Hangs or floods the log with `resume event`; Vita3K leaves the event pending | Poll once per frame and require a >500 ms frame-loop stall before treating it as a resume |
| Shader compile at gameplay time | Long first-run stalls | Cache and prewarm shaders |
| Uncompressed textures | VRAM exhaustion | PVRTC/ETC1 profile and square atlases |
| Missing `libshacccg.suprx` | Shader compile fails | Document prerequisite; test on hardware |
| Vita3K without firmware | App boots, then `vglInitExtended` fails; a dumped module is rejected as still encrypted | Install firmware so Vita3K can decrypt `libshacccg.suprx`, or use hardware |
| Vita3K-only testing | Works in emulator, fails on device | Verify on real hardware before calling done |

## Open questions

- Whether the shader cache is complete after a scene's first full render, and
  how to invalidate it across engine/game updates (vitaGL keys by source hash).
- Best `vglInit*` memory thresholds for Defold's engine + game data.
- Shader prewarm policy; the on-disk cache now covers warm launches.
- Whether to expose raw pad state or named actions for hardware diagnostics;
  the demo uses named actions from `default.gamepads`.
- Local engine artifact discovery path in Bob/editor.
- Whether sockets/LiveUpdate and FFI are worth adding after v1.
- Whether a future native GXM backend is justified by performance.
