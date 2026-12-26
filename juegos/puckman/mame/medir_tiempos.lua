-- Los ciclos del Z80 de Pac-Man en MAME: cada IRQ y cada toque al perro guardián, con la entrada de prueba de entrada.lua. Las
-- opciones, en placas/comun/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local irq = dofile(aqui .. "irq.lua")
dofile(aqui .. "../../../placas/comun/mame/medir_tiempos.lua") {
  reloj = 3072000,
  vector = irq.vector, rutina = irq.rutina,
  perro = { 0x50C0, 0xFFFE, 0xFFFF },   -- la primera IRQ llega antes de que el juego ponga la pila: apila en el espejo del perro
  entrada = dofile(aqui .. "entrada.lua"),
}
