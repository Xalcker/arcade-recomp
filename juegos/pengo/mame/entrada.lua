-- La entrada de prueba de Pengo en MAME, con las mismas reglas que `pengorun` (ficha y jugar en tools/pengorun.c). Lo que tienen
-- todas (MAME_JUGADORES, MAME_SEMILLA, MAME_PARTIDA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA    ficha (la de la ficha) o jugar (la de `pengorun --jugar`)
--
-- El mueble de mesa (--mesa) y la prueba de tableros (--tableros) no van aquí: el juego lee sus interruptores en el cuadro 0, antes de que
-- MAME haga caso a un guion. Se ponen en su menú (Tab, DIP Switches), que los guarda para la siguiente vez.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../../placas/comun/mame/entrada.lua")

-- Arriba, abajo, izquierda, derecha y el botón
local jugadores = {}
for j = 0, 1 do
  local puerto = j == 0 and ":IN0" or ":IN1"
  local mando = E.mando(puerto, 0x01, 4)
  mando[4] = E.campo(puerto, 0x80)
  jugadores[j] = { mando = mando, moneda = E.campo(":IN0", 0x10 << j), start = E.campo(":IN1", 0x20 << j) }
end

-- Al jugar, cada uno sigue la regla de la ficha, con su moneda 12 fotogramas después de la del anterior. La partida grabada, mientras
-- dura, manda en los mandos, y el Start es el de tantos jugadores como sean
local partida, fichas = E.partida("abidABID."), {}
for j = 0, E.jugadores - 1 do
  fichas[j] = E.ficha({ mando = jugadores[j].mando, moneda = jugadores[j].moneda }, { moneda_en = 300 + 12 * j, controles = 5 })
end

-- El fotograma k de `pengorun` es el que ve lo que se pone al terminar el k - 1
local function jugar(k)
  k = k + 1
  local letra = partida(k)
  for j = 0, E.jugadores - 1 do
    fichas[j](k)
    if letra then E.pulsar(jugadores[j].mando, letra == 8 and 0 or 1 << (letra & 3) | (letra & 4) << 2) end
  end
  E.pon(jugadores[E.jugadores - 1].start, E.cae(k, 500, 330, 3))
end

local ficha = E.ficha(jugadores[0], { moneda_en = 300, controles = 5 })
return E.elegir({
  ficha = { poner = function(k) ficha(k + 1) end,
            texto = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha" },
  jugar = { poner = jugar, texto = "jugar, " .. E.jugadores .. " jugadores" },
}, 2)
