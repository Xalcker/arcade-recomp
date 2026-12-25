-- La entrada de prueba de X-Men en MAME, con las mismas reglas que `xmenrun` (ficha, avanzar y prueba en tools/xmenrun.c). Lo que
-- tienen todas (MAME_JUGADORES, MAME_SEMILLA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA   ficha (la de la ficha, P1 sola) o avanzar (la de `xmenrun --avanzar`, para pasar el nivel)
--   MAME_PRUEBA    1 = en vez de la partida, el interruptor de prueba puesto desde el arranque, derecha en los fotogramas
--                  100-103 de cada 300 y B1 en los 200-203, como `xmenrun --prueba` (0)
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../../placas/comun/mame/entrada.lua")

-- Los controles de un jugador: arriba, abajo, izquierda, derecha, B1, B2 y B3, y su moneda en el bit 7. P3 y P4 van en el byte
-- alto de P1 y P2
local jugadores = {}
for j = 0, 3 do
  local puerto, primero = j % 2 == 0 and ":P1_P3" or ":P2_P4", j >= 2 and 0x100 or 1
  jugadores[j] = { mando = E.mando(puerto, primero, 7), moneda = E.campo(puerto, primero << 7),
                   start = E.campo(":EEPROM", 0x100 << j) }
end
local p1 = jugadores[0]

-- `xmenrun` cuenta los fotogramas desde 1: su fotograma k es el que ve lo que se pone al terminar el k - 1
if (os.getenv("MAME_PRUEBA") or "0") == "1" then
  local interruptor = E.campo(":EEPROM", 0x4000)
  interruptor:set_value(1)          -- ya puesto en el primer fotograma
  return { texto = "modo de prueba: derecha en los fotogramas 100-103 de cada 300 y B1 en los 200-203",
           poner = function(k)
             interruptor:set_value(1)
             E.pulsar(p1.mando, (E.cae(k + 1, 300, 100, 4) and 0x08 or 0) | (E.cae(k + 1, 300, 200, 4) and 0x10 or 0))
           end }
end

local function avanzar(k)
  k = k + 1
  for j = 0, E.jugadores - 1 do
    local t, f = k - 12 * j, (k + 30 * j) % 240
    local m = (f < 150 and 0x08) or (f < 180 and 0x09) or (f < 210 and 0x0A) or 0x04
    if k % 10 < 4 then m = m | 0x10 end
    if k % 90 < 4 then m = m | 0x20 end
    if k % 137 < 4 then m = m | 0x40 end
    E.pulsar(jugadores[j].mando, m)
    E.pon(jugadores[j].moneda, t >= 0 and E.cae(t, 600, 300, 3))
    E.pon(jugadores[j].start, t >= 0 and E.cae(t, 600, 330, 3))
  end
end

local ficha = E.ficha(p1, { moneda_en = 300, controles = 8 })
return E.elegir({
  ficha = { poner = function(k) ficha(k + 1) end,
            texto = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha" },
  avanzar = { poner = avanzar, texto = "avanzar con " .. E.jugadores .. " jugadores (xmenrun --avanzar)" },
}, 4)
