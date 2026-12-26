-- La entrada de prueba de Double Dragon II en MAME: la de la placa (placas/technos-ddragon/mame/entrada.lua) con el paseo de tools/ddragon2run.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
return dofile(aqui .. "../../../placas/technos-ddragon/mame/entrada.lua") {
  golpes = { 0x10, 0x40 }, cada = 8, sube = 0, baja = 10, llano = 70, atras = 200 }
