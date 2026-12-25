-- La entrada de prueba de xmen en MAME, con las mismas reglas que `xmenrun` (ficha, avanzar y prueba en tools/xmenrun.c). La cargan
-- volcado_cuadros.lua y captura.lua.
--
--   MAME_SEMILLA      la semilla (1)
--   MAME_SIN_ENTRADA  1 = no tocar las entradas (0)
--   MAME_PRUEBA       1 = en vez de la partida, el interruptor de prueba puesto desde el arranque, derecha en los
--                     fotogramas 100-103 de cada 300 y B1 en los 200-203, como `xmenrun --prueba` (0)
--   MAME_ENTRADA      avanzar = la entrada de `xmenrun --avanzar`, para pasar el nivel
--   MAME_JUGADORES    cuántos juegan con MAME_ENTRADA=avanzar (1)
--
-- Devuelve { poner = función(k) o nil, texto = lo que dice la cabecera del volcado }. poner(k) se llama al terminar el
-- fotograma k - 1 de vídeo, y el juego lo ve en el fotograma k.
local semilla = tonumber(os.getenv("MAME_SEMILLA") or "1")

if (os.getenv("MAME_SIN_ENTRADA") or "0") == "1" then
  return { texto = "ninguna" }
end

local ports = manager.machine.ioport.ports
local function campo(puerto, mascara)
  for _, f in pairs(ports[puerto].fields) do
    if f.mask == mascara then return f end
  end
  error("no hay " .. puerto .. " " .. string.format("%04X", mascara))
end

-- P1: arriba, abajo, izquierda, derecha, B1, B2 y B3 son los bits 0-6 de P1_P3; la moneda 1, el 7
local mando = {}
for b = 0, 6 do mando[b] = campo(":P1_P3", 1 << b) end
local moneda, start = campo(":P1_P3", 0x80), campo(":EEPROM", 0x100)

if (os.getenv("MAME_PRUEBA") or "0") == "1" then
  local interruptor = campo(":EEPROM", 0x4000)
  interruptor:set_value(1)          -- ya puesto en el primer fotograma
  local function prueba(k)
    interruptor:set_value(1)
    mando[3]:set_value((k % 300 >= 100 and k % 300 < 104) and 1 or 0)
    mando[4]:set_value((k % 300 >= 200 and k % 300 < 204) and 1 or 0)
  end
  return { poner = prueba, texto = "modo de prueba: derecha en los fotogramas 100-103 de cada 300 y B1 en los 200-203" }
end

if os.getenv("MAME_ENTRADA") == "avanzar" then
  local jugadores = tonumber(os.getenv("MAME_JUGADORES") or "1")
  local jug = {}
  for j = 0, jugadores - 1 do
    local puerto = (j % 2 == 0) and ":P1_P3" or ":P2_P4"
    local desp = (j >= 2) and 8 or 0
    local b = {}
    for i = 0, 7 do b[i] = campo(puerto, (1 << i) << desp) end
    jug[j] = { mando = b, start = campo(":EEPROM", 0x100 << j) }
  end
  local function poner(k)
    for j = 0, jugadores - 1 do
      local t, f = k - 12 * j, (k + 30 * j) % 240
      local m = (f < 150 and 0x08) or (f < 180 and 0x09) or (f < 210 and 0x0A) or 0x04
      if k % 10 < 4 then m = m | 0x10 end
      if k % 90 < 4 then m = m | 0x20 end
      if k % 137 < 4 then m = m | 0x40 end
      if t >= 0 and t % 600 >= 300 and t % 600 < 303 then m = m | 0x80 end
      for i = 0, 7 do jug[j].mando[i]:set_value((m >> i) & 1) end
      jug[j].start:set_value((t >= 0 and t % 600 >= 330 and t % 600 < 333) and 1 or 0)
    end
  end
  return { poner = poner, texto = "avanzar con " .. jugadores .. " jugadores (xmenrun --avanzar)" }
end

local function ficha(k)
  moneda:set_value((k % 500 >= 300 and k % 500 < 303) and 1 or 0)
  start:set_value((k % 500 >= 330 and k % 500 < 333) and 1 or 0)
  local b = ((k // 40) * 7 + semilla) % 8
  for i = 0, 6 do mando[i]:set_value((k % 40 < 8 and i == b) and 1 or 0) end
end

return { poner = ficha,
         texto = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha" }
