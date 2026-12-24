-- La entrada de prueba de snowbros en MAME, con las mismas reglas que `snowbrosrun` (entrada y entrada_avanzar en
-- tools/snowbrosrun.c). La cargan volcado_cuadros.lua y captura.lua.
--
--   MAME_ENTRADA      ficha (por defecto: la de la ficha, P1 sola) o avanzar (la de `snowbrosrun --avanzar`)
--   MAME_JUGADORES    N jugadores, con avanzar (1; el segundo entra con su moneda y su Start)
--   MAME_SEMILLA      la semilla (1)
--   MAME_SIN_ENTRADA  1 = no tocar las entradas (0)
--   MAME_DSW1, MAME_DSW2   los interruptores, en hexadecimal (por omisión, los de fábrica)
--
-- Devuelve { poner = función(k) o nil, texto = lo que dice la cabecera del volcado }. poner(k) se llama al terminar el
-- fotograma k - 1 de vídeo, y el juego lo ve en el fotograma k.
local modo = os.getenv("MAME_ENTRADA") or "ficha"
assert(modo == "ficha" or modo == "avanzar", "MAME_ENTRADA: ficha o avanzar")
local n_jug = tonumber(os.getenv("MAME_JUGADORES") or "1")
assert(n_jug == 1 or n_jug == 2, "MAME_JUGADORES va de 1 a 2")
assert(n_jug == 1 or modo ~= "ficha", "MAME_JUGADORES necesita MAME_ENTRADA=avanzar")
local semilla = tonumber(os.getenv("MAME_SEMILLA") or "1")

local ports = manager.machine.ioport.ports
-- MAME_DSW1 y MAME_DSW2 (hexadecimal): los interruptores, como --dsw1 y --dsw2 de `snowbrosrun`
for _, n in ipairs({ "1", "2" }) do
  local v = os.getenv("MAME_DSW" .. n)
  if v then
    for _, f in pairs(ports[":DSW" .. n].fields) do
      if f.mask <= 0xFF then f.user_value = assert(tonumber(v, 16)) & f.mask end
    end
  end
end
if (os.getenv("MAME_SIN_ENTRADA") or "0") == "1" then
  return { texto = "ninguna" }
end

local function campo(puerto, mascara)
  for _, f in pairs(ports[puerto].fields) do
    if f.mask == mascara then return f end
  end
end

-- Los controles de un jugador, en el orden de los bits: arriba, abajo, izquierda, derecha, B1, B2 y B3 (bits 8-14 de su DSW)
local jugadores = {}
for j = 1, n_jug do
  local mando = {}
  for b = 0, 6 do mando[b] = campo(j == 1 and ":DSW1" or ":DSW2", 0x100 << b) end
  jugadores[j] = { mando = mando, moneda = campo(":SYSTEM", j == 1 and 0x0400 or 0x0800),
                   start = campo(":SYSTEM", j == 1 and 0x0100 or 0x0200) }
end

local function ficha(k)
  local jug = jugadores[1]
  jug.moneda:set_value((k % 500 >= 300 and k % 500 < 303) and 1 or 0)
  jug.start:set_value((k % 500 >= 330 and k % 500 < 333) and 1 or 0)
  local b = ((k // 40) * 7 + semilla) % 8
  for i = 0, 6 do jug.mando[i]:set_value((k % 40 < 8 and i == b) and 1 or 0) end
end

local function avanzar(k)
  for j, jug in ipairs(jugadores) do
    local f, h = k % 500, k + semilla * 17 + (j - 1) * 53
    jug.moneda:set_value((f >= 300 + 12 * (j - 1) and f < 303 + 12 * (j - 1)) and 1 or 0)
    jug.start:set_value((f >= 330 + 12 * (j - 1) and f < 333 + 12 * (j - 1)) and 1 or 0)
    local izquierda = (h // 90) % 2 == 1
    local pulsado = { [0] = false, false, izquierda, not izquierda, h % 8 < 4, h % 48 < 6, false }
    for i = 0, 6 do jug.mando[i]:set_value(pulsado[i] and 1 or 0) end
  end
end

if modo == "avanzar" then
  return { poner = avanzar, texto = "avanzar, " .. n_jug .. " jugadores" }
end
return { poner = ficha,
         texto = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha" }
