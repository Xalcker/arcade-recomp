-- El volcado por cuadro de la placa de Pac-Man en MAME, para compararlo con `<id>run --dump-frames`. Es una función del id del juego, de dónde
-- está la rutina de la IRQ (su irq.lua) y de su entrada de prueba. Las opciones y un ejemplo, en placas/comun/mame/volcado_cuadros.lua.
-- Regiones y sucesos son los de src/pac_oraculo.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
return function(juego, irq, entrada)
  dofile(aqui .. "../../comun/mame/volcado_cuadros.lua") {
    juego = juego,
    vector = irq.vector, rutina = irq.rutina,
    cpus = { main = ":maincpu" },
    regiones = {
      { "video", "main", 0x4000, 0x400 },
      { "color", "main", 0x4400, 0x400 },
      { "ram", "main", 0x4C00, 0x400 },
      { "ram_sin_pila", "main", 0x4C00, 0x300 },
    },
    observa = {
      { "W", "main", 0x5000, 0x5007 },            -- el latch
      { "W", "main", 0x5040, 0x50AF },            -- el sonido y la posición de los sprites, estén donde estén
      { "W", "main", 0x50C0, 0x50C0 },            -- el perro guardián
      { "R", "main", 0x5000, 0x50FF, primeras = 64 },     -- los puertos: el estado inicial
    },
    entrada = entrada,
  }
end
