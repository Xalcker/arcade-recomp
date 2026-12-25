-- Lo que MAME ve de las ROM de X-Men, para compararlo con `xmenrun --comprobar --volcar`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcar_programa.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcar_programa.lua") {
  programa = { 0x000000, 0x0FFFFF },
  regiones = { "audiocpu", "k052109", "k053246", "k054539" },
}
