-- El volcado por cuadro en MAME, para compararlo con `mijuegorun --dump-frames`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de src/mijuego_oraculo.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcado_cuadros.lua") {
  juego = "mijuego",
  irq = 4,                      -- POR COMPLETAR (G2): MIJUEGO_IRQ_CUADRO y las regiones de src/mijuego_oraculo.c
  cpus = { @CPUS_LUA@ },
  regiones = {
    { "ram", "main", @RAM_BASE@, 0x4000 },
    { "ram_sin_pila", "main", @RAM_BASE@, 0x3E00 },
  },
  observa = {
    { "R", "main", @PUERTOS@, @PUERTOS@ + 9, primeras = 64 },         -- los puertos: el estado inicial
  },
  entrada = dofile(aqui .. "entrada.lua"),
}
