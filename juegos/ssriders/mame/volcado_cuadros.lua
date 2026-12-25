-- El volcado por cuadro de Sunset Riders en MAME, para compararlo con `ssrun --dump-frames`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de src/kt2_formato.c y placas/konami-tmnt2/src/kt2_oraculo.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcado_cuadros.lua") {
  juego = "ssriders",
  irq = 4,                                      -- la del K052109
  regiones = {
    { "ram", "main", 0x104000, 0x4000 },
    { "spr", "main", 0x180000, 0x4000 },
    { "pal", "main", 0x140000, 0x1000 },
    -- MAME solo avanza el Z80 hasta el límite de cada franja de tiempo, y el vblank, que levanta la IRQ, es uno de esos límites:
    -- esta es su RAM a la hora del vblank, el mismo instante en que `ssrun` toma la suya
    { "zram", "audio", 0xF000, 0x800 },
    { "ram_baja_sin_pila", "main", 0x104000, 0xA00 },
    { "ram_alta_sin_pila", "main", 0x104E00, 0x3200 },
  },
  nota = "las pilas (USP 104c00 y SSP 104e00, 200 bytes cada una) quedan fuera de las dos regiones *_sin_pila: "
    .. "dependen del punto exacto donde llega la IRQ",
  observa = {
    { "W", "main", 0x5C0600, 0x5C0605 },        -- el latch del K053260 y la IRQ del Z80
    { "W", "audio", 0xF800, 0xF801 },           -- YM2151
    { "W", "audio", 0xFA00, 0xFA2F },           -- K053260
    { "W", "audio", 0xFC00, 0xFC00 },           -- arma el NMI
  },
  entrada = dofile(aqui .. "entrada.lua"),
}
