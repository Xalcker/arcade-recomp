-- La entrada de prueba de la placa de Pac-Man en MAME, con las mismas reglas que `<id>run` (ficha y jugar en tools/pacrun.c). Lo que
-- tienen todas (MAME_JUGADORES, MAME_SEMILLA, MAME_PARTIDA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA    ficha (la de la ficha) o jugar (la de `<id>run --jugar`)
--   MAME_MESA       1 = el mueble de mesa, como --mesa
--   MAME_TABLEROS   1 = la prueba de tableros, como --tableros
--
-- Cada mando se busca por el nombre que le da MAME, y no por su cable: así, si los que dice el perfil del juego (PacMandos) no son esos, las
-- dos partidas no se parecen.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../comun/mame/entrada.lua")

-- El campo que MAME llama así, o nil si el set no lo tiene. IN0 e IN1 son los puertos de los mandos
local function campo(nombre)
  for _, puerto in ipairs({ ":IN0", ":IN1" }) do
    for _, c in pairs(manager.machine.ioport.ports[puerto].fields) do
      if c.name == nombre then return c end
    end
  end
end

-- Los bits de un mando son los de `<id>run`: arriba, abajo, izquierda, derecha y el botón
local NADA = { set_value = function() end }
local jugadores = {}
for j = 0, 1 do
  local mando = {}
  for b, control in ipairs({ "Up", "Down", "Left", "Right", "Button 1" }) do mando[b - 1] = campo("P" .. j + 1 .. " " .. control) end
  jugadores[j] = { mando = mando, moneda = campo("Coin " .. j + 1) or NADA,
                   start = campo(j == 0 and "1 Player Start" or "2 Players Start") or NADA }
end
local controles = jugadores[0].mando[4] and 5 or 4

-- Un interruptor de los que van en los puertos de los mandos: encendido es con sus bits al revés que de fábrica
local function interruptor(variable, nombre)
  local c = os.getenv(variable) == "1" and campo(nombre)
  if c then c.user_value = ~c.defvalue & c.mask end
end
interruptor("MAME_MESA", "Cabinet")
interruptor("MAME_TABLEROS", "Rack Test (Cheat)")

-- Al jugar, cada uno sigue la regla de la ficha, con su moneda 12 fotogramas después de la del anterior. La partida grabada, mientras
-- dura, manda en los controles (las letras, en tools/pacrun.c), y el Start es el de tantos jugadores como sean
local LETRAS = { [0] = 1, 2, 4, 8, 17, 18, 20, 24, 16, 0 }
local partida, fichas = E.partida("abidABIDx."), {}
for j = 0, E.jugadores - 1 do
  fichas[j] = E.ficha({ mando = jugadores[j].mando, moneda = jugadores[j].moneda }, { moneda_en = 300 + 12 * j, controles = controles })
end

-- El fotograma k de `<id>run` es el que ve lo que se pone al terminar el k - 1
local function jugar(k)
  k = k + 1
  local letra = partida(k)
  for j = 0, E.jugadores - 1 do
    fichas[j](k)
    if letra then E.pulsar(jugadores[j].mando, LETRAS[letra]) end
  end
  E.pon(jugadores[E.jugadores - 1].start, E.cae(k, 500, 330, 3))
end

local ficha = E.ficha(jugadores[0], { moneda_en = 300, controles = controles })
return E.elegir({
  ficha = { poner = function(k) ficha(k + 1) end,
            texto = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha" },
  jugar = { poner = jugar, texto = "jugar, " .. E.jugadores .. " jugadores" },
}, 2)
