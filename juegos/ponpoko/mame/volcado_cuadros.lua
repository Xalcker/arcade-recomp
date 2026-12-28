-- El volcado por cuadro de Ponpoko en MAME, para compararlo con `ponpokorun --dump-frames`: placas/namco-pacman/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcado_cuadros.lua")("ponpoko", dofile(aqui .. "irq.lua"), dofile(aqui .. "entrada.lua"))
