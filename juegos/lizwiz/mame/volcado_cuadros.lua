-- El volcado por cuadro de Lizard Wizard en MAME, para compararlo con `lizwizrun --dump-frames`: placas/namco-pacman/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcado_cuadros.lua")("lizwiz", dofile(aqui .. "irq.lua"), dofile(aqui .. "entrada.lua"))
