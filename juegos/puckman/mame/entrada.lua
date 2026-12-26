-- La entrada de prueba de Pac-Man en MAME, con la misma regla que `puckmanrun` (ficha en tools/puckmanrun.c). Lo que tienen todas
-- (MAME_SEMILLA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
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

-- `puckmanrun` cuenta los fotogramas desde 1: su fotograma k es el que ve lo que se pone al terminar el k - 1
local ficha = E.ficha(jugadores[0], { moneda_en = 300, controles = 4 })
return E.elegir({
  ficha = { poner = function(k) ficha(k + 1) end,
            texto = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha" },
}, 2)
