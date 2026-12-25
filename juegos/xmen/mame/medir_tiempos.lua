-- Los ciclos del 68000 de X-Men en MAME: cada IRQ y cada toque al perro guardián, con la entrada de prueba de entrada.lua. Las
-- opciones, en placas/comun/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/medir_tiempos.lua") {
  reloj = 16000000,
  niveles = { 3, 5 },
  perro = 0x10A000,
  entrada = dofile(aqui .. "entrada.lua"),
}
