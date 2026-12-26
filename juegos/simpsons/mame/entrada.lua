-- La entrada de prueba de The Simpsons en MAME, con las mismas reglas que `simpsonsrun` (ficha, avanzar y prueba en
-- tools/simpsonsrun.c). Lo que tienen todas (MAME_JUGADORES, MAME_SEMILLA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA   ficha (la de la ficha, P1 solo) o avanzar (la de `simpsonsrun --avanzar`, para pasar el nivel)
--   MAME_PRUEBA    1 = en vez de la partida, el modo de prueba: su interruptor pulsado en los fotogramas 600-609 y después, abajo en los
--                  100-103 de cada 300 y B1 en los 200-203, como `simpsonsrun --prueba` (0)
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../../placas/comun/mame/entrada.lua")

-- Los controles de un jugador: izquierda, derecha, arriba, abajo, B1 y B2; Start, en el bit 7
local jugadores = {}
for j = 0, 3 do
  local puerto = ":P" .. j + 1
  if manager.machine.ioport.ports[puerto] then
    jugadores[j] = { mando = E.mando(puerto, 1, 6), moneda = E.campo(":COIN", 1 << j), start = E.campo(puerto, 0x80) }
  end
end
local p1 = jugadores[0]

-- El fotograma k de `simpsonsrun` es el que ve lo que se pone al terminar el k - 1
if (os.getenv("MAME_PRUEBA") or "0") == "1" then
  local interruptor = E.campo(":TEST", 1)
  return { texto = "modo de prueba: el interruptor en los fotogramas 600-609, abajo en los 100-103 de cada 300 y B1 en los 200-203",
           poner = function(k)
             k = k + 1
             E.pon(interruptor, k >= 600 and k < 610)
             E.pulsar(p1.mando, (E.cae(k, 300, 100, 4) and 0x08 or 0) | (E.cae(k, 300, 200, 4) and 0x10 or 0))
           end }
end

local function avanzar(k)
  k = k + 1
  for j = 0, E.jugadores - 1 do
    local t, f = k - 12 * j, (k + 30 * j) % 240
    local m = (f < 150 and 0x02) or (f < 180 and 0x06) or (f < 210 and 0x0A) or 0x01
    if k % 10 < 4 then m = m | 0x10 end
    if k % 90 < 4 then m = m | 0x20 end
    E.pulsar(jugadores[j].mando, m)
    E.pon(jugadores[j].moneda, t >= 0 and E.cae(t, 600, 300, 3))
    E.pon(jugadores[j].start, t >= 0 and E.cae(t, 600, 330, 3))
  end
end

local ficha = E.ficha(p1, { moneda_en = 300, controles = 6 })
return E.elegir({
  ficha = { poner = function(k) ficha(k + 1) end,
            texto = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha" },
  avanzar = { poner = avanzar, texto = "avanzar con " .. E.jugadores .. " jugadores (simpsonsrun --avanzar)" },
}, jugadores[3] and 4 or 2)
