-- Los ciclos del Z80 de Pengo en MAME: cada IRQ y cada toque al perro guardián, con la entrada de prueba de entrada.lua. Las
-- opciones, en placas/comun/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/medir_tiempos.lua") {
  reloj = 3072000,
  rutina = 0x38,
  perro = 0x9070,
  entrada = dofile(aqui .. "entrada.lua"),
}
