-- TMNT2 (G4): mide en MAME cuándo escribe el 68000 en lo que dibuja la imagen (la paleta 0x140000, el K053244 0x5A0000, el K053251
-- 0x5C0700, el chip de tiles K052109 0x600000 y los registros 0x1C0200 y 0x1C0300), para compararlo con `tmnt2run --medir-escrituras`
-- y ver si el dibujo del arranque (la autoprueba de ROM y RAM, antes de que el juego habilite la IRQ) va a la misma hora que en MAME.
-- Escribe una línea `n ciclo pc dirección dato carriles` por escritura (el ciclo es el tiempo de la máquina en ciclos del 68000, a
-- 16 MHz; ver la nota de medir_watchdog.lua sobre el tiempo de la instrucción) y, en `ARCHIVO.fotogramas`, una línea
-- `fotograma n ciclo` al terminar cada fotograma (n = escrituras hasta entonces). Sale tras MAME_ESCRITURAS escrituras.
--
--   MAME_MEDIDA       archivo de salida (por omisión, medida_escrituras.txt)
--   MAME_ESCRITURAS   escrituras tras las que MAME sale (150000)
-- No toca las entradas: es una medida del arranque, antes de la primera moneda (`tmnt2run --sin-entrada`).
local maquina = manager.machine
local cpu_dev = maquina.devices[":maincpu"]
local cpu = cpu_dev.spaces["program"]
local pantalla = maquina.screens[":screen"]
local ruta = os.getenv("MAME_MEDIDA") or "medida_escrituras.txt"
local maximo = tonumber(os.getenv("MAME_ESCRITURAS") or "150000")
local f = assert(io.open(ruta, "wb"))
local ff = assert(io.open(ruta .. ".fotogramas", "wb"))
local n = 0
local function ciclos() return math.floor(maquina.time:as_double() * 16000000 + 0.5) end
local function anota(offset, data, mask)
  n = n + 1
  f:write(string.format("%d %d %06X %06X %04X %04X\n", n, ciclos(), cpu_dev.state["PC"].value, offset & 0xFFFFFE, data & 0xFFFF, mask & 0xFFFF))
  if n >= maximo then
    f:close()
    ff:close()
    maquina:exit()
  end
end
TAPS_MEDIDA = {}
for i, r in ipairs({ { 0x140000, 0x140FFF }, { 0x5A0000, 0x5A001F }, { 0x5C0700, 0x5C071F }, { 0x600000, 0x603FFF },
                     { 0x1C0200, 0x1C0201 }, { 0x1C0300, 0x1C0301 } }) do
  TAPS_MEDIDA[i] = cpu:install_write_tap(r[1], r[2], "video" .. i, anota)
end
emu.register_frame_done(function()
  ff:write(string.format("%d %d %d\n", pantalla:frame_number(), n, ciclos()))
end)
