-- El volcado por cuadro de Pac-Man Plus en MAME, para compararlo con `pacplusrun --dump-frames`: placas/namco-pacman/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcado_cuadros.lua")("pacplus", dofile(aqui .. "irq.lua"), dofile(aqui .. "entrada.lua"))
