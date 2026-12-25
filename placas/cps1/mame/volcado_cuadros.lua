-- El volcado por cuadro de un juego de CPS1 en MAME, para compararlo con `<juego>run --dump-frames`. Las opciones y un ejemplo, en
-- placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de src/cps1_oraculo.c.
--
--   MAME_JUEGO   el juego de este repo. Obligatorio con un clon; por defecto, el set
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""

-- La RAM de trabajo sin la pila de supervisor: lo que guarda depende del punto exacto donde llega la IRQ. Se dejan fuera los 0x100
-- bytes que quedan bajo el SSP inicial, con la misma regla que tramos_sin_pila (src/cps1_oraculo.c)
local RAM, FIN = 0xFF0000, 0x1000000
local cima = manager.machine.devices[":maincpu"].spaces["program"]:read_u32(0) & 0xFFFFFF
if cima == 0 then cima = FIN end
local en_la_ram = cima >= RAM + 0x100 and cima <= FIN

local regiones = {
  { "ram", "main", RAM, 0x10000 },
  { "video", "main", 0x900000, 0x30000 },
  -- MAME junta las dos CPU en el reconocimiento de la IRQ, y la RAM del Z80 se ve como estaba en ese instante
  { "zram", "audio", 0xD000, 0x800 },
  { "ram_baja_sin_pila", "main", RAM, en_la_ram and cima - 0x100 - RAM or 0x10000 },
}
if en_la_ram and cima < FIN then regiones[5] = { "ram_alta_sin_pila", "main", cima, FIN - cima } end

dofile(aqui .. "../../comun/mame/volcado_cuadros.lua") {
  juego = os.getenv("MAME_JUEGO") or emu.romname(),
  irq = 2,                                      -- la del vblank
  regiones = regiones,
  observa = {
    { "W", "main", 0x800000, 0x8001FF },        -- la E/S
    { "R", "main", 0x800000, 0x8001FF, primeras = 256 },
    { "W", "audio", 0xF000, 0xF00F },           -- el YM2151, el OKI, el banco y el pin 7
  },
  entrada = dofile(aqui .. "entrada.lua"),
}
