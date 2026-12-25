-- El volcado por cuadro de The Simpsons en MAME, para compararlo con `simpsons-cli --dump-frames`. Las opciones, en
-- placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de machine_dump_open (src/machine/simpsons.c).
--
--   MAME_CHIPS      1 = anota también las escrituras del Z80 al YM2151 y al K053260, como --dump-chips (0)
--   MAME_PRIMERAS   cuántas lecturas de 0x1F81 y de 0x1FCA se anotan, como --dump-reads (128)
--
-- No toca las entradas: se comparan el arranque y la demostración. El juego no siempre tiene la IRQ activada (el K052109 la habilita
-- con el bit 2 de 0x1D00); los fotogramas sin IRQ no cuentan como cuadros.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local primeras = tonumber(os.getenv("MAME_PRIMERAS") or "128")
local observa = {
  { "W", "main", 0x1FC6, 0x1FC7 },              -- el código y el parámetro del sonido, en el K053260
  { "R", "main", 0x1FC4, 0x1FC4 },              -- pide la IRQ del Z80
  { "R", "main", 0x1F81, 0x1F81, primeras = primeras },     -- servicio y EEPROM: el estado inicial
  { "R", "main", 0x1FCA, 0x1FCA, primeras = primeras },     -- el perro guardián
}
if os.getenv("MAME_CHIPS") == "1" then
  observa[5] = { "W", "audio", 0xF800, 0xF801 }         -- YM2151
  observa[6] = { "W", "audio", 0xFC00, 0xFC2F }         -- K053260
end

dofile(aqui .. "../../../placas/comun/mame/volcado_cuadros.lua") {
  juego = "simpsons",
  vector = 0xFFF8,                              -- la IRQ del 053248
  hash = "fnv1a32",
  regiones = {
    { "ram", "main", 0x4000, 0x2000 },
    { "zram", "audio", 0xF000, 0x800 },
    { "ram_sin_pila", "main", 0x4000, 0x1DB0 },
  },
  nota = "ram_sin_pila deja fuera 5db0-5fff: los marcos de pila de la IRQ dependen del punto exacto donde llega",
  observa = observa,
}
