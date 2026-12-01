# Scratch

Ephemeral working notes. Do not rely on this file as a source of truth.

Promote durable findings to `KNOWLEDGE.md`, decisions to `DECISIONS.md`, and
progress to `ROADMAP.md`. Delete notes that are no longer useful. Keep this file
short.

## Active work breakdown

- Phases 1–2: done. The smoke scene validates sprites, tilemaps, GUI/DF fonts,
  particles, OGG audio, gamepad, touch, and shader caching at 60 fps on hardware.
- v0.1 close-out: project sweep done (three MIT 2D projects build and bundle);
  plain `build` now runs the Vita gate. Smoke run 20 adds accelerometer logging.
- Pending hardware: `run20/vita-20-motion-bundle.vpk` (motion + audio),
  `run21/vita-21-luajit-bench.vpk` (LuaJIT numbers), and
  `run22/vita-22-platformer.vpk` (real project presentation); read
  `ux0:data/Defold/log.txt`.
- Phase 4: performance/hardening after the close-out measurements.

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
