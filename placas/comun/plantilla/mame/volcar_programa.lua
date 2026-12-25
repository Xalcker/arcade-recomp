-- Lo que MAME ve de las ROM, para compararlo con `mijuegorun --comprobar --volcar`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcar_programa.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcar_programa.lua") {
  programa = { 0x000000, @ROM_FIN@ },
  regiones = { @REGIONES_LUA@ },
}
