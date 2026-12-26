-- Los ciclos de la CPU principal de Double Dragon II en MAME: placas/technos-ddragon/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/technos-ddragon/mame/medir_tiempos.lua")(dofile(aqui .. "entrada.lua"))
