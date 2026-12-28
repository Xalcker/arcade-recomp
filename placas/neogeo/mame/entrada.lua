-- La entrada de prueba de Neo Geo en MAME, con las mismas reglas que `<id>run` (ng_run_ficha en tools/neogeorun.c). Lo que tienen todas
-- (MAME_JUGADORES, MAME_SEMILLA y MAME_SIN_ENTRADA), en placas/comun/mame/entrada.lua.
--
--   MAME_ENTRADA   ficha (la de la ficha, P1 sola)
--   MAME_DSW       los interruptores, en hexadecimal, como --dsw (por omisión, los de fábrica)
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local E = dofile(aqui .. "../../comun/mame/entrada.lua")

local dsw = os.getenv("MAME_DSW")
if dsw then
  for _, c in pairs(manager.machine.ioport.ports[":DSW"].fields) do c.user_value = assert(tonumber(dsw, 16)) & c.mask end
end

-- Arriba, abajo, izquierda, derecha, A, B, C y D son los bits 0-7 del mando
local p1 = { mando = E.mando(":edge:joy:JOY1", 0x01, 8), moneda = E.campo(":AUDIO_COIN", 0x0001),
             start = E.campo(":edge:joy:START", 0x0001) }

-- `<id>run` cuenta los fotogramas desde 1: su fotograma k es el que ve lo que se pone al terminar el k - 1
local ficha = E.ficha(p1, { moneda_en = 300, controles = 8 })
return E.elegir({
  ficha = { poner = function(k) ficha(k + 1) end,
            texto = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha" },
}, 1)
