-- El volcado por cuadro de Pengo en MAME, para compararlo con `pengorun --dump-frames`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de src/pengo_oraculo.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcado_cuadros.lua") {
  juego = "pengo",
  rutina = 0x38,
  cpus = { main = ":maincpu" },
  regiones = {
    { "video", "main", 0x8000, 0x400 },
    { "color", "main", 0x8400, 0x400 },
    { "ram", "main", 0x8800, 0x800 },
    { "ram_sin_pila", "main", 0x8800, 0x700 },
  },
  observa = {
    { "W", "main", 0x9000, 0x902F },            -- el sonido y la posición de los sprites
    { "W", "main", 0x9040, 0x9047 },            -- el latch
    { "W", "main", 0x9070, 0x9070 },            -- el perro guardián
    { "R", "main", 0x9000, 0x90FF, primeras = 64 },     -- los puertos: el estado inicial
  },
  entrada = dofile(aqui .. "entrada.lua"),
}
