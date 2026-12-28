-- El volcado por cuadro de Naughty Mouse en MAME, para compararlo con `nmouserun --dump-frames`: placas/namco-pacman/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcado_cuadros.lua")("nmouse", dofile(aqui .. "irq.lua"), dofile(aqui .. "entrada.lua"))
