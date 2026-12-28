-- El volcado por cuadro de Woodpecker en MAME, para compararlo con `woodpeckrun --dump-frames`: placas/namco-pacman/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcado_cuadros.lua")("woodpeck", dofile(aqui .. "irq.lua"), dofile(aqui .. "entrada.lua"))
