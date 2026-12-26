-- Los ciclos del 68000 de Sunset Riders en MAME: placas/konami-tmnt2/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/konami-tmnt2/mame/medir_tiempos.lua")(dofile(aqui .. "entrada.lua"))
