-- La entrada de prueba en MAME, con las mismas reglas que `mijuegorun` (ficha y avanzar en tools/mijuegorun.c). Lo que tienen todas
-- (MAME_JUGADORES, MAME_SEMILLA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA   ficha (la de la ficha, P1 sola) o avanzar (la de `mijuegorun --avanzar`)
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../../placas/comun/mame/entrada.lua")

-- POR COMPLETAR (G2): dónde está cada control en MAME. E.mando(puerto, primero, cuántos): arriba, abajo, izquierda, derecha, B1, B2...
-- son `cuántos` bits seguidos desde `primero`; E.campo(puerto, máscara): uno solo
local jugadores = {}
for j = 0, @JUGADORES@ - 1 do
  jugadores[j] = { mando = E.mando(":P" .. j + 1, 0x01, 4 + @BOTONES@), moneda = E.campo(":SYSTEM", 0x01 << j),
                   start = E.campo(":SYSTEM", 0x10 << j) }
end

-- `mijuegorun` cuenta los fotogramas desde 1: su fotograma k es el que ve lo que se pone al terminar el k - 1
local function avanzar(k)
  k = k + 1
  for j = 0, E.jugadores - 1 do
    local jug, h = jugadores[j], k + E.semilla * 17 + j * 53
    local m = (h // 90) % 2 == 1 and 0x04 or 0x08
    if h % 8 < 4 then m = m | 0x10 end
    if h % 48 < 6 then m = m | 0x20 end
    E.pon(jug.moneda, E.cae(k, 500, 300 + 12 * j, 3))
    E.pon(jug.start, E.cae(k, 500, 330 + 12 * j, 3))
    E.pulsar(jug.mando, m)
  end
end

local ficha = E.ficha(jugadores[0], { moneda_en = 300, controles = 8 })
return E.elegir({
  ficha = { poner = function(k) ficha(k + 1) end,
            texto = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha" },
  avanzar = { poner = avanzar, texto = "avanzar, " .. E.jugadores .. " jugadores" },
}, @JUGADORES@)
