-- Lo que MAME ve del programa de TMNT2, para compararlo con `tmnt2run --comprobar --volcar`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcar_programa.lua. Para MAME_LECTURAS, nada de la E/S ni de los chips: 0x1C0000-0x1C08FF, 0x5A0000-0x5C07FF
-- ni 0x600000-0x603FFF.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcar_programa.lua") {
  programa = { 0x000000, 0x0FFFFF },
}
