-- La entrada de prueba de Snow Bros en MAME, con las mismas reglas que `snowbrosrun` (ficha y avanzar en tools/snowbrosrun.c). Lo
-- que tienen todas (MAME_JUGADORES, MAME_SEMILLA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA           ficha (la de la ficha, P1 sola) o avanzar (la de `snowbrosrun --avanzar`)
--   MAME_DSW1, MAME_DSW2   los interruptores, en hexadecimal, como --dsw1 y --dsw2 (por omisión, los de fábrica)
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../../placas/comun/mame/entrada.lua")

for _, n in ipairs({ "1", "2" }) do
  local v = os.getenv("MAME_DSW" .. n)
  if v then
    for _, c in pairs(manager.machine.ioport.ports[":DSW" .. n].fields) do
      if c.mask <= 0xFF then c.user_value = assert(tonumber(v, 16)) & c.mask end
    end
  end
end

-- Los controles de un jugador: arriba, abajo, izquierda, derecha, B1, B2 y B3 son los bits 8-14 de su DSW
local jugadores = {}
for j = 0, 1 do
  jugadores[j] = { mando = E.mando(j == 0 and ":DSW1" or ":DSW2", 0x100, 7), moneda = E.campo(":SYSTEM", 0x0400 << j),
                   start = E.campo(":SYSTEM", 0x0100 << j) }
end

-- `snowbrosrun` cuenta los fotogramas desde 1: su fotograma k es el que ve lo que se pone al terminar el k - 1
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
}, 2)
