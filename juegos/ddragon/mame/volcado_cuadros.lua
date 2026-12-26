-- El volcado por cuadro de Double Dragon en MAME, para compararlo con `ddragonrun --dump-frames`: placas/technos-ddragon/mame/volcado_cuadros.lua.
-- Regiones y sucesos son también los de src/dd_juego.h (DD_OBSERVA) y src/ddragon_sonido.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/technos-ddragon/mame/volcado_cuadros.lua")({
  juego = "ddragon",
  ram = 0x1000, paleta = 0x1000,
  regiones = {
    { "comun", "sub", 0x8000, 0x200 },
    { "ram_segunda", "sub", 0x0040, 0x100 },
    { "ram_audio", "audio", 0x0000, 0x1000 },
  },
  observa = {
    { "W", "sub", 0x0017, 0x0017 },             -- el puerto 6: la IRQ de la principal
    { "W", "audio", 0x2800, 0x2801 },           -- el YM2151
    { "W", "audio", 0x3800, 0x3807 },           -- los MSM5205
  },
  entrada = dofile(aqui .. "entrada.lua"),
})
