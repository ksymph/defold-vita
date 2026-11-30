components {
  id: "script"
  component: "/main/smoke.script"
}
components {
  id: "gui"
  component: "/main/smoke.gui"
}
components {
  id: "sound"
  component: "/main/smoke.sound"
}
components {
  id: "tilemap"
  component: "/main/smoke.tilemap"
}
components {
  id: "particles"
  component: "/main/smoke.particlefx"
}
embedded_components {
  id: "sprite"
  type: "sprite"
  data: "default_animation: \"smoke\"\nmaterial: \"/builtins/materials/sprite.material\"\ntextures {\n  sampler: \"texture_sampler\"\n  texture: \"/main/smoke.atlas\"\n}\n"
  position {
    x: -160.0
    y: 0.0
    z: 0.0
  }
}
