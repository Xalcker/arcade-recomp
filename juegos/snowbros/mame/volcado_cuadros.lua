-- El volcado por cuadro de Snow Bros en MAME, para compararlo con `snowbrosrun --dump-frames`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de src/snowbros_oraculo.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcado_cuadros.lua") {
  juego = "snowbros",
  irq = 4,                                      -- línea 32 del cuadro
  cpus = { main = ":maincpu", audio = ":soundcpu" },
  regiones = {
    { "ram", "main", 0x100000, 0x4000 },
    { "pal", "main", 0x600000, 0x200 },
    { "spr", "main", 0x700000, 0x2000 },
    { "zram", "audio", 0x8000, 0x800 },
    { "ram_sin_pila", "main", 0x100000, 0x3E00 },
  },
  observa = {
    { "W", "main", 0x300000, 0x300001 },        -- el latch
    { "W", "main", 0x400000, 0x400001 },        -- el volteo
    { "W", "main", 0x800000, 0xA00001 },        -- los tres reconocimientos de IRQ
    { "W", "audio", 0x02, 0x04, espacio = "io" },       -- el YM3812 y el latch
    { "R", "main", 0x300000, 0x300001 },
    { "R", "main", 0x500000, 0x500005, primeras = 64 }, -- los puertos: el estado inicial
  },
  entrada = dofile(aqui .. "entrada.lua"),
}
