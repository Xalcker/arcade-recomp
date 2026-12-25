-- El volcado por cuadro de X-Men en MAME, para compararlo con `xmenrun --dump-frames`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcado_cuadros.lua. La EEPROM tiene que salir de fábrica: usa una carpeta de NVRAM vacía (-nvram_directory).
-- Regiones y sucesos son los de src/xmen_oraculo.c.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/volcado_cuadros.lua") {
  juego = "xmen",
  irq = 3,                                      -- el inicio del vblank
  regiones = {
    { "ram", "main", 0x110000, 0x4000 },
    { "ram2", "main", 0x101000, 0x1000 },
    { "pal", "main", 0x104000, 0x1000 },
    { "zram", "audio", 0xC000, 0x2000, al_vblank = true },      -- la misma marca que usa el recompilador
    { "ram_sin_pila", "main", 0x110000, 0x3D00 },
  },
  observa = {
    { "W", "main", 0x108000, 0x108001 },        -- control
    { "W", "main", 0x108020, 0x108027 },        -- K053246
    { "W", "main", 0x108040, 0x10804F },        -- sonido
    { "W", "main", 0x108060, 0x10807F },        -- K053251
    { "W", "main", 0x18FA00, 0x18FA01, carriles = 0x00FF },     -- la IRQ del K052109
    { "R", "main", 0x108050, 0x108055 },        -- el latch del Z80
    { "R", "main", 0x10A000, 0x10A005, primeras = 64 },         -- los puertos: el estado inicial
    { "R", "main", 0x10A00C, 0x10A00D },        -- la ROM de sprites
    { "W", "audio", 0xE000, 0xE22F },           -- K054539
    { "W", "audio", 0xE800, 0xEC01 },           -- YM2151
    { "W", "audio", 0xF000, 0xF000 },           -- el latch para el 68000
    { "W", "audio", 0xF800, 0xF800 },           -- el banco
  },
  entrada = dofile(aqui .. "entrada.lua"),
}
