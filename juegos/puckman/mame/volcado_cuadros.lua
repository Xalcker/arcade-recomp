-- El volcado por cuadro de Pac-Man en MAME, para compararlo con `puckmanrun --dump-frames`: placas/namco-pacman/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcado_cuadros.lua")("puckman", dofile(aqui .. "irq.lua"), dofile(aqui .. "entrada.lua"))
