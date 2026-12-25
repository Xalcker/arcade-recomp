-- Fuerza en MAME las 36 combinaciones de atenuado y sombra que prueba `ssrun --variantes` y guarda una captura al
-- final de cada una (cuadros 1509, 1519, ... 1859). La entrada es la de captura.lua, así que hasta el cuadro 1500 la
-- partida es la misma que la de ssrun y la comparación con `comparar.py` es válida.
--
-- Qué se fuerza, de 10 en 10 cuadros desde el 1500 (índice i = 0..35; la tabla es la de `variante` en
-- placas/konami-tmnt2/tools/kt2run.c):
--   registro 5 del K053251 (enable): {0x3E, 0x2E, 0x3D}[i % 3 + 1]
--   atenuación 0x1C0300 bits 4-6:    {0, 3, 7}[(i // 3) % 3 + 1]
--   0x1C0200 bits 3-4 (dim_c):       {0x00, 0x10}[(i // 9) % 2 + 1]
--   bit de sombra (0x80 de la palabra 6) en todos los sprites si (i // 18) % 2 == 1
-- Los taps de escritura corrigen lo que el juego escribe; además se escriben 0x1C0300, 0x1C0200 (con el último valor del
-- juego en los bits del EEPROM) y el registro 5 en cada cuadro
-- por si el juego no los reescribe (hace falta: el juego deja 0x1C0200 con dim_c = 0x10 y no lo vuelve a escribir).
-- Los manejadores de los taps van en una variable global: si Lua los recoge, MAME los quita sin avisar.
local ports = manager.machine.ioport.ports
local function campo(puerto, mascara)
  for _, f in pairs(ports[puerto].fields) do
    if f.mask == mascara then return f end
  end
end
local moneda = campo(":COINS", 0x01)
local p1 = {}
for b = 0, 5 do p1[b] = campo(":P1", 1 << b) end

local pantalla = manager.machine.screens[":screen"]
local cpu = manager.machine.devices[":maincpu"].spaces["program"]

local EN = { 0x3E, 0x2E, 0x3D }
local DV = { 0, 3, 7 }
local DC = { 0x00, 0x10 }
local forzado = nil    -- nil o {en=, dv=, dc=, sombra=} para el cuadro que está por empezar
local ult200 = 0x00     -- último valor que escribió el juego en 0x1C0200 (sin los bits 3-4)

local function variante(cuadro)
  local i = (cuadro - 1500) // 10
  if cuadro < 1500 or i >= 36 then return nil end
  return { en = EN[i % 3 + 1], dv = DV[(i // 3) % 3 + 1], dc = DC[(i // 9) % 2 + 1], sombra = ((i // 18) % 2) == 1 }
end

TAPS_VARIANTES = {}
local function tap(ini, fin, nombre, f)
  TAPS_VARIANTES[#TAPS_VARIANTES + 1] = cpu:install_write_tap(ini, fin, nombre, f)
end
tap(0x1C0300, 0x1C0301, "dim_v", function(offset, data, mask)
  if forzado then return (data & ~0x0070) | (forzado.dv << 4) end
  return data
end)
tap(0x1C0200, 0x1C0201, "dim_c", function(offset, data, mask)
  ult200 = data & 0x00E7   -- lo que escribió el juego salvo los bits de atenuación (el EEPROM está en los bits 0-2)
  if forzado then return (data & ~0x0018) | forzado.dc end
  return data
end)
tap(0x5C070A, 0x5C070B, "k251_r5", function(offset, data, mask)
  if forzado then return (data & ~0x00FF) | forzado.en end
  return data
end)
tap(0x180000, 0x183FFF, "sprites", function(offset, data, mask)
  if forzado and forzado.sombra and ((offset - 0x180000) & 0x7E) == 0x18 then return data | 0x0080 end
  return data
end)

local function paso()
  local k = pantalla:frame_number()
  moneda:set_value((k % 500 >= 100 and k % 500 < 103) and 1 or 0)
  local m = 1 << (((k // 40) * 7 + 1) % 8)
  local pulsado = (k % 40 < 8)
  if k >= 800 and k < 810 then m = 0x10; pulsado = true end
  for b = 0, 5 do p1[b]:set_value((pulsado and (m & (1 << b)) ~= 0) and 1 or 0) end

  if k >= 1509 and (k + 1) % 10 == 0 and k <= 1859 then
    manager.machine.video:snapshot()
  end
  forzado = variante(k + 1)
  if forzado then
    cpu:write_u16(0x1C0200, ult200 | forzado.dc)   -- el juego no reescribe 0x1C0200 cada cuadro; se repite su último valor con los bits de atenuación forzados
    cpu:write_u16(0x1C0300, forzado.dv << 4)
    cpu:write_u16(0x5C070A, forzado.en)
  end
  if k >= 1860 then
    print("fin")
    manager.machine:exit()
  end
end

emu.register_frame_done(function()
  local ok, e = pcall(paso)
  if not ok then print("ERROR", e) end
  io.stdout:flush()
end)
