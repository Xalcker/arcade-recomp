-- El volcado por cuadro de TMNT2 en MAME, para compararlo con `tmnt2run --dump-frames`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de src/kt2_formato.c y placas/konami-tmnt2/src/kt2_oraculo.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcado_cuadros.lua") {
  juego = "tmnt2",
  irq = 4,                                      -- la del K052109
  regiones = {
    { "ram", "main", 0x104000, 0x4000 },
    { "spr", "main", 0x180000, 0x4000 },
    { "pal", "main", 0x140000, 0x1000 },
    { "zram", "audio", 0xF000, 0x800 },
    -- Las pilas y los registros que guarda el manejador se midieron volcando la RAM entera en cada IRQ (MAME_BINARIOS=1) en MAME y
    -- en tmnt2run y viendo qué bytes difieren (ver la ficha, «Regiones del oráculo»)
    { "ram_baja_sin_pila", "main", 0x104000, 0x440 },
    { "ram_media_sin_pila", "main", 0x10447C, 0x284 },
    { "ram_alta_sin_pila", "main", 0x104B00, 0x3500 },
  },
  nota = "las pilas (USP 104900 y SSP 104b00, 200 bytes cada una) y los registros que guarda el manejador de la IRQ "
    .. "(104440-10447b) quedan fuera de las tres regiones *_sin_pila: dependen del punto exacto donde llega la IRQ",
  observa = {
    { "W", "main", 0x5C0600, 0x5C0605 },        -- el K053260 y la IRQ del Z80
    { "W", "main", 0x1C0200, 0x1C0201 },        -- la EEPROM y el control de vídeo
    { "W", "main", 0x1C0300, 0x1C0301 },        -- las monedas y el control
    { "W", "audio", 0xF800, 0xF801 },           -- YM2151
    { "W", "audio", 0xFA00, 0xFA2F },           -- K053260
    { "W", "audio", 0xFC00, 0xFC00 },           -- arma el NMI
    { "R", "main", 0x1C0100, 0x1C0103, primeras = 64 }, -- las monedas y la EEPROM: el estado inicial
  },
  entrada = dofile(aqui .. "entrada.lua"),
}
