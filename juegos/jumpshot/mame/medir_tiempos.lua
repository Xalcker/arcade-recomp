-- Los ciclos del Z80 de Jump Shot en MAME: placas/namco-pacman/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/medir_tiempos.lua")(dofile(aqui .. "irq.lua"), dofile(aqui .. "entrada.lua"))
