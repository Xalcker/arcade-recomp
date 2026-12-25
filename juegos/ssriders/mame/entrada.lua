-- La entrada de prueba de Sunset Riders en MAME, con las mismas reglas que `ssrun` (ficha, avanzar y rodear en tools/ssrun.c), con un
-- jugador. Lo que tienen todas (MAME_SEMILLA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA   ficha (la de la ficha), juego (la de `ssrun --juego`) o juego2 (la de --juego2)
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../../placas/comun/mame/entrada.lua")

-- Los seis controles que tiene el puerto P1 en todos los sets: direcciones y botones 1 y 2
local p1 = { mando = E.mando(":P1", 1, 6), moneda = E.campo(":COINS", 1) }
local ficha = E.ficha(p1, { moneda_en = 100, controles = 8, boton_en = 800 })

-- Las que juegan: la de la ficha hasta que arranca la partida (fotograma 810) y después `regla`
local function jugar(regla, nombre)
  return { texto = nombre, poner = function(k)
    ficha(k)
    if k >= 810 then E.pulsar(p1.mando, regla(k)) end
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

return E.elegir({ ficha = { poner = ficha }, juego = jugar(avanzar, "juego"), juego2 = jugar(rodear, "juego2") }, 1)
