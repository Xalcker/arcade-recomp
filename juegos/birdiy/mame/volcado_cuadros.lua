-- El volcado por cuadro de Birdiy en MAME, para compararlo con `birdiyrun --dump-frames`: placas/namco-pacman/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcado_cuadros.lua")("birdiy", dofile(aqui .. "irq.lua"), dofile(aqui .. "entrada.lua"))
