-- Lo que MAME ve de las ROM de Double Dragon II, para compararlo con `ddragon2run --comprobar --volcar`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcar_programa.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcar_programa.lua") {
  programa = { "maincpu", { 0x10000, 0x2FFFF }, { 0x08000, 0x0FFFF } },         -- los ocho bancos y la parte fija
  regiones = { "sub", "soundcpu", "chars", "sprites", "tiles", "oki" },
}
