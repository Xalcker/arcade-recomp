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

-- La placa QSound tiene otra memoria y otros chips para el Z80 (src/cps1_qsound.h)
local qsound = manager.machine.devices[":qsound"] ~= nil

local regiones = {
  { "ram", "main", RAM, 0x10000 },
  { "video", "main", 0x900000, 0x30000 },
}
-- MAME junta las dos CPU en el reconocimiento de la IRQ, y la RAM del Z80 se ve como estaba en ese instante
if qsound then
  regiones[#regiones + 1] = { "comun_1", "audio", 0xC000, 0x1000 }
  regiones[#regiones + 1] = { "comun_2", "audio", 0xF000, 0x1000 }
else
  regiones[#regiones + 1] = { "zram", "audio", 0xD000, 0x800 }
end
regiones[#regiones + 1] = { "ram_baja_sin_pila", "main", RAM, en_la_ram and cima - 0x100 - RAM or 0x10000 }
if en_la_ram and cima < FIN then regiones[#regiones + 1] = { "ram_alta_sin_pila", "main", cima, FIN - cima } end

local observa = {
  { "W", "main", 0x800000, 0x8001FF },          -- la E/S
  { "R", "main", 0x800000, 0x8001FF, primeras = 256 },
}
if qsound then
  observa[3] = { "W", "main", 0xF1C004, 0xF1C007 }      -- las monedas 3 y 4 y la EEPROM
  observa[4] = { "W", "audio", 0xD000, 0xD003 }         -- el QSound y el banco
else
  observa[3] = { "W", "audio", 0xF000, 0xF00F }         -- el YM2151, el OKI, el banco y el pin 7
end

dofile(aqui .. "../../comun/mame/volcado_cuadros.lua") {
  juego = os.getenv("MAME_JUEGO") or emu.romname(),
  irq = 2,                                      -- la del vblank
  regiones = regiones,
  observa = observa,
  entrada = dofile(aqui .. "entrada.lua"),
}
