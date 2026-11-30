# Scratch

Ephemeral working notes. Do not rely on this file as a source of truth.

Promote durable findings to `KNOWLEDGE.md`, decisions to `DECISIONS.md`, and
progress to `ROADMAP.md`. Delete notes that are no longer useful. Keep this file
short.

## Active work breakdown

- Phases 1–3: code-complete; the 2D smoke scene ran at 60 fps on hardware
  (run 6/7, debug). Run 8's shader-cache build added a vertex-layout cache and
  rendered only GUI text; run 9 keeps the package's `NO_DEBUG=1` and enables
  only the shader cache.
- v0.1 close-out: run-9 render/audio check, warm-cache test, compressed-texture
  format check, release measurement, heap-drift follow-up, editor bundling,
  motion/audio, and a few real 2D projects.
- Phase 4: performance/hardening only after those measurements exist.

## Environment notes (local only)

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
