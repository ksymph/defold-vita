# Vita hardware playground

A small Defold project that exercises the Vita-specific hardware exposed by the
fork, plus a miniature game that uses all of it. It is also the reference project
for the LiveArea and `param.sfo` metadata supported by `VitaBundler`.

## What it shows

- Every gamepad button and both analog sticks.
- Front touch through Defold's normal touch input.
- Rear touch through the `vita.get_touch("rear")` Lua module.
- Accelerometer and gyroscope through `vita.get_motion()`.
- Console model and firmware through `vita.get_info()`.
- A custom LiveArea icon, background, start image, and title id.
- `APP_VER`, `VERSION`, and `PARENTAL_LEVEL` in `param.sfo`.

Press **START** to switch between the diagnostics page and the Star Catcher game.

## Build

The project uses the normal Bob bundle path, so the LiveArea assets and metadata
are produced by `VitaBundler`:

```sh
export DYNAMO_HOME=<dynamo_home>
export VITASDK=<vitasdk>
scripts/vita/hardware-demo/build.sh --output /tmp/vita_hardware_playground.vpk
```

Pass `--engine <dmengine ELF>` if the release engine is not at
`$DYNAMO_HOME/bin/armv7-vita/dmengine_release`. The script validates, builds, and
bundles the project, then copies the VPK to the requested path.

## Install and run

Install the VPK with VitaShell and launch it from the LiveArea. Progress and
input events are printed to the debug console and written to
`ux0:data/Defold/log.txt`. The window backend also writes
`ux0:data/Defold/boot.log`.

## Controls

| Input | Diagnostics | Star Catcher |
| --- | --- | --- |
| Left stick / D-pad | Shows raw values | Moves the ship |
| Front touch | Draws touch points | Drags the ship directly |
| Rear touch left/right | Draws touch points | Pushes the ship left/right |
| Tilt | Shows acceleration and gyro | Adds wind that moves stars |
| Cross | Logs a press | Restarts after game over |
| Circle / Square / Triangle | Logs a press | Logs a press |
| L1 / R1 | Logs a press | Logs a press |
| Start | Switches to the game | Switches back to diagnostics |
| Select | Logs the current state | Logs the current state |

## LiveArea assets

The source art lives in `project/vita/`:

```text
icon0.png    128x128   LiveArea icon
bg0.png      840x500   LiveArea background
startup.png  280x158   start image on the LiveArea gate
template.xml           a1 LiveArea template
```

All PNGs must be 8-bit indexed and non-interlaced. The bundler accepts ordinary
PNGs and converts them to indexed color, but the generated assets use an indexed
palette directly so they do not lose detail. Regenerate them with:

```sh
python3 scripts/vita/hardware-demo/generate_assets.py
```

The `game.project` `[vita]` section points at the assets:

```ini
[vita]
title_id = VITAPLAY1
app_version = 1.0
parental_level = 0
icon = /vita/icon0.png
livearea_background = /vita/bg0.png
livearea_startup = /vita/startup.png
livearea_template = /vita/template.xml
```

`project.title` becomes the LiveArea title, `project.developer` is recorded in
the bundle log, and `vita.app_version` becomes `APP_VER` and `VERSION`.
