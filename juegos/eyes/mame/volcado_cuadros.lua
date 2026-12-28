-- El volcado por cuadro de Eyes en MAME, para compararlo con `eyesrun --dump-frames`: placas/namco-pacman/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcado_cuadros.lua")("eyes", dofile(aqui .. "irq.lua"), dofile(aqui .. "entrada.lua"))
