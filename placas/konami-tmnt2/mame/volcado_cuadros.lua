-- El volcado por cuadro de los juegos de la placa konami-tmnt2 en MAME, para compararlo con `<id>run --dump-frames`. Las opciones y un
-- ejemplo, en placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de placas/konami-tmnt2/src/kt2_oraculo.c. Lo llama el
-- guion de cada juego: (juego, su entrada.lua).
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
return function(juego, entrada)
  dofile(aqui .. "../../comun/mame/volcado_cuadros.lua") {
    juego = juego,
    irq = 4,                                      -- la del K052109
    regiones = {
      { "ram", "main", 0x104000, 0x4000 },
      { "spr", "main", 0x180000, 0x4000 },
      { "pal", "main", 0x140000, 0x1000 },
      { "zram", "audio", 0xF000, 0x800 },
    },
    observa = {
      { "W", "main", 0x5C0600, 0x5C0605 },        -- el K053260 y la IRQ del Z80
      { "W", "main", 0x1C0200, 0x1C0201 },        -- la EEPROM y el control de vídeo
      { "W", "main", 0x1C0300, 0x1C0301 },        -- las monedas y el control
      { "W", "audio", 0xF800, 0xF801 },           -- YM2151
      { "W", "audio", 0xFA00, 0xFA2F },           -- K053260
      { "W", "audio", 0xFC00, 0xFC00 },           -- arma el NMI
      { "R", "main", 0x1C0100, 0x1C0103, primeras = 64 },         -- las monedas y la EEPROM: el estado inicial
    },
    entrada = entrada,
  }
end
