-- El volcado por cuadro de Mr. TNT en MAME, para compararlo con `mrtntrun --dump-frames`: placas/namco-pacman/mame/volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcado_cuadros.lua")("mrtnt", dofile(aqui .. "irq.lua"), dofile(aqui .. "entrada.lua"))
