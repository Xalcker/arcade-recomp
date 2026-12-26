-- El volcado por cuadro de Pac-Man en MAME, para compararlo con `puckmanrun --dump-frames`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de src/puckman_oraculo.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local irq = dofile(aqui .. "irq.lua")
dofile(aqui .. "../../../placas/comun/mame/volcado_cuadros.lua") {
  juego = "puckman",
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
    { "W", "main", 0x5040, 0x506F },            -- el sonido y la posición de los sprites
    { "W", "main", 0x50C0, 0x50C0 },            -- el perro guardián
    { "R", "main", 0x5000, 0x50FF, primeras = 64 },     -- los puertos: el estado inicial
  },
  entrada = dofile(aqui .. "entrada.lua"),
}
