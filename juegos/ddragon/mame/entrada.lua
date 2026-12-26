-- La entrada de prueba de Double Dragon en MAME, con las mismas reglas que `ddragonrun` (tools/ddragonrun.c). Lo que tienen todas
-- (MAME_JUGADORES, MAME_SEMILLA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA   ficha (la de la ficha, P1 solo) o avanzar (la de `ddragonrun --avanzar`, para pasar el nivel)
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../../placas/comun/mame/entrada.lua")

-- Los controles de un jugador: derecha, izquierda, arriba, abajo, B1, B2 y B3, que está en otro puerto; su Start y su moneda
local jugadores = {}
for j = 0, 1 do
  local mando = E.mando(":P" .. j + 1, 1, 6)
  mando[6] = E.campo(":EXTRA", 2 << j)
  jugadores[j] = { mando = mando, start = E.campo(":P1", 0x40 << j), moneda = E.campo(":P2", 0x40 << j) }
end

-- El fotograma k de `ddragonrun` es el que ve lo que se pone al terminar el k - 1
local golpes = { [0] = 0x10, 0x40, 0x60, 0x10, 0x60 }
local function avanzar(k)
  k = k + 1
  for j = 0, E.jugadores - 1 do
    local t, f = k - 12 * j, (k + 40 * j) % 240
    local m = 0x01 | (f >= 150 and f < 180 and 0x04 or f >= 180 and f < 210 and 0x08 or 0)
    if k % 10 < 4 then m = m | golpes[((k // 120) * 7 + E.semilla + j) % 5] end
    E.pulsar(jugadores[j].mando, m)
    E.pon(jugadores[j].moneda, t >= 0 and E.cae(t, 600, 300, 3))
    E.pon(jugadores[j].start, t >= 0 and E.cae(t, 600, 330, 3))
  end
end

local ficha = E.ficha(jugadores[0], { moneda_en = 300, controles = 7 })
return E.elegir({
  ficha = { poner = function(k) ficha(k + 1) end,
            texto = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha" },
  avanzar = { poner = avanzar, texto = "avanzar con " .. E.jugadores .. " jugadores (ddragonrun --avanzar)" },
}, 2)
