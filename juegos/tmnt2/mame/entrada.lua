-- La entrada de prueba de TMNT2 en MAME, con las mismas reglas que `tmnt2run` (ficha, mando_al_azar y mando_de_avanzar en
-- tools/tmnt2run.c). Lo que tienen todas (MAME_JUGADORES, MAME_SEMILLA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA   ficha (la de la ficha, P1 sola), azar (la de `tmnt2run --juego`) o avanzar (la de --avanzar)
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../../placas/comun/mame/entrada.lua")

-- Cada jugador: su moneda y su puerto (direcciones, botones 1 y 2 y, si el set lo trae, Start en el bit 7)
local jugadores = {}
for j = 0, 3 do jugadores[j] = { moneda = E.campo(":COINS", 1 << j), mando = E.mando(":P" .. j + 1, 1, 8) } end
local START = jugadores[0].mando[7] and 0x80 or 0
local maximo = jugadores[2].mando[0] and 4 or 2

local function azar(k, j)
  local r = ((k // 12) * 2654435761 + E.semilla + j * 977) & 0xFFFFFFFF
  r = r ~ (r >> 15)
  r = (r * 2246822519) & 0xFFFFFFFF
  r = r ~ (r >> 13)
  local m = 1 << (r & 3)
  if r & 0x100 ~= 0 then m = m | (1 << ((r >> 4) & 3)) end
  if k % 6 < 3 then m = m | 0x10 end
  if (r >> 9) & 1 ~= 0 and k % 24 < 10 then m = m | 0x20 end
  if (r >> 12) & 1 ~= 0 and k % 300 < 5 then m = m | START end
  return m
end

local function avanzar(k, j)
  local f = k + j * 37 + (E.semilla - 1) * 11
  local m = E.cae(f, 240, 200, 20) and 0x01 or 0x02
  if f % 8 < 4 then m = m | 0x10 end
  if f % 90 < 6 then m = m | 0x20 end
  if (f // 45) % 4 == 1 then m = m | 0x04
  elseif (f // 45) % 4 == 3 then m = m | 0x08 end
  if f % 300 < 5 then m = m | START end
  return m
end

-- Las que juegan: una moneda por jugador en los fotogramas 100-102 de cada 500, el botón 1 y Start en los 800-809 y después `regla`
local function jugar(regla, nombre)
  return { texto = string.format("%s, %d jugadores, semilla %d", nombre, E.jugadores, E.semilla),
           poner = function(k)
             for j = 0, E.jugadores - 1 do
               E.pon(jugadores[j].moneda, E.cae(k, 500, 100, 3))
               E.pulsar(jugadores[j].mando, k < 800 and 0 or k < 810 and 0x10 | START or regla(k, j))
             end
           end }
end

local p1 = { mando = E.mando(":P1", 1, 6), moneda = jugadores[0].moneda }       -- los seis controles que tiene en todos los sets
return E.elegir({
  ficha = { poner = E.ficha(p1, { moneda_en = 100, controles = 8, boton_en = 800 }),
            texto = "moneda 1 en los fotogramas 100-102 de cada 500, P1 con la regla de la ficha" },
  azar = jugar(azar, "azar"),
  avanzar = jugar(avanzar, "avanzar"),
}, maximo)
