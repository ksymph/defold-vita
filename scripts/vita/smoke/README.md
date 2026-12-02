# Vita 2D smoke project

Small 960x544 scene covering sprites, GUI text, a tilemap, particles, a
distance-field font, OGG sound, gamepad input, and front-touch input.

The project targets `armv7-vita` and is assembled into a temporary work dir so
the repository does not need a copy of the builtins.

```sh
export DYNAMO_HOME=<dynamo_home>
export VITASDK=<vitasdk>
scripts/vita/smoke/build.sh --engine <path-to-dmengine> --output /tmp/defold_vita_smoke.vpk
```

The script also accepts `--project-dir <dir>`, `--variant debug|release`,
`--title`, `--title-id`, and repeatable `--setting section.key=value` overrides.
The texture project and the Phase 4 cache test use those options.

For the Phase 4 measurement packages, use `scripts/vita/perf/build.sh`; it builds
the smoke, cache, and texture VPKs into a `runN/` directory and pairs with
`scripts/vita/perf/analyze.py`.

The script builds with `bob-light`, then packages every compiled root resource
(`game.projectc`, `shader_*.spc`, generated sprite/glyph files, `main/`,
`builtins/`, and `input/`) into a minimal VPK (title id `DEFOLDSMK`, no LiveArea).
For a full bundle with LiveArea, use Bob:

```sh
DEFOLD_VITA_ENGINE=<path-to-dmengine> \
  java -cp "$DYNAMO_HOME/share/java/bob-light.jar" com.dynamo.bob.Bob \
  --root <work-dir> --platform armv7-vita --variant debug \
  --output build/default --bundle-output <bundle-dir> bundle
```

Install the VPK and launch it through VitaShell. Rendering requires a console with
`libshacccg.suprx`; a stock Vita3K install without firmware stops at
`vglInitExtended`.

Keep manual test rounds in an incrementing directory and name the packages with
the same counter, for example `run3/vita-3-smoke.vpk` and
`run3/vita-3-bundle.vpk`.

Expected behavior: on a dark blue clear color, a bright 64x64 checkerboard
sprite appears left of center, a 2x2 tilemap block appears right of center, the
GUI text is readable, particles emit, a one-second tone plays on start, and the
script prints touch and gamepad events to the debug console. The project enables
`input.use_accelerometer`, so tilting the console prints
`Vita smoke: acc x y z` about once every 30 input frames. Runs from run 6 onward
also log a `perf` line every 5 seconds.

The project sets `project.write_log_file = 2`, so the engine writes
`ux0:data/Defold/log.txt`. The window backend also writes
`ux0:data/Defold/boot.log` before and after vitaGL initialization, which is the
first file to check if the splash screen does not go away.
