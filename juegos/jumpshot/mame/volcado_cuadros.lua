-- El volcado por cuadro de Jump Shot en MAME, para compararlo con `jumpshotrun --dump-frames`: placas/namco-pacman/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcado_cuadros.lua")("jumpshot", dofile(aqui .. "irq.lua"), dofile(aqui .. "entrada.lua"))
