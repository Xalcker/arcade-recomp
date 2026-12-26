-- El volcado por cuadro en MAME, para compararlo con `pengorun --dump-frames`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de src/pengo_oraculo.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcado_cuadros.lua") {
  juego = "pengo",
  rutina = 0x38,                -- POR COMPLETAR (G2): la misma que en medir_tiempos.lua, y las regiones de src/pengo_oraculo.c
  cpus = { main = ":maincpu" },
  regiones = {
    { "ram", "main", 0x8000, 0x1000 },
    { "ram_sin_pila", "main", 0x8000, 0xE00 },
  },
  observa = {
    { "R", "main", 0xA000, 0xA000 + 9, primeras = 64 },         -- los puertos: el estado inicial
  },
  entrada = dofile(aqui .. "entrada.lua"),
}
