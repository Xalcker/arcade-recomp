-- Los ciclos del Z80 de la placa de Pac-Man en MAME: cada IRQ y cada toque al perro guardián, con la entrada de prueba. Es una función de
-- dónde está la rutina de la IRQ (el irq.lua del juego) y de su entrada. Las opciones, en placas/comun/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
-- El perro guardián, con dos de sus espejos: Birdiy lo toca al borrar de 0x50C0 a 0x50FF, y la primera IRQ llega antes de que Pac-Man y otros
-- pongan la pila, así que apila en lo alto de la memoria
local perro = {}
for i = 0, 0x3F do perro[2 * i + 1], perro[2 * i + 2] = 0x50C0 + i, 0xFFC0 + i end

return function(irq, entrada)
  dofile(aqui .. "../../comun/mame/medir_tiempos.lua") {
    reloj = 3072000,
    vector = irq.vector, rutina = irq.rutina,
    perro = perro,
    entrada = entrada,
  }
end
