-- El volcado por cuadro de Double Dragon II en MAME, para compararlo con `ddragon2run --dump-frames`: placas/technos-ddragon/mame/volcado_cuadros.lua.
-- Regiones y sucesos son también los de src/dd_juego.h (DD_OBSERVA y DD_OBSERVA_CONTROL) y src/ddragon2_sonido.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/technos-ddragon/mame/volcado_cuadros.lua")({
  juego = "ddragon2",
  ram = 0x1800, paleta = 0x3C00,
  regiones = {
    { "comun", "sub", 0xC000, 0x400 },
    { "ram_audio", "audio", 0x8000, 0x800 },
  },
  control = {
    { "W", "main", 0x3808, 0x380A },
    { "W", "main", 0x380B, 0x380B, primeras = 20000 },  -- soltar la NMI: lo repite mientras espera, unas 900 veces por cuadro
    { "W", "main", 0x380C, 0x380F },
  },
  observa = {
    { "W", "sub", 0xD000, 0xD000 },             -- suelta su NMI
    { "W", "sub", 0xE000, 0xE000 },             -- la IRQ de la principal
    { "W", "audio", 0x8800, 0x8801 },           -- el YM2151
    { "W", "audio", 0x9800, 0x9800 },           -- el MSM6295
  },
  entrada = dofile(aqui .. "entrada.lua"),
})
