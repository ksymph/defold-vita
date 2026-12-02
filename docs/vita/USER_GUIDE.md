# Defold on PS Vita: user guide

This guide is for people making a game for the Vita with this fork. It explains
what the target supports, how to configure a project, how the Vita hardware is
exposed to Lua, and how to build and install a VPK.

The fork is a hobby project. It is not an official Defold or Sony platform, and
it does not produce PSN or store packages. It targets homebrew consoles.

Last updated: 2026-12-01.

## What works

The target is a 2D runtime. These features are implemented and have been run on
hardware:

| Area | Status |
| --- | --- |
| Sprites, atlases, tilemaps | Yes |
| GUI, bitmap fonts, distance-field fonts | Yes |
| Particle FX | Yes |
| WAV and OGG audio | Yes |
| Box2D 2D physics | Yes |
| Gamepad, front touch, motion | Yes |
| Rear touch and gyroscope | Yes, through the `vita` Lua module |
| Simple 2D render targets | Yes |
| PVRTC and ETC1 textures | Yes |
| LuaJIT with JIT enabled | Yes |
| Custom LiveArea assets and metadata | Yes |
| 960x544 presentation | Yes |

These features are not available:

- 3D models, meshes, rigs, PBR, 3D lighting, and shadows
- Compute shaders, instancing, MRT, and float render targets
- 3D physics
- Vector and SLUG fonts
- Native extensions and LuaJIT FFI
- LiveUpdate, networking, and the editor's live reload
- The profiler and record tools
- A native GXM renderer

The build validates the project and fails with a clear error when it finds an
unsupported resource. `--allow-unsupported` exists for engine development, but
it does not make those features work on the console.

## Before you start

You need:

- A PS Vita with homebrew support and `libshacccg.suprx` installed.
- VitaSDK with `vita-elf-create`, `vita-make-fself`, `vita-mksfoex`, and
  `vita-pack-vpk`.
- A `dmengine` built for `armv7-vita` from this fork.
- Bob or the Defold editor from this fork.

There are no prebuilt Vita engines yet. Build one from the fork with the normal
Vita build command:

```sh
python3 scripts/build.py --platform=armv7-vita --skip-tests --skip-bob-light \
  build_engine -- --skip-build-tests
```

The resulting binaries are under `$DYNAMO_HOME/bin/armv7-vita/`. The editor has
no engine download path for Vita, so set `DEFOLD_VITA_ENGINE` to the engine
binary before bundling. `KNOWLEDGE.md` covers the VitaSDK setup and pinning.

## Project settings

Set the display to the Vita's native size:

```ini
[display]
width = 960
height = 544
```

Other sizes are accepted with a warning, but the game will be scaled or
letterboxed. Design for 960x544.

Add a `[vita]` section:

```ini
[project]
title = My Vita Game
version = 1.0
developer = Your Name
publisher = Your Studio
write_log_file = 2
log_dir = ux0:data/Defold

[vita]
title_id = MYGAME001
app_version = 1.0
parental_level = 0
icon = /vita/icon0.png
livearea_background = /vita/bg0.png
livearea_startup = /vita/startup.png
livearea_template = /vita/template.xml
frame_stats = 1
frame_stats_interval = 5
shader_cache = 1
```

| Setting | Meaning |
| --- | --- |
| `vita.title_id` | Nine uppercase letters or digits. Use your own id. The default is `DEFOLDVIT`. |
| `vita.app_version` | Version written to `param.sfo` as `APP_VER` and `VERSION`. Defaults to `project.version`. |
| `vita.parental_level` | Parental control level, 0 to 11. |
| `vita.icon` | LiveArea icon, 128x128 PNG. |
| `vita.livearea_background` | LiveArea background, 840x500 PNG. |
| `vita.livearea_startup` | Start image shown on the LiveArea gate, 280x158 PNG. |
| `vita.livearea_template` | Optional `template.xml` override. |
| `vita.frame_stats` | Set to 1 to log a `perf` line at runtime. |
| `vita.frame_stats_interval` | Seconds between `perf` lines. |
| `vita.shader_cache` | 1 keeps a per-title shader cache. 0 forces recompiles. |
| `vita.shader_cache_clear` | Diagnostic: 1 deletes the cache before startup on every launch. |
| `vita.shader_cache_corrupt` | Diagnostic: 1 truncates existing cache files before startup. |
| `vita.test_reserve_mb` | Diagnostic: reserve this many MiB before startup to simulate low memory. |

The shader cache lives at
`ux0:data/Defold/<TITLE_ID>/shader_cache_v1`. It is per title, so two games do
not share or overwrite each other's compiled shaders. A truncated or partially
written cache file is detected and ignored; the shader is compiled again and the
cache is rewritten. Leave the clear and corrupt settings at 0 for normal builds;
they exist to test cache recovery.

If you leave the image or template settings empty, the bundler generates simple
placeholders so the VPK still installs.

### LiveArea assets

The LiveArea has three standard images:

| File | Size | Purpose |
| --- | --- | --- |
| `sce_sys/icon0.png` | 128x128 | Bubble icon |
| `sce_sys/livearea/contents/bg0.png` | 840x500 | Background |
| `sce_sys/livearea/contents/startup.png` | 280x158 | Image on the start gate |

The Vita only accepts 8-bit indexed, non-interlaced PNGs. The bundler converts
normal PNGs to indexed color and fails with a clear error if an image has the
wrong size. For the best result, supply images that are already indexed.

The default `template.xml` is:

```xml
<?xml version="1.0" encoding="utf-8"?>
<livearea style="a1" format-ver="01.00" content-rev="1">
  <livearea-background><image>bg0.png</image></livearea-background>
  <gate><startup-image>startup.png</startup-image></gate>
</livearea>
```

You can replace it with your own `a1` template. If you do, keep the image names
you use in the template consistent with the images the bundler writes.

`project.title` becomes the LiveArea title. `project.developer` and
`project.publisher` are Defold project settings, not `param.sfo` fields; use them
in your LiveArea art or template text if you want them visible on the console.
The demo project in `scripts/vita/hardware-demo/` shows a complete setup.

## Input

### Gamepad

The Vita controller is exposed through Defold's normal gamepad input. Bind the
actions you need in `input/game.input_binding`:

```text
gamepad_trigger {
  input: GAMEPAD_RPAD_DOWN
  action: "jump"
}
gamepad_trigger {
  input: GAMEPAD_LSTICK_LEFT
  action: "move_left"
}
```

The default Vita mapping is:

| Vita control | Defold input |
| --- | --- |
| Left stick | `GAMEPAD_LSTICK_LEFT/RIGHT/UP/DOWN` |
| Right stick | `GAMEPAD_RSTICK_LEFT/RIGHT/UP/DOWN` |
| D-pad | `GAMEPAD_LPAD_LEFT/RIGHT/UP/DOWN` |
| Cross | `GAMEPAD_RPAD_DOWN` |
| Circle | `GAMEPAD_RPAD_RIGHT` |
| Square | `GAMEPAD_RPAD_LEFT` |
| Triangle | `GAMEPAD_RPAD_UP` |
| L1 / R1 | `GAMEPAD_LSHOULDER` / `GAMEPAD_RSHOULDER` |
| Select / Start | `GAMEPAD_BACK` / `GAMEPAD_START` |
| L3 / R3 | `GAMEPAD_LSTICK_CLICK` / `GAMEPAD_RSTICK_CLICK` |

Defold calls the face-button cluster the "right pad". That is why Cross is
`GAMEPAD_RPAD_DOWN`, not `GAMEPAD_A`. It is the same naming used by the other
platform gamepad mappings.

Analog stick actions report `action.value` from 0 to 1. Combine the two
directions to get a signed value:

```lua
function on_input(self, action_id, action)
    if action_id == hash("move_left") then
        self.move = -action.value
    elseif action_id == hash("move_right") then
        self.move = action.value
    end
end
```

### Front touch

Front touch uses Defold's normal touch input. Bind `TOUCH_MULTI` to an action:

```text
touch_trigger {
  input: TOUCH_MULTI
  action: "touch"
}
```

The action contains one entry per finger:

```lua
function on_input(self, action_id, action)
    if action_id == hash("touch") then
        for _, touch in ipairs(action.touch or {}) do
            if touch.pressed then
                print(touch.id, touch.x, touch.y)
            end
        end
    end
end
```

`touch.id` stays the same for the lifetime of a finger. `x` and `y` are in
960x544 screen coordinates.

### Rear touch

Rear touch is not part of Defold's normal touch input. Poll it through the
`vita` module, once per frame:

```lua
function update(self, dt)
    for _, touch in ipairs(vita.get_touch("rear")) do
        if touch.u < 0.33 then
            -- left third of the rear panel
        elseif touch.u > 0.67 then
            -- right third
        end
    end
end
```

Each touch has:

| Field | Meaning |
| --- | --- |
| `id` | Touch id while it is active |
| `x`, `y` | Position in 960x544 screen coordinates |
| `u`, `v` | Normalized 0..1 position |
| `force` | Pressure value from the panel |

The module also accepts `"front"` if you prefer to poll the front panel instead
of using Defold's touch actions. Front and rear touches are separate lists, so a
rear touch never appears as a front touch.

The coordinates use the same bottom-left origin as Defold's input and GUI
coordinates. `u` grows to the right; `v` grows upward.

### Motion and gyro

Enable the accelerometer in `game.project` if you want it through normal input:

```ini
[input]
use_accelerometer = 1
```

Then handle it in `on_input`:

```lua
function on_input(self, action_id, action)
    if action_id == nil and action.source == hash("accelerometer") then
        print(action.acc_x, action.acc_y, action.acc_z)
    end
end
```

Values are in m/s². This path is useful for code that already handles Defold's
accelerometer on other platforms.

For the gyroscope and orientation, use `vita.get_motion()`:

```lua
local motion = vita.get_motion()
if motion then
    local a = motion.acceleration       -- m/s²
    local g = motion.angular_velocity   -- radians per second
    local q = motion.orientation        -- quaternion { x, y, z, w }
end
```

`vita.get_motion()` returns `nil` if the sensors cannot be read. The module
starts motion sampling the first time you call it, so `input.use_accelerometer`
is not required for this API.

### Console information

```lua
local info = vita.get_info()
print(info.device)    -- "vita" or "vita_tv"
print(info.firmware)  -- firmware version string
print(info.model)     -- raw model value
```

Firmware strings can be spoofed on modified systems. Treat the value as
informational.

### `vita` API summary

| Call | Returns |
| --- | --- |
| `vita.get_touch("front")` / `vita.get_touch("rear")` | Array of `{ id, x, y, u, v, force }` |
| `vita.get_motion()` | `{ acceleration, angular_velocity, orientation, timestamp }` or `nil` |
| `vita.get_info()` | `{ device, model, firmware }` |

### The `vita` module is Vita-only

Code that also runs on other platforms should guard the calls:

```lua
if vita and vita.get_motion then
    local motion = vita.get_motion()
end
```

## Textures

Build with `--texture-compression` (or the editor's texture-compression option)
to use the Vita texture profiles. The defaults are:

- Square RGBA and RGB atlases use PVRTC4.
- Atlases under a `ui/` or `gui/` path stay uncompressed, so text and thin lines
  remain sharp.
- Bitmap fonts are generated uncompressed.

ETC1 is available for opaque art. Put those atlases under an `opaque/` path and
give them a profile that lists `TEXTURE_FORMAT_RGB_ETC1` first. Do not put ETC1
first in a profile that also receives RGBA art, because ETC1 has no alpha
channel. `scripts/vita/textures/` is a working example with a smooth PVRTC4
atlas, an ETC1 atlas, and an uncompressed UI atlas.

Vita builds log `Vita texture: <path> format=<n>` for each transcoded texture.
Format 11 is RGBA PVRTC4, format 12 is RGB ETC1, and uncompressed textures do
not log the line.

## Build and install

### Command line

Build the project, then bundle it with the Vita engine:

```sh
export DYNAMO_HOME=<dynamo_home>
export VITASDK=<vitasdk>

java -cp "$DYNAMO_HOME/share/java/bob-light.jar" com.dynamo.bob.Bob \
  --root /path/to/project \
  --platform armv7-vita \
  --variant release \
  --output build/default \
  build

DEFOLD_VITA_ENGINE=/path/to/dmengine_release \
java -cp "$DYNAMO_HOME/share/java/bob-light.jar" com.dynamo.bob.Bob \
  --root /path/to/project \
  --platform armv7-vita \
  --variant release \
  --output build/default \
  --bundle-output /path/to/bundle \
  bundle
```

To check a project without building it:

```sh
java -cp "$DYNAMO_HOME/share/java/bob-light.jar" com.dynamo.bob.Bob \
  --root /path/to/project --platform armv7-vita --validate-only
```

The VPK is written to `<bundle-output>/<ProjectName>/<ProjectName>.vpk`.

### Editor

Set `DEFOLD_VITA_ENGINE` in the environment before starting the editor, then use
**Project > Bundle > Vita Application**. The editor needs the same Vita engine
and VitaSDK tools as the command line.

### Install

Copy the VPK to the console and install it with VitaShell. Launch the game from
the LiveArea. The first launch is slower because vitaGL builds its shader cache.

## Firmware and homebrew

The target uses the community VitaSDK and standard user-mode APIs. It does not
use PSN services, trophies, or the official Sony SDK, and it does not produce a
store package. Run it on a homebrew-enabled console.

vitaGL compiles shaders at runtime, so `libshacccg.suprx` must be available on
the console. Install it with the usual homebrew tooling before launching a game.

The console model and firmware are available through `vita.get_info()`. Firmware
strings can be spoofed on modified systems. Vita TV is detected as `vita_tv`, but
the fork has only been validated on a handheld Vita.

## Logs and performance

If `project.write_log_file = 2`, the engine writes `ux0:data/Defold/log.txt`.
The Vita window backend also writes `ux0:data/Defold/boot.log` with timestamps
for startup stages. `boot.log` is the first file to check if the splash screen
does not go away.

With `vita.frame_stats = 1`, the engine writes a `perf` line every
`vita.frame_stats_interval` seconds. It includes frame time, draw calls, and
free memory. The same data is appended to `ux0:data/Defold/perf.log`, which
survives the per-launch overwrite of `log.txt` and also records first-frame
memory and resume events. The validated smoke scene runs at 59.9-60.1 fps with
p99 16.8 ms, 4 draw calls, and 96,256 KiB free. A ten-minute run had 0.09%
dropped frames: the 2 s cluster was the screen dimming and the rest were single
OS-level frames. Suspend/resume is handled and was verified on hardware.

Startup is about 4.7 seconds to the first frame on a warm cache and 5.0 seconds
cold. Most of that is `vglInitExtended` (about 3.5 seconds) and is a known cost,
not a bug.

The fork includes a measurement harness for repeated runs:

```sh
scripts/vita/perf/build.sh --run 25 --output-dir <runs-dir> \
    --engine "$DYNAMO_HOME/bin/armv7-vita/dmengine_release" --project all
scripts/vita/perf/analyze.py <runs-dir>/run25
```

`scripts/vita/perf/README.md` explains the session, the console files to copy,
and the pass/fail thresholds. `scripts/vita/check.sh` runs the CLI
validate/build/bundle path and inspects the VPK.

## Things to know

- **Audio runs at 48 kHz.** The Vita's main audio port rejects 44.1 kHz; the
  engine reports 48 kHz and Defold resamples as needed.
- **Textures use PVRTC4 by default.** `ui/` and `gui/` atlases stay uncompressed;
  `opaque/` atlases can opt into ETC1. ETC2 is avoided because vitaGL decodes it
  in software.
- **LiveArea PNGs are strict.** They must be 8-bit indexed and non-interlaced.
  The bundler converts ordinary PNGs and checks the size.
- **Title ids are nine characters.** Use uppercase letters and digits. The
  shader cache is stored per title.
- **Suspend and resume are handled.** Pressing the PS button and returning
  resets the frame clock and resumes sound without a restart. A long suspension
  does not arrive as one giant frame delta.
- **The engine is not downloaded by the editor.** Point `DEFOLD_VITA_ENGINE` at
  your build.
- **Networking and native extensions are rejected at build time.** This is
  deliberate; the target is a 2D runtime, not a general Vita platform.
- **The demo is the best reference.** `scripts/vita/hardware-demo/` shows every
  supported hardware feature, a complete LiveArea setup, and a small game.

## Keeping this guide current

This is the user-facing reference for the fork. Update it whenever a supported
feature, project setting, input mapping, or build step changes. Internal
implementation notes belong in `KNOWLEDGE.md`; architecture decisions belong in
`DECISIONS.md`.
