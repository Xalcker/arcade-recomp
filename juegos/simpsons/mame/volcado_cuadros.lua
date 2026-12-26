-- El volcado por cuadro de The Simpsons en MAME, para compararlo con `simpsonsrun --dump-frames`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcado_cuadros.lua. La EEPROM tiene que salir de fábrica: usa una carpeta de NVRAM vacía (-nvram_directory).
-- Regiones y sucesos son los de src/simpsons_oraculo.c.
--
-- El juego no siempre tiene la IRQ activada (el K052109 la habilita con el bit 2 de 0x1D00): los fotogramas sin IRQ no cuentan como
-- cuadros.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcado_cuadros.lua") {
  juego = "simpsons",
  vector = 0xFFF8,                              -- la IRQ
  regiones = {
    { "ram", "main", 0x4000, 0x2000 },
    { "zram", "audio", 0xF000, 0x800 },
    { "ram_sin_pila", "main", 0x4000, 0x1DB0 },
  },
  observa = {
    { "W", "main", 0x1FC0, 0x1FC2 },            -- las monedas, la EEPROM y la ventana de vídeo
    { "W", "main", 0x1FC6, 0x1FC7 },            -- el código y el parámetro del sonido, en el K053260
    { "R", "main", 0x1FC4, 0x1FC4 },            -- pide la IRQ del Z80
    { "R", "main", 0x1F80, 0x1F93, primeras = 64 },     -- los puertos: el estado inicial
    { "R", "main", 0x1FCA, 0x1FCA, primeras = 64 },     -- el perro guardián
    { "W", "audio", 0xF800, 0xF801 },           -- YM2151
    { "W", "audio", 0xFA00, 0xFA00 },           -- arma la NMI
    { "W", "audio", 0xFC00, 0xFC2F },           -- K053260
  },
  entrada = dofile(aqui .. "entrada.lua"),
}
