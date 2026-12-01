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
- Phase 3.5: code complete. LiveArea assets/metadata, the full gamepad map, the
  `vita` Lua module, the hardware demo, and `USER_GUIDE.md` are in. Run 23
  passed: the merged engine renders and plays OGG audio.
- Pending hardware run: `run24/vita-24-hardware-demo.vpk`. Check the LiveArea
  art/title/version, every button and stick, front and rear touch separately and
  together, accelerometer/gyro, and the Star Catcher game.
- Phase 4: plan drafted in `ROADMAP.md`; start after the 3.5 hardware run. Begin
  with the repeat-run harness and memory characterization. Baselines are in
  `KNOWLEDGE.md`; the bench project is `scripts/vita/bench/`.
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
