# Scratch

Ephemeral working notes. Do not rely on this file as a source of truth.

Promote durable findings to `KNOWLEDGE.md`, decisions to `DECISIONS.md`, and
progress to `ROADMAP.md`. Delete notes that are no longer useful. Keep this file
short.

## Active work breakdown

- Phases 1–3: done. The smoke scene validates sprites, tilemaps, GUI/DF fonts,
  particles, OGG audio, gamepad, touch, and shader caching at 60 fps on hardware.
- v0.1 close-out: complete. Motion, LuaJIT, real-project presentation, startup,
  textures, editor bundling, and the build gate are validated.
- Phase 3.5: done. Run 24 passed the LiveArea, button, stick, touch, motion, and
  Star Catcher checks.
- Phase 4: implementation in progress. The measurement harness
  (`scripts/vita/perf/`), persistent `perf.log`, audio counters, per-title shader
  cache, cache diagnostics, resume handling, texture project, and
  `scripts/vita/check.sh` are in. The tooling check and focused Bob tests pass.
- Run 25 hardware results: the smoke soak, repeated launches, textures, low
  memory, and suspend/resume passed. The second cache-test launch crashed: the
  truncated cache header made vitaGL underflow the program size and data-abort
  in the next texture upload. The pinned vitaGL now validates cache files.
- Pending hardware run 26: rerun the cache test with the patched vitaGL
  (`run26/vita-26-cache.vpk`). The other run 25 results remain valid.
- Open measurement questions: actual `mallinfo` drift, whether a 10-minute run
  stays under p99 17 ms, whether the mixer ever starves, and whether ETC1 and
  PVRTC4 look acceptable at full size. The run 25 perf log is in `run25/`.
- Upstream `dev` is merged into the fork. Vita keeps stb_vorbis while non-Vita
  platforms use libnogg; see ADR-0015 for the split.

## Environment notes (local only)

- Host build environment: `defold-vita-misc/vita-build/env.sh`. `VITA_MISC`
  points at `defold-vita-misc`, which holds the build trees, test-run VPKs, and
  the pinned vitaGL source (`vitaGL/`).
- Git remotes: `origin` is `defold/defold` (upstream), `fork` is
  `ksymph/defold-vita`; `dev` tracks `fork/dev`. Fetch `origin/dev` and merge it
  into `dev` to take upstream changes.
- Host builds use a downloaded glibc sysroot + LLVM clang because this sandbox
  has no system compiler or headers.
- 32-bit host tools (LuaJIT generator) run through `qemu-i386` via
  `DEFOLD_LUAJIT_HOST_RUNNER`.
- Vita3K is the extracted AppImage under `/tmp/AppDir`; no firmware is
  installed, so rendering stops at `vglInitExtended`.
- Set `DEFOLD_VITA_ENGINE` to the built `dmengine` for CLI/editor bundling.

## Experiments

### Template

- **Date:**
- **Goal:**
- **Setup:**
- **Result:**
- **Next:**

## Parked ideas

- Sockets/LiveUpdate over Wi-Fi.
- FFI and statically linked native extensions.
- Native GXM backend.
- 3D support and vector fonts.
