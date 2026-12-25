-- Los ciclos del 68000 de Snow Bros en MAME: cada IRQ y cada toque al perro guardián, con la entrada de prueba de entrada.lua. Las
-- opciones, en placas/comun/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/medir_tiempos.lua") {
  reloj = 8000000,
  niveles = { 2, 3, 4 },
  perro = 0x200000,
  entrada = dofile(aqui .. "entrada.lua"),
}
