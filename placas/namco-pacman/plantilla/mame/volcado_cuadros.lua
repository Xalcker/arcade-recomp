-- El volcado por cuadro de @TITULO@ en MAME, para compararlo con `mijuegorun --dump-frames`: placas/namco-pacman/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcado_cuadros.lua")("mijuego", dofile(aqui .. "irq.lua"), dofile(aqui .. "entrada.lua"))
