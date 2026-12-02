# Defold Vita fork

This fork adds a community PlayStation Vita target (`armv7-vita`) to Defold.

The fork is published at <https://github.com/ksymph/defold-vita>. The `dev`
branch carries the port and periodically merges upstream `defold/dev`; tags such
as `v0.1.0-vita` mark validated milestones.

The target is deliberately narrow: a **2D-focused, low-level platform shim** built from
VitaSDK, vitaGL, Defold's existing OpenGL ES adapter, and LuaJITVita. It is a hobby
project, will not be upstreamed, and is not an official Defold or Sony platform.

## Start here

| Document | Purpose |
| --- | --- |
| [USER_GUIDE.md](USER_GUIDE.md) | How to make, configure, build, and ship a Vita game |
| [ROADMAP.md](ROADMAP.md) | Phases, current focus, next actions, acceptance criteria |
| [KNOWLEDGE.md](KNOWLEDGE.md) | Durable technical facts, architecture notes, pitfalls |
| [DECISIONS.md](DECISIONS.md) | Short architecture decision records (ADRs) |
| [SCRATCH.md](SCRATCH.md) | Ephemeral notes and experiments; prune regularly |

Read `README.md`, `ROADMAP.md`, and the relevant parts of `KNOWLEDGE.md` before
starting work. Check `DECISIONS.md` before reopening a settled design question.

## Scope

**v1 supports:** sprites, atlases, tilemaps, GUI, particle FX, bitmap/distance-field
fonts, WAV/OGG audio, Box2D 2D physics, gamepad/front-touch/rear-touch/motion
input, simple 2D render targets, PVRTC/ETC1 textures, custom LiveArea assets and
metadata, and LuaJIT with JIT enabled.

**v1 blocks:** 3D models/meshes/rigs, PBR, 3D lighting/shadows, compute shaders,
vector/SLUG fonts, instancing, MRT/float render targets, 3D physics, native
extensions, LiveUpdate/networking, profiler/record, and editor hot reload.

The detailed rationale is in [DECISIONS.md](DECISIONS.md). The implementation plan is
in [ROADMAP.md](ROADMAP.md).

## Documentation rules

- Update `ROADMAP.md` after every meaningful change: status, next actions, blockers.
- Keep `USER_GUIDE.md` current when a supported feature, setting, input, or
  build step changes. It is the user-facing reference, not implementation notes.
- Put durable findings and pitfalls in `KNOWLEDGE.md`. Do not leave them in scratch.
- Record architecture or scope changes as an ADR in `DECISIONS.md`.
- Use `SCRATCH.md` for investigations and rough notes. Promote useful content and
  delete the rest; it is not a permanent log.
- Keep entries compact. Link to code or upstream docs instead of copying them.
- Prefer one source of truth. Do not duplicate the same explanation across files.
- Use `YYYY-MM-DD` dates. Keep the newest status at the top of the roadmap.

Documentation is part of the change, not an afterthought. A code change that alters
scope, architecture, build steps, or known pitfalls is incomplete without a docs
update.

## Agent checklist

1. Read this file, `ROADMAP.md`, and the relevant `KNOWLEDGE.md` sections.
2. Run `git status --short --branch`; do not mix unrelated work.
3. Make the smallest change that fits the current phase.
4. Update docs alongside code: roadmap status, knowledge, and ADRs as needed.
5. Build or test the affected area. Record the result if it matters later.
6. Commit a focused change. Do not commit build output or generated files.
7. Re-check `git status` before finishing.

Suggested commit prefixes: `vita:` for port code, `build(vita):` for build changes,
`bob(vita):` for Bob/editor changes, and `docs(vita):` for documentation.

## Where the fork will live

| Area | Location |
| --- | --- |
| Platform build | `scripts/cmake/sdk_vita.cmake`, `scripts/cmake/platform_vita.cmake` |
| Window/input backend | `engine/platform/src/platform_window_vita.cpp` |
| Vita settings and perf | `engine/platform/src/platform_vita_settings.cpp`, `platform_vita_perf.cpp` |
| Runtime paths/sockets | `engine/dlib/src/dlib/sys_vita.cpp`, `socket_vita.cpp` |
| Audio device | `engine/sound/src/devices/device_vita.cpp` |
| Graphics compatibility | `engine/graphics/src/opengl/` Vita branches |
| LuaJIT patch | `external/luajit/vita.patch` |
| Bob/editor integration | `com.dynamo.cr/.../vita/`, `VitaBundler.java`, bundle editor script |
| Vita Lua module | `engine/engine/src/script/script_vita.cpp` |
| Hardware demo | `scripts/vita/hardware-demo/` |
| Perf harness and analyzer | `scripts/vita/perf/` |
| Texture comparison | `scripts/vita/textures/` |
| vitaGL patches | `scripts/vita/patches/` |
| Tooling check | `scripts/vita/check.sh` |
| Port documentation | `docs/vita/` |

Keep Vita-specific code in these locations. Avoid spreading `#ifdef` branches through
shared engine code unless the compiler or an existing platform seam requires it.
