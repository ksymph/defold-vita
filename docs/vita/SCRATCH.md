# Scratch

Ephemeral working notes. Do not rely on this file as a source of truth.

Promote durable findings to `KNOWLEDGE.md`, decisions to `DECISIONS.md`, and
progress to `ROADMAP.md`. Delete notes that are no longer useful. Keep this file
short.

## Active work breakdown

- Phase 1: done (build tooling, dlib, LuaJIT, headless engine, Vita3K boot).
- Phase 2: window/input backend, finish graphics compatibility, audio device,
  2D smoke scene.
- Phase 3: shader adapter, texture profile, VitaBundler/VPK, validator, editor
  command.

## Environment notes (local only)

- Host builds use a downloaded glibc sysroot + LLVM clang because this sandbox
  has no system compiler or headers.
- 32-bit host tools (LuaJIT generator) run through `qemu-i386` via
  `DEFOLD_LUAJIT_HOST_RUNNER`.
- The headless engine and smoke project are validated in the extracted Vita3K
  AppImage under `/tmp/AppDir`; no firmware is installed.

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
