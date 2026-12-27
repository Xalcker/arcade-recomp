-- La entrada de prueba de CPS1 en MAME, con las mismas reglas que `<juego>run` (ficha, pelear y avanzar en tools/cps1run.c). Lo que
-- tienen todas (MAME_JUGADORES, MAME_SEMILLA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA   ficha (la de la ficha, P1 sola), pelear (la de `<juego>run --pelear`) o avanzar (la de --avanzar)
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../comun/mame/entrada.lua")

-- Los campos de entrada por su nombre en MAME (el CPS Changer tiene Select en vez de monedas)
local campos = {}
for _, tag in ipairs({ ":IN0", ":IN1", ":IN2", ":IN3" }) do
  local puerto = manager.machine.ioport.ports[tag]
  if puerto then
    for nombre, c in pairs(puerto.fields) do campos[nombre] = c end
  end
end
local function campo(a, b) return campos[a] or campos[b] end

-- Los diez controles de un jugador, en el orden de los bits de cps1.h: derecha, izquierda, abajo, arriba y botones 1 a 6. Los
-- juegos de tres botones no tienen los de 4 a 6: las reglas los eligen igual y ahí no pulsan nada
local DER, IZQ, ABA, ARR, B1, B2 = 1, 2, 4, 8, 0x10, 0x20
local BOTONES = { "Jab Punch", "Strong Punch", "Fierce Punch", "Short Kick", "Forward Kick", "Roundhouse Kick" }
local jugadores = {}
for j = 0, 3 do                         -- los que el set no tiene se quedan sin controles, y nadie los pide
  local p = "P" .. j + 1 .. " "
  local mando = { [0] = campos[p .. "Right"], campos[p .. "Left"], campos[p .. "Down"], campos[p .. "Up"] }
  for b, nombre in ipairs(BOTONES) do mando[3 + b] = campo(p .. nombre, p .. "Button " .. b) end
  jugadores[j] = { mando = mando, moneda = campo("Coin " .. j + 1, p .. "Select"),
                   start = campos[j == 0 and "1 Player Start" or j + 1 .. " Players Start"] }
end

local GOLPES = { [0] = B1, B1, B2, B1, 0x40, 0x80, B1, 0x100, 0x200 }

local function pelear(k)
  local c = k % 500
  for j = 0, E.jugadores - 1 do
    local jug, adelante, m = jugadores[j], j > 0 and IZQ or DER, 0
    local f, s = k + 41 * j + 7 * (E.semilla - 1), c - 10 * j
    if c >= 150 and c < 290 then        -- la selección de luchador: se mueve el cursor y no se pega
      if c >= 240 and c < 243 then m = adelante end
    else
      if f % 4 < 2 then m = j > 0 and GOLPES[(f // 300) % 9] or B1 end
      if c < 133 or c >= 360 then
        if f % 120 < 30 then m = m | adelante end
        if f % 600 < 8 then m = m | ARR end
      end
    end
    E.pon(jug.moneda, c >= 100 and c < 103)
    E.pon(jug.start, s >= 130 and s < 133)
    E.pulsar(jug.mando, m)
  end
end

-- Caminar y pegar por tramos
local function avanzar(k)
  for j = 0, E.jugadores - 1 do
    local jug, m = jugadores[j], 0
    local f = k + 137 * j + 97 * (E.semilla - 1)
    local t, v = f % 200, (f // 200) % 4
    if t < 90 then m = DER
    elseif t >= 150 and t < 170 then m = IZQ
    elseif f % 8 < 3 then m = B1 end
    if t < 30 and v == 1 then m = m | ARR end
    if t < 30 and v == 0 then m = m | ABA end
    if E.cae(f, 900, 450, 3) then m = m | B2 end
    E.pon(jug.moneda, E.cae(k, 250, 100, 3))
    E.pon(jug.start, E.cae(k, 500, 120, 13) or (k + 30 * j) % 60 < 3)
    E.pulsar(jug.mando, m)
  end
end

return E.elegir({
  ficha = { poner = E.ficha(jugadores[0], { moneda_en = 100, controles = 10 }),
            texto = "moneda 1 en los fotogramas 100-102 de cada 500, Start 1 en los 130-132 y P1 con la regla de la ficha" },
  pelear = { poner = pelear, texto = "pelear, " .. E.jugadores .. " jugador(es), semilla " .. E.semilla },
  avanzar = { poner = avanzar, texto = "avanzar" },
}, 4)
