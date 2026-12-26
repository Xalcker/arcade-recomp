-- La entrada de prueba de Double Dragon en MAME: la de la placa (placas/technos-ddragon/mame/entrada.lua) con los golpes de tools/ddragonrun.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
return dofile(aqui .. "../../../placas/technos-ddragon/mame/entrada.lua") { 0x10, 0x40, 0x60, 0x10, 0x60 }
