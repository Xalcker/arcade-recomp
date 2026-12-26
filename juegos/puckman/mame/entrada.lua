-- La entrada de prueba de Pac-Man en MAME, con las mismas reglas que `puckmanrun` (ficha y jugar en tools/puckmanrun.c). Lo que
-- tienen todas (MAME_JUGADORES, MAME_SEMILLA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA    ficha (la de la ficha) o jugar (la de `puckmanrun --jugar`)
--   MAME_PARTIDA    el archivo de la partida, como --partida
--   MAME_MESA       1 = el mueble de mesa, como --mesa
--   MAME_TABLEROS   1 = la prueba de tableros, como --tableros
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../../placas/comun/mame/entrada.lua")

-- La palanca va cableada como arriba, izquierda, derecha y abajo; aquí, como en `puckmanrun`: arriba, abajo, izquierda, derecha
local function palanca(puerto)
  return { [0] = E.campo(puerto, 0x01), E.campo(puerto, 0x08), E.campo(puerto, 0x02), E.campo(puerto, 0x04) }
end

-- Las monedas, por el cable y no por el nombre: en `pacmanpe`, MAME llama «Coin 1» a la que en los demás es la 2
local jugadores = {}
for j = 0, 1 do
  jugadores[j] = { mando = palanca(j == 0 and ":IN0" or ":IN1"), moneda = E.campo(":IN0", 0x20 << j), start = E.campo(":IN1", 0x20 << j) }
end

-- Un interruptor de MAME: encendido es con sus bits en 0
local function interruptor(variable, puerto, mascara)
  if os.getenv(variable) == "1" then E.campo(puerto, mascara).user_value = 0 end
end
interruptor("MAME_MESA", ":IN1", 0x80)
interruptor("MAME_TABLEROS", ":IN0", 0x10)

local letras = ""
if os.getenv("MAME_PARTIDA") then
  local f = assert(io.open(os.getenv("MAME_PARTIDA")))
  letras = f:read("a"):gsub("[^abid]", "")
  f:close()
end

-- Al jugar, cada uno sigue la regla de la ficha, con su moneda 12 fotogramas después de la del anterior. La partida grabada, mientras
-- dura, manda en las palancas, y el Start es el de tantos jugadores como sean
local fichas = {}
for j = 0, E.jugadores - 1 do
  fichas[j] = E.ficha({ mando = jugadores[j].mando, moneda = jugadores[j].moneda }, { moneda_en = 300 + 12 * j, controles = 4 })
end

-- El fotograma k de `puckmanrun` es el que ve lo que se pone al terminar el k - 1
local function jugar(k)
  k = k + 1
  local letra = letras:sub(k // 8 + 1, k // 8 + 1)
  for j = 0, E.jugadores - 1 do
    fichas[j](k)
    if letra ~= "" then E.pulsar(jugadores[j].mando, 1 << (("abid"):find(letra, 1, true) - 1)) end
  end
  E.pon(jugadores[E.jugadores - 1].start, E.cae(k, 500, 330, 3))
end

local ficha = E.ficha(jugadores[0], { moneda_en = 300, controles = 4 })
return E.elegir({
  ficha = { poner = function(k) ficha(k + 1) end,
            texto = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha" },
  jugar = { poner = jugar, texto = "jugar, " .. E.jugadores .. " jugadores" },
}, 2)
