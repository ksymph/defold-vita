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

The script builds with `bob-light`, then packages `game.projectc`, `main/`,
`builtins/`, and `input/` into the VPK. Install the VPK and launch it through
VitaShell. Rendering requires a console with `libshacccg.suprx`; a stock
Vita3K install without firmware stops at `vglInitExtended`.

Expected behavior: the sprite and tilemap appear, the GUI text is readable,
particles emit, a short sound plays on start, and the script prints touch and
gamepad events to the debug console.
