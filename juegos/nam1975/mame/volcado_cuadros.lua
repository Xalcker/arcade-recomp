-- El volcado por cuadro de NAM-1975 en MAME, para compararlo con `nam1975run --dump-frames`: placas/neogeo/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/neogeo/mame/volcado_cuadros.lua")("nam1975")
