-- Los ciclos del Z80 de la placa de Pac-Man en MAME: cada IRQ y cada toque al perro guardián, con la entrada de prueba. Es una función de
-- dónde está la rutina de la IRQ (el irq.lua del juego) y de su entrada. Las opciones, en placas/comun/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
return function(irq, entrada)
  dofile(aqui .. "../../comun/mame/medir_tiempos.lua") {
    reloj = 3072000,
    vector = irq.vector, rutina = irq.rutina,
    perro = { 0x50C0, 0xFFFE, 0xFFFF },   -- la primera IRQ llega antes de que Pac-Man ponga la pila: apila en el espejo del perro
    entrada = entrada,
  }
end
