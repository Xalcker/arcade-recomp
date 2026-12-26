-- La entrada de prueba de Double Dragon en MAME: la de la placa (placas/technos-ddragon/mame/entrada.lua) con el paseo de tools/ddragonrun.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
return dofile(aqui .. "../../../placas/technos-ddragon/mame/entrada.lua") {
  golpes = { 0x10, 0x40, 0x60, 0x10, 0x60 }, cada = 10, sube = 150, baja = 180, llano = 210, atras = 240 }
