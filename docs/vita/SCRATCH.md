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
- Phase 4: done. Runs 25-27 validated the harness, memory, pacing, startup,
  textures, cache recovery, low memory, and suspend/resume. Final baseline:
  59.9 fps, p99 16.8 ms, 4 draws, 96,256 KiB free, 12.3 MiB heap, 0.09% drops.
  The 2 s cluster was the screen dimming; the rest were single OS frames.
- Remaining manual checks: a long continuous-audio soak (the smoke tone is
  one-shot) and a repeated reinstall/low-memory sweep on a second console.
- Phase 5 is optional and unimplemented: sockets/LiveUpdate, FFI, native
  extensions, or 3D. Pick it up only if a project needs it.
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
