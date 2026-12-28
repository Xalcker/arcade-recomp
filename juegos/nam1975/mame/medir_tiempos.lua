-- Los ciclos del 68000 de NAM-1975 en MAME: placas/neogeo/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/neogeo/mame/medir_tiempos.lua")(dofile(aqui .. "../../../placas/neogeo/mame/entrada.lua"))
