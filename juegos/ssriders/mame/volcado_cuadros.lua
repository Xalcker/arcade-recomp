-- El volcado por cuadro de Sunset Riders en MAME, para compararlo con `ssridersrun --dump-frames`: placas/konami-tmnt2/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/konami-tmnt2/mame/volcado_cuadros.lua")("ssriders", dofile(aqui .. "entrada.lua"))
