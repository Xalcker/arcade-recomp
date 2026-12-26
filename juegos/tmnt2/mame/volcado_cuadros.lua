-- El volcado por cuadro de TMNT2 en MAME, para compararlo con `tmnt2run --dump-frames`: placas/konami-tmnt2/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/konami-tmnt2/mame/volcado_cuadros.lua")("tmnt2", dofile(aqui .. "entrada.lua"))
