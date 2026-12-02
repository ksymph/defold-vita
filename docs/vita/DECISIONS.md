# Decisions

Short architecture decision records for the Vita fork. Keep each entry to a few
lines. Use `Status: accepted`, `proposed`, `superseded`, or `rejected`.

## ADR-0001: Use a normal `armv7-vita` platform target

- **Date:** 2026-11-29
- **Status:** accepted
- **Context:** Defold has a private-vendor path for NDA console ports, but this is an
  open homebrew target and should behave like any other build target.
- **Decision:** Add `armv7-vita` through the public platform dispatch. Keep the
  backend in Vita-specific files instead of using `DEFOLD_IS_PRIVATE_VENDOR`.
- **Consequences:** A few explicit dispatch branches are required. Builds remain
  understandable and do not inherit console-only assumptions.

## ADR-0002: v1 is 2D-only

- **Date:** 2026-11-29
- **Status:** accepted
- **Context:** Defold's 3D path assumes UBOs, float textures, instancing, MRT, and
  other features that are missing or unreliable on GLES2/Vita.
- **Decision:** Support 2D rendering, 2D physics, GUI, particles, bitmap fonts, and
  audio. Block 3D models, lighting, PBR, skinning, compute, and vector fonts.
- **Consequences:** The port avoids the hardest renderer work. Unsupported projects
  fail early with clear errors instead of degrading silently.

## ADR-0003: Reuse `graphics_opengles` with vitaGL

- **Date:** 2026-11-29
- **Status:** accepted
- **Context:** vitaGL already exposes a GLES2-like API over `sceGxm`, and Defold has
  an OpenGL ES backend with a GLES2 path and GLSL ES 1.00 shader output.
- **Decision:** Add a small Vita compatibility layer to the existing OpenGL ES
  backend. Do not write a native GXM backend in v1.
- **Consequences:** Fastest path to a working renderer and minimal divergence.
  Performance depends on vitaGL; a native GXM backend remains a later option.

## ADR-0004: Use LuaJITVita with JIT enabled, FFI disabled

- **Date:** 2026-11-29
- **Status:** accepted
- **Context:** The Vita CPU is slow, and interpreter-only Lua would be a major
  performance limit. LuaJITVita has a verified working JIT on hardware.
- **Decision:** Rebase the LuaJITVita PSP2 patch onto Defold's pinned LuaJIT
  revision. Enable JIT, disable FFI and GC64 for v1.
- **Consequences:** Script performance improves substantially. FFI/native
  extensions stay out of scope, and the patch must be maintained across LuaJIT
  updates.

## ADR-0005: No native extensions or LiveUpdate in v1

- **Date:** 2026-11-29
- **Status:** accepted
- **Context:** Defold native extensions are statically linked and normally built by
  Extender. LiveUpdate and editor services require networking.
- **Decision:** Reject native extension manifests and LiveUpdate in the build
  validator. Stub sockets and use `engine_service_null`.
- **Consequences:** The first release is simpler and more predictable. Projects
  needing native code or remote updates need a later phase.

## ADR-0006: Build-time capability gate, not per-property editor blocking

- **Date:** 2026-11-29
- **Status:** accepted
- **Context:** Disabling unsupported properties throughout the editor would be
  invasive and brittle. Most unsupported features are detectable at the resource
  level.
- **Decision:** Add `VitaCompatibility` as an authoritative Bob validation step,
  plus a `--validate-only` check exposed to the editor. Do not add per-property UI
  disabling in v1.
- **Consequences:** Unsupported projects fail before packaging with actionable
  resource lists. Editor integration stays small.

## ADR-0007: Pin and vendor the graphics/runtime dependencies

- **Date:** 2026-11-29
- **Status:** accepted
- **Context:** vitaGL is actively developed and has had backward-incompatible API
  changes. Shader compilation behavior also changes across versions.
- **Decision:** Pin VitaSDK and vitaGL versions. Build vitaGL with shader caching
  enabled and keep a small, documented patch set if needed.
- **Consequences:** Reproducible builds and fewer “works on my checkout” failures.
  Updating vitaGL becomes a deliberate task with a smoke-test checklist.

## ADR-0008: Keep one generic Vita engine for v1

- **Date:** 2026-11-29
- **Status:** accepted
- **Context:** Building a separate stripped engine per project or maintaining a
  parallel app-manifest engine path adds complexity before the runtime is stable.
- **Decision:** Build one generic `armv7-vita` engine. Enforce the 2D subset with
  the build validator; optimize/strip later if measurements justify it.
- **Consequences:** Slightly larger engine binary and unused code, but a much
  simpler build, packaging, and debugging story.

## ADR-0009: Maintain a compact, agent-oriented documentation set

- **Date:** 2026-11-29
- **Status:** accepted
- **Context:** The port will span many sessions and agents; decisions and pitfalls
  are easy to lose or over-document.
- **Decision:** Keep `README.md`, `ROADMAP.md`, `KNOWLEDGE.md`, `DECISIONS.md`, and
  `SCRATCH.md` under `docs/vita/`. Update the roadmap and knowledge base with code
  changes; keep scratch ephemeral.
- **Consequences:** Agents get a small, current context. Documentation maintenance
  becomes part of the definition of done.

## ADR-0010: Use the VitaSDK-packaged vitaGL for Phase 0

- **Date:** 2026-11-30
- **Status:** accepted
- **Context:** vitaGL can be built from source or installed as a versioned
  package from the VitaSDK channel. The package is signed, reproducible, and
  already matches the pinned channel; a source build is only needed for custom
  compile flags.
- **Decision:** Pin VitaSDK channel `2026.08` and the packaged
  `vita/vitaGL 0.0.0.r1539.gee07531-1` (commit `ee07531`). Build vitaGL from
  source later only if shader-cache/vertex-layout flags or patches are needed.
- **Consequences:** Phase 0 has one fewer moving part. The package's compile
  flags are not documented, so the shader-cache configuration remains an open
  question until a source build is measured.

## ADR-0011: Force 32-bit enums on Vita

- **Date:** 2026-11-30
- **Status:** accepted
- **Context:** `arm-vita-eabi-gcc` defaults to the ARM EABI small-enum layout.
  Defold hashes and serializes structures containing enums and asserts
  four-byte enum fields. LuaJIT also requires the target and its host VM
  generator to agree on enum layout.
- **Decision:** Build all Vita engine and external targets with
  `-fno-short-enums`, and build the LuaJIT host generator with the same flag.
  Apply `vita.patch` before `defold.patch`.
- **Consequences:** Defold's layout assumptions hold. The engine and LuaJIT use
  32-bit enums consistently; no per-structure workaround is needed.

## ADR-0012: Keep a separate headless Vita build

- **Date:** 2026-11-30
- **Status:** accepted
- **Context:** Phase 1 needs to validate dlib, LuaJIT, resources, and project
  loading before vitaGL and the 2D window backend exist. Building the graphics
  backend would force incomplete GL compatibility code into the first milestone.
- **Decision:** Add `DEFOLD_VITA_HEADLESS` (default OFF). It selects
  `graphics_null` and the null window backend. The default Vita build remains
  the 2D `graphics_opengles` target.
- **Consequences:** Phase 1 can be built and booted independently. Phase 2
  removes the option from normal use; the headless target remains useful for
  tests and CI.

## ADR-0013: Build VPKs locally with VitaSDK tools

- **Date:** 2026-11-30
- **Status:** accepted
- **Context:** Defold does not host Vita engine artifacts, and v1 must not use
  Extender. Bob still needs an ELF to turn into `eboot.bin`.
- **Decision:** `VitaBundler` locates the engine from
  `<binary-output>/armv7-vita/dmengine`, then `DEFOLD_VITA_ENGINE`, then Bob's
  local artifact cache. It invokes `vita-elf-create`, `vita-make-fself`,
  `vita-mksfoex`, and `vita-pack-vpk` from `VITASDK`.
- **Consequences:** CLI and editor bundling work with a locally built engine.
  There is no remote download path; users must build or provide the engine.

## ADR-0014: Validation is a separate preflight

- **Date:** 2026-11-30
- **Status:** accepted
- **Context:** Unsupported 3D, vector-font, LiveUpdate, and native-extension
  content should fail with clear resource names before engine work.
- **Decision:** `VitaCompatibility` runs at bundle time and through
  `--validate-only`; `--allow-unsupported` downgrades findings for developers.
  The editor keeps a thin bundle command and does not block properties.
- **Consequences:** One authoritative gate for CLI and editor. Validation can
  run without building the engine or touching hardware.

## ADR-0015: Use stb_vorbis instead of the upstream Vorbis decoder on Vita

- **Date:** 2026-11-30
- **Status:** accepted
- **Context:** Older Defold releases added tremor as a separate decoder; it had
  no `armv7-vita` package. The fork kept the engine's `decoder_stb_vorbis.cpp`
  instead and validated OGG playback on hardware. Upstream now uses libnogg for
  non-Vita platforms, but that decoder is not needed for the Vita shim.
- **Decision:** On `armv7-vita`, build `decoder_ogg` from
  `decoder_stb_vorbis.cpp`, export `AudioDecoderStbVorbis`, and force
  `ENGINE_VORBIS_LIB` to `decoder_ogg` because Vita has no separate SIMD decoder.
  Non-Vita platforms use upstream's libnogg decoder.
- **Consequences:** Vita keeps a private copy of stb_vorbis under
  `engine/sound/src/stb_vorbis/`; upstream keeps one for its tests. The Vita
  decoder follows the common `Result`-returning `GetStreamInfo` interface.
  Revisit libnogg only if decode performance or quality on hardware is
  insufficient.

## ADR-0016: Build vitaGL from a pinned source with caches enabled

- **Date:** 2026-11-30
- **Status:** accepted
- **Context:** The VitaSDK vitaGL package exports `vglSetShaderCachePath` but is
  built without `HAVE_SHADER_CACHE`, so the call is a no-op. Runs 6 and 7 showed
  identical 5.9 s first-frame and 12.3 s scene-load stalls on cold and warm
  launches; every shader was recompiled on every launch.
- **Decision:** Build vitaGL from commit
  `ee075319f1a3220db2fd12f67ff69591e7db2ccc` with the package's `NO_DEBUG=1`,
  `HAVE_SHADER_CACHE=1`, and `NO_SPLASHSCREEN=1` through
  `scripts/vita/build_vitagl.sh`.
  `sdk_vita.cmake` warns when the installed archive lacks cache symbols.
- **Consequences:** Shaders are cached under `ux0:data/Defold/shader_cache_v1`
  and warm launches can skip runtime compilation. The local VitaSDK differs from
  `vdpm install vita/vitaGL`; the pinned commit and flags are reproducible. The
  splashscreen is disabled because it delayed the first swap by about 1 s (run
  18 first swap 5.66 s, run 19 4.69 s); `vglInitExtended` itself stays at
  3.5 s either way.
  A build that also enabled `HAVE_VERTEX_LAYOUT_CACHE=1` and omitted
  `NO_DEBUG=1` produced a black screen with only GUI text (run 8), so the cache
  build keeps the package's flags and only adds `HAVE_SHADER_CACHE=1`. Bump the
  cache path suffix when the vitaGL cache format or build flags change.

## ADR-0017: Expose Vita-only hardware through a built-in `vita` Lua module

- **Date:** 2026-12-01
- **Status:** accepted
- **Context:** Defold's standard input covers the gamepad, front touch, and
  accelerometer, but not the rear touch panel or gyroscope. The HID shim only
  reads touch device 0, and native extensions are blocked on Vita. Merging rear
  touches into the front touch stream would require an offset-id convention and
  would surprise existing touch controls.
- **Decision:** Keep front touch on Defold's normal input path and add a
  Vita-only built-in `vita` module in `engine/engine/src/script/script_vita.cpp`.
  It exposes `get_touch("front"|"rear")`, `get_motion()`, and `get_info()`.
  Rear touch and motion sampling start on first use, independently of the
  project's `input.use_accelerometer` setting.
- **Consequences:** Rear touch and gyro are explicit and cannot be confused with
  front touch. Projects that also target other platforms must guard `vita`
  calls. The module is registered only for `armv7-vita`; no shared HID or input
  semantics change. `vita.get_touch` uses the 960×544 bottom-left screen space
  used by Defold's input and GUI.

## ADR-0018: Configure LiveArea assets and metadata from project settings

- **Date:** 2026-12-01
- **Status:** accepted
- **Context:** The first bundler always wrote flat placeholder LiveArea art and
  only set `TITLE_ID` and `ATTRIBUTE2=12`. A real project needs its own icon,
  background, start image, template, and version metadata.
- **Decision:** Add `[vita]` project settings for `app_version`,
  `parental_level`, `icon`, `livearea_background`, `livearea_startup`, and
  `livearea_template`. `VitaBundler` copies or generates the images, converts
  ordinary PNGs to 8-bit indexed color, rejects wrong dimensions, and writes
  `APP_VER`, `VERSION`, and `PARENTAL_LEVEL` to `param.sfo`. Missing assets still
  fall back to generated placeholders.
- **Consequences:** The editor project-settings form exposes the new keys through
  `meta.properties`, while the CLI reads the same values. Custom LiveArea art is
  reproducible. `project.developer` and `project.publisher` remain Defold
  metadata because `param.sfo` has no matching fields; projects that want them
  visible should put them in the LiveArea art or template.

## ADR-0019: Measure with a persistent Vita perf log and an offline analyzer

- **Date:** 2026-12-01
- **Status:** accepted
- **Context:** `log.txt` is truncated on every launch, so a ten-launch memory
  test or a repeated cold/warm test loses the earlier runs. Pulling a log after
  every launch is slow and error-prone.
- **Decision:** When `vita.frame_stats = 1`, append frame pacing, memory,
  startup, and resume lines to `ux0:data/Defold/perf.log`. Keep `boot.log`
  appended as well. Add `scripts/vita/perf/analyze.py` to parse the files and
  enforce explicit thresholds. Cap `perf.log` at 512 KiB.
- **Consequences:** One hardware session can cover many launches. The analyzer
  is the place for pass/fail policy, so thresholds are visible and adjustable
  without recompiling. `perf.log` is shared across titles; launches carry a
  `project.title` marker and the analyzer can filter by title.

## ADR-0020: Keep shader caches per title and add cache diagnostics

- **Date:** 2026-12-01
- **Status:** accepted
- **Context:** The cache lived at `ux0:data/Defold/shader_cache_v1`, which every
  homebrew game shares. A cache keyed by shader source can collide across games,
  and Phase 4 needs to test cold and partially written caches without manual
  file surgery.
- **Decision:** Store the cache under
  `ux0:data/Defold/<TITLE_ID>/shader_cache_v1`, using
  `sceAppMgrAppParamGetString(0, 12, ...)`. Add `vita.shader_cache`,
  `vita.shader_cache_clear`, and `vita.shader_cache_corrupt` settings. The clear
  and corrupt modes are diagnostics; normal projects leave them off.
- **Consequences:** Title switches cannot reuse another game's cache. The cold
  and corrupt-cache acceptance tests are reproducible from project settings.
  Existing caches under the old global path are ignored once, which is expected.

## ADR-0021: Use path-based texture profiles for UI and opaque art

- **Date:** 2026-12-01
- **Status:** accepted
- **Context:** PVRTC4 is a good default for large square atlases but blurs crisp
  UI text. ETC1 is a better fit for opaque RGB art, but putting it first in a
  profile that also receives RGBA art loses alpha.
- **Decision:** Add an `Uncompressed` profile and `**/ui/**` and `**/gui/**` path
  rules to the built-in texture profiles. Keep PVRTC4 first in the default
  profile. Demonstrate ETC1 with a separate `opaque/` path profile in
  `scripts/vita/textures/`, and log the chosen runtime format on Vita.
- **Consequences:** UI atlases stay sharp without per-texture editor work. ETC1
  is opt-in by path, so RGBA art is safe. The texture test provides a visual and
  log-based regression check.

## ADR-0022: Validate vitaGL shader-cache files before unserializing

- **Date:** 2026-12-01
- **Status:** accepted
- **Context:** Run 25's corrupt-cache test truncated the eight cache files to
  eight bytes. vitaGL read the junk matrix-uniform count, advanced past the
  buffer, underflowed the program size, and data-aborted in the next texture
  upload. A crash or power loss can produce the same file state in normal use.
- **Decision:** Keep a small patch to the pinned vitaGL
  (`scripts/vita/patches/vitagl-shader-cache-validation.patch`). It bounds the
  matrix-uniform count, checks every offset and the sampler table against the
  file size, rejects empty or oversized program data, and leaves the shader
  source intact so the caller can compile normally. `scripts/vita/build_vitagl.sh`
  applies the patch after checking out the pinned commit.
- **Consequences:** A corrupt or partially written cache is ignored and
  rewritten instead of crashing. The patch is part of the reproducible vitaGL
  build and must be kept in sync when the pinned commit changes. Cold, warm, and
  corrupt-cache recovery still need a hardware retest (run 26).

## ADR-0023: Use a 0.1% drop budget for hardware soak tests

- **Date:** 2026-12-02
- **Status:** accepted
- **Context:** The run 27 ten-minute soak held 59.9 fps and p99 16.8 ms but had
  33 dropped frames (0.09%). The 2 s cluster coincided with the screen dimming;
  the remaining drops were single OS-level frames. `report_ms` and `mem_ms`
  stayed under 1 ms, and moving `perf.log` writes to a writer thread did not
  remove them, so the logger is not the cause.
- **Decision:** Use p99 ≤ 17.0 ms, 4 draw calls, and a 0.1% dropped-frame budget
  as the hardware soak guardrail. Zero drops remains the steady-state target;
  a documented screen dim or system pause does not count as a renderer
  regression.
- **Consequences:** The acceptance reflects a real console with storage and
  system activity instead of an idealised run. Investigate a future run only if
  drops are sustained, p99 rises, or the pattern changes from isolated frames.
