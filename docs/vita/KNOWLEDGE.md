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

- `TARGET_PLATFORM=armv7-vita`; `TARGET_PLATFORM_OS=vita`.
- `sdk_vita.cmake` finds `VITASDK` and sets VitaSDK's `vita.toolchain.cmake`.
- `platform_vita.cmake` sets:
  - `DM_PLATFORM_VITA`
  - `DEFOLD_PLATFORM_GRAPHICS_LIBS=graphics_opengles`
  - `DEFOLD_PLATFORM_GRAPHICS_SYMBOLS=GraphicsAdapterOpenGLES`
  - `DEFOLD_PLATFORM_SUPPORTS_COMPUTE=OFF`
  - `DEFOLD_PLATFORM_SUPPORTS_FPIC=OFF` (unless testing proves otherwise)
  - Vita system and `vitaGL` link libraries
- Add `-Wl,-q` so `vita-elf-create` can read relocations.
- The standard `main.cpp` path should work; add a Vita-specific entry only if the
  toolchain or startup sequence requires it.
- Build one generic Vita engine for v1. Do not build per-project engines or a
  separate 2D-only engine until the validator and packaging are stable.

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
- Keep WAV and OGG decoders; Opus is optional.
- Avoid OpenAL in v1; it adds a dependency without a clear Vita benefit.

### Input

- Map `SceCtrl` buttons and analog axes to Defold's joystick API.
- Map front touch to Defold touch; rear touch can be ignored or added later.
- Add a `platform: vita` mapping to `default.gamepads`.
- Keyboard/mouse APIs can return zero/false.
- Safe area is the full 960×544 screen.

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
- Useful build options: `HAVE_SHADER_CACHE=1`, `HAVE_VERTEX_LAYOUT_CACHE=1`;
  consider `NO_DEBUG=1` after stability. Avoid aggressive speedhacks until the
  2D path is stable.
- Initialize with `vglInitExtended` or `vglInitWithCustomThreshold`; set a RAM
  threshold that leaves room for Defold and game data.
- Call `vglSetSemanticBindingMode(VGL_MODE_POSTPONED)`.
- Set `vglSetShaderCachePath("ux0:data/<titleid>/shader_cache")` before init.
- Vsync: use `vglWaitVblankStart(GL_TRUE)`. Swap with
  `vglSwapBuffers(GL_FALSE)`; the boolean is common-dialog state, not vsync.
- Runtime shader compilation uses Sony's `libshacccg.suprx`. It must exist on the
  console; do not bundle it. Document it as a user prerequisite.
- Shader compilation can be slow and sensitive to heap pressure. Cache compiled
  shaders and prewarm built-ins during a loading screen.

### Shaders

- Defold's SM100 path emits GLSL ES 1.00, which vitaGL translates to Cg.
- Add Vita to Bob's GLES shader adapter selection.
- Prefer emitting only `LANGUAGE_GLES_SM100` for Vita; SM300 is not usable.
- Keep generated shader variants small and avoid dead helper functions with unused
  sampler parameters; they can trigger translator/compiler failures.
- Watch for vitaGL translator differences such as `mod()` semantics. Patch
  vitaGL only if a built-in shader actually hits the issue.

### Textures

- Vita supports PVRTC and ETC1; vitaGL also exposes PVRTC v2.
- Defold's Basis transcoder can output PVRTC1 4bpp and ETC1.
- Add `OS_ID_VITA` and a Vita texture profile: PVRTC4 for square RGBA, ETC1 for
  RGB, RGBA fallback for non-square alpha textures.
- Prefer square power-of-two atlases. PVRTC1 is not suitable for every non-square
  texture; uncompressed RGBA costs VRAM.
- Keep textures ≤2048 where possible; the GPU can do larger, but memory and
  cache behavior are worse.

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
- Defold pins a newer LuaJIT v2.1 revision than LuaJITVita's base. Rebase the small
  PSP2 patch onto Defold's revision as `external/luajit/vita.patch`.
- CMake definitions for Vita: `LUAJIT_OS=LUAJIT_OS_PSP2`,
  `LUAJIT_DISABLE_GC64`, `LUAJIT_USE_SYSMALLOC`.
- Do **not** set `LUAJIT_DISABLE_JIT`.
- v1 disables FFI: `LUAJIT_DISABLE_FFI`. Native extensions are out of scope and
  this avoids the callback block and extra libraries.
- Build the host VM generator with `-fshort-enums` and `LUAJIT_OS_PSP2`; a mismatch
  causes a data abort on the first trace.
- Link the kernel/module libraries needed for VM memblocks, plus `pthread` and `m`.
- Limits: ~16 MB VM space total, up to 8 MB mcode, one thread running JIT code.
- Bundle `jit/*.lua` only if using `jit.util`/`jit.p`.
- Keep an interpreter fallback (`jit.off()` or a build flag) for isolating crashes.

## Bob, bundler, editor

- Add `Platform.Armv7Vita` and `PlatformArchitectures.Vita`.
- Add `OS_ID_VITA` to `graphics_ddf.proto`.
- Add Vita to the GLES shader adapter mapping.
- `VitaBundler` converts the engine ELF to `.velf`/`eboot.bin`, creates `param.sfo`
  with `ATTRIBUTE2=12`, and packs the VPK.
- The VPK must contain `eboot.bin`, `param.sfo`, LiveArea assets, `game.projectc`,
  `game.arci`, `game.arcd`, and `game.dmanifest`.
- For v1, build the engine locally and let Bob find it. Do not add Defold-hosted
  Vita artifact downloads or Extender support.
- Add a Vita bundle command to `bundle.editor_script`; no install/launch integration
  is required for the first version.
- Add a `vita` context to `template.appmanifest` and Vita entries to
  `app_manifest.clj` when editor support is added.

## Feature validation

`VitaCompatibility` runs during Bob builds for `armv7-vita` and fails with a list of
offending resources. It is the authoritative gate.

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
| GL calls from worker threads | Random crashes/glitches | Disable Defold's auxiliary GL context; keep GL on the init thread |
| GLES2 has no UBOs | 3D lighting/PBR fail or draw nothing | Block 3D in v1; do not emulate UBOs |
| Float textures unavailable | Skinned models/vector fonts fail | Block models and vector fonts |
| Missing `-fshort-enums` host flag | Data abort at first JIT trace | Build host tools with the Vita enum layout |
| LuaJIT VM exhaustion | JIT allocation failures after a while | FFI off, reasonable `maxmcode`, single-thread JIT |
| `app0:` treated as writable | Save/cache failures | Use `ux0:data/<titleid>` |
| `argv[0]` assumptions | Resource paths wrong | Override `GetResourcesPath`/`GetApplicationPath` |
| No stdout | No logs during bring-up | `sceClibPrintf` and file logging |
| Shader compile at gameplay time | Long first-run stalls | Cache and prewarm shaders |
| Uncompressed textures | VRAM exhaustion | PVRTC/ETC1 profile and square atlases |
| Missing `libshacccg.suprx` | Shader compile fails | Document prerequisite; test on hardware |
| Vita3K-only testing | Works in emulator, fails on device | Verify on real hardware before calling done |

## Open questions

- Exact vitaGL commit and build flags to pin.
- Best `vglInit*` memory thresholds for Defold's engine + game data.
- Shader prewarm policy and cache invalidation/versioning.
- Title ID, app name, and LiveArea asset defaults.
- Local engine artifact discovery path in Bob/editor.
- Whether sockets/LiveUpdate and FFI are worth adding after v1.
- Whether a future native GXM backend is justified by performance.
