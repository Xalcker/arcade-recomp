-- La entrada de prueba de CPS1 en MAME, con las mismas reglas que `<juego>run` (entrada, entrada_pelear y entrada_avanzar
-- en tools/cps1run.c). La cargan volcado_cuadros.lua y captura.lua.
--
--   MAME_ENTRADA      ficha (por defecto: la de la ficha, P1 sola), pelear (la regla de `<juego>run --pelear`) o avanzar
--                     (la de `<juego>run --avanzar`, en avanzar.lua)
--   MAME_JUGADORES    N jugadores, con pelear o avanzar (1; el segundo entra con su moneda y su Start)
--   MAME_SEMILLA      la semilla (1)
--   MAME_SIN_ENTRADA  1 = no tocar las entradas (0)
--
-- Devuelve { poner = función(k) o nil, texto = lo que dice la cabecera del volcado }. poner(k) se llama al terminar el
-- fotograma k de vídeo, y el juego lo ve desde el vblank siguiente.
local modo = os.getenv("MAME_ENTRADA") or "ficha"
assert(modo == "ficha" or modo == "pelear" or modo == "avanzar", "MAME_ENTRADA: ficha, pelear o avanzar")
local n_jug = tonumber(os.getenv("MAME_JUGADORES") or "1")
assert(n_jug == 1 or n_jug == 2, "MAME_JUGADORES va de 1 a 2")
assert(n_jug == 1 or modo ~= "ficha", "MAME_JUGADORES necesita MAME_ENTRADA=pelear o avanzar")
local semilla = tonumber(os.getenv("MAME_SEMILLA") or "1")
if (os.getenv("MAME_SIN_ENTRADA") or "0") == "1" then
  return { texto = "ninguna" }
end

-- Los campos de entrada por su nombre en MAME (el CPS Changer tiene Select en vez de monedas)
local campos = {}
for _, tag in ipairs({ ":IN0", ":IN1", ":IN2", ":IN3" }) do
  local puerto = manager.machine.ioport.ports[tag]
  if puerto then
    for nombre, c in pairs(puerto.fields) do campos[nombre] = c end
  end
end
local function campo(...)
  for _, n in ipairs({ ... }) do
    if campos[n] then return campos[n] end
  end
  error("no hay campo " .. table.concat({ ... }, " / "))
end
-- Los juegos de tres botones no tienen los de 4 a 6: las reglas los eligen igual y ahí no pulsan nada
local function opcional(...)
  for _, n in ipairs({ ... }) do
    if campos[n] then return campos[n] end
  end
  return { set_value = function() end }
end

if modo == "avanzar" then
  local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
  return { poner = dofile(aqui .. "avanzar.lua")(campos), texto = "avanzar" }
end

-- Los diez controles de un jugador, en el orden de los bits de cps1.h: derecha, izquierda, abajo, arriba y botones 1 a 6
local function controles(j)
  local p = "P" .. j .. " "
  return { campo(p .. "Right"), campo(p .. "Left"), campo(p .. "Down"), campo(p .. "Up"),
           campo(p .. "Jab Punch", p .. "Button 1"), campo(p .. "Strong Punch", p .. "Button 2"),
           campo(p .. "Fierce Punch", p .. "Button 3"), opcional(p .. "Short Kick", p .. "Button 4"),
           opcional(p .. "Forward Kick", p .. "Button 5"), opcional(p .. "Roundhouse Kick", p .. "Button 6") }
end

local jugadores = {}
for j = 1, n_jug do
  jugadores[j] = {
    moneda = campo("Coin " .. j, "P" .. j .. " Select"),
    start = campo(j == 1 and "1 Player Start" or "2 Players Start"),
    teclas = controles(j),
  }
end

local function ficha(k)
  local p = jugadores[1]
  p.moneda:set_value((k % 500 >= 100 and k % 500 < 103) and 1 or 0)
  p.start:set_value((k % 500 >= 130 and k % 500 < 133) and 1 or 0)
  local elegida = (k % 40 < 8) and (((k // 40) * 7 + semilla) % 10) + 1 or 0
  for i, c in ipairs(p.teclas) do c:set_value(i == elegida and 1 or 0) end
end

local DER, IZQ, ARR, B1 = 1, 2, 4, 5
local GOLPES = { 5, 5, 6, 5, 7, 8, 5, 9, 10 }

local function pelear(k)
  local c = k % 500
  for n, p in ipairs(jugadores) do
    local j = n - 1
    local f, s = k + 41 * j + 7 * (semilla - 1), c - 10 * j
    local pulsada = {}
    p.moneda:set_value((c >= 100 and c < 103) and 1 or 0)
    p.start:set_value((s >= 130 and s < 133) and 1 or 0)
    if c >= 150 and c < 290 then        -- la selección de luchador: se mueve el cursor y no se pega
      if c >= 240 and c < 243 then pulsada[j == 1 and IZQ or DER] = true end
    else
      if f % 4 < 2 then pulsada[j == 1 and GOLPES[(f // 300) % 9 + 1] or B1] = true end
      if c < 133 or c >= 360 then
        if f % 120 < 30 then pulsada[j == 1 and IZQ or DER] = true end
        if f % 600 < 8 then pulsada[ARR] = true end
      end
    end
    for i, tecla in ipairs(p.teclas) do tecla:set_value(pulsada[i] and 1 or 0) end
  end
end

if modo == "pelear" then
  return { poner = pelear, texto = "pelear, " .. n_jug .. " jugador(es), semilla " .. semilla }
end
return { poner = ficha,
         texto = "moneda 1 en los fotogramas 100-102 de cada 500, Start 1 en los 130-132 y P1 con la regla de la ficha" }
