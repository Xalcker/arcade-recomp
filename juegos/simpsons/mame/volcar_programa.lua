-- Lo que MAME ve de las ROM de The Simpsons, para compararlo con `simpsonsrun --comprobar --volcar`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcar_programa.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcar_programa.lua") {
  programa = "maincpu",         -- con bancos: la CPU no lo ve entero
  regiones = { "audiocpu", "k052109", "k053246", "k053260" },
}
