-- Lo que MAME ve de las ROM, para compararlo con `pengorun --comprobar --volcar`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcar_programa.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcar_programa.lua") {
  programa = { { 0x0000, 0x7FFF } },
  regiones = { "gfx1", "proms", "namco" },
}
