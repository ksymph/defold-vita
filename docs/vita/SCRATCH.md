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
- Run 25 hardware results: the smoke soak, repeated launches, textures, and low
  memory passed. Free memory was stable at 96,256 KiB and the heap around
  12.3 MiB. Textures logged PVRTC4/ETC1 and the UI stayed uncompressed; the
  screenshots look right. No resume event was logged, so suspend/resume is still
  unverified. The second cache-test launch crashed: the truncated cache header
  made vitaGL underflow the program size and data-abort in the next texture
  upload. The pinned vitaGL now validates cache files.
- Run 26 hardware results: corrupt-cache recovery passed. Both DEFOLDCCH
  launches reached first swap (~4.8 s) with 8 files before init; the second
  launch no longer crashed. Pacing improved from one drop per report to one
  56 ms frame in ~50 s. No resume event appeared, so the PS press is either
  missing or the gap guard does not see the suspension.
- Run 27 hardware results: suspend/resume passed. One `resume event` at 226.7 s
  and one `perf resume`, with clean reports before and after. The ten-minute
  soak held 59.9 fps, p99 16.8 ms, 4 draws, and 33 drops in 117 reports
  (0.09%). `report_ms` ~0.8 ms and `mem_ms` ~0.5 ms, so the logger body is not
  the cause. Single 33-58 ms frames remain, plus a 2 s cluster around report 90
  (388-770 ms).
- Open question: what happened around 7.5 minutes in run 27? If it was a system
  overlay, screen dim, or memory-card stall, the 0.09% drop rate is an external
  baseline. If it was not, a control soak with reports buffered until close is
  the next experiment; the writer thread already moved periodic I/O off the
  frame thread.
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
