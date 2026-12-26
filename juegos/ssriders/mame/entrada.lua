-- La entrada de prueba de Sunset Riders en MAME, con las mismas reglas que `ssridersrun` (ficha, avanzar, rodear y pasar en
-- tools/ssridersrun.c). Lo que tienen todas (MAME_JUGADORES, MAME_SEMILLA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA   ficha (la de la ficha, P1 sola), juego (la de `ssridersrun --juego`), juego2 (la de --juego2) o
--                  pasar (la de --pasar)
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../../placas/comun/mame/entrada.lua")

-- Los seis controles que tiene el puerto P1 en todos los sets: direcciones y botones 1 y 2. Aparte, su Start, si el set lo trae
local p1 = { mando = E.mando(":P1", 1, 6), moneda = E.campo(":COINS", 1) }
local p1_start = E.mando(":P1", 0x80, 1)
local ficha = E.ficha(p1, { moneda_en = 100, controles = 8, boton_en = 800 })
-- Los demás: su moneda y su puerto, con el Start en el bit 7 si el set lo trae
local otros = {}
for j = 1, 3 do otros[j] = { moneda = E.campo(":COINS", 1 << j), mando = E.mando(":P" .. j + 1, 1, 8) } end
local maximo = otros[2].mando[0] and 4 or 2

-- Las que juegan: la de la ficha hasta que arranca la partida (fotograma 810) y después `regla`; los demás suben, disparan y saltan
local function jugar(regla, nombre, con_start)
  return { texto = string.format("%s, %d jugadores", nombre, E.jugadores), poner = function(k)
    ficha(k)
    if con_start then E.pulsar(p1_start, k >= 800 and k % 60 < 5 and 1 or 0) end
    if k >= 810 then E.pulsar(p1.mando, regla(k)) end
    for j = 1, E.jugadores - 1 do
      E.pon(otros[j].moneda, E.cae(k, 500, 100, 3))
      E.pulsar(otros[j].mando, k < 800 and 0 or k < 810 and 0x80 or 0x01 | (k % 6 < 3 and 0x10 or 0) | (k % 50 < 5 and 0x20 or 0))
    end
  end }
end

local function avanzar(k)
  local m = 0x02
  if k % 6 < 3 then m = m | 0x10 end
  if k % 50 < 5 then m = m | 0x20 end
  if E.cae(k, 400, 100, 20) then m = m | 0x04 end
  if E.cae(k, 400, 300, 20) then m = m | 0x08 end
  return m
end

local function rodear(k)
  local m, fase = 0x02, (k // 60) % 8
  if k % 6 < 3 then m = m | 0x10 end
  if k % 60 < 25 then m = m | 0x20 end
  if fase == 2 or fase == 3 then m = m | 0x04 end
  if fase == 6 then m = m | 0x08 end
  return m
end

local HACIA = { [0] = 0x02, 0x02, 0x02, 0x01, 0x04, 0x04, 0x06, 0x05 }

local function pasar(k)
  local r = ((k // 12) * 2654435761 + E.semilla) & 0xFFFFFFFF
  r = r ~ (r >> 15)
  r = (r * 2246822519) & 0xFFFFFFFF
  r = r ~ (r >> 13)
  local m = HACIA[r & 7]
  if k % 6 < 3 then m = m | 0x10 end
  if (r >> 9) & 1 ~= 0 and k % 24 < 10 then m = m | 0x20 end
  return m
end

return E.elegir({ ficha = { poner = ficha }, juego = jugar(avanzar, "juego"), juego2 = jugar(rodear, "juego2"),
                  pasar = jugar(pasar, "pasar", true) }, maximo)
