-- El volcado por cuadro en MAME, para compararlo con `mijuegorun --dump-frames`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de src/mijuego_oraculo.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcado_cuadros.lua") {
  juego = "mijuego",
  @IRQ_VOLCADO@
  cpus = { @CPUS_LUA@ },
  regiones = {
    { "ram", "main", @RAM_BASE@, @RAM_TAM@ },
    { "ram_sin_pila", "main", @RAM_BASE@, @RAM_SIN_PILA@ },
  },
  observa = {
    { "R", "main", @PUERTOS@, @PUERTOS@ + 9, primeras = 64 },         -- los puertos: el estado inicial
  },
  entrada = dofile(aqui .. "entrada.lua"),
}
