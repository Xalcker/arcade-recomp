-- Los ciclos de la CPU principal de The Simpsons en MAME: cada IRQ, cada FIRQ y cada toque al perro guardián, con la entrada de prueba
-- de entrada.lua. Las opciones, en placas/comun/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/medir_tiempos.lua") {
  reloj = 3000000,
  vectores = { { 1, 0xFFF8 }, { 2, 0xFFF6 } },
  perro = 0x1FCA,
  perro_lee = true,
  entrada = dofile(aqui .. "entrada.lua"),
}
