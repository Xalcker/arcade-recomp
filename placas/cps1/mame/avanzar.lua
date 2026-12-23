-- La forma de jugar de `<juego>run --avanzar` (entrada_avanzar en tools/cps1run.c): caminar y pegar por tramos. La carga
-- volcado_cuadros.lua con MAME_ENTRADA=avanzar.
--   MAME_JUGADORES  1 o 2 (1)
--   MAME_SEMILLA    la semilla (1)
--
-- Devuelve una función(campos) -> función(k): k es el fotograma que acaba de terminar, y el juego ve la entrada desde el
-- vblank siguiente.
local n_jug = tonumber(os.getenv("MAME_JUGADORES") or "1")
assert(n_jug == 1 or n_jug == 2, "MAME_JUGADORES va de 1 a 2")
local semilla = tonumber(os.getenv("MAME_SEMILLA") or "1")

return function(campos)
  local function campo(...)
    for _, n in ipairs({ ... }) do
      if campos[n] then return campos[n] end
    end
    error("no hay campo " .. table.concat({ ... }, " / "))
  end
  local jugadores = {}
  for j = 1, n_jug do
    local p = "P" .. j .. " "
    jugadores[j] = {
      moneda = campo("Coin " .. j, "P" .. j .. " Select"),
      start = campo(j == 1 and "1 Player Start" or "2 Players Start"),
      der = campo(p .. "Right"), izq = campo(p .. "Left"), aba = campo(p .. "Down"), arr = campo(p .. "Up"),
      b1 = campo(p .. "Jab Punch", p .. "Button 1"), b2 = campo(p .. "Strong Punch", p .. "Button 2"),
    }
  end
  local function pon(campo_, si) campo_:set_value(si and 1 or 0) end

  return function(k)
    for n, p in ipairs(jugadores) do
      local j = n - 1
      local f, c = k + 137 * j + 97 * (semilla - 1), k % 500
      local t, v = f % 200, (f // 200) % 4
      local anda_der = t < 90
      local anda_izq = not anda_der and t >= 150 and t < 170
      pon(p.moneda, k % 250 >= 100 and k % 250 < 103)
      pon(p.start, (c >= 120 and c < 133) or (k + 30 * j) % 60 < 3)
      pon(p.der, anda_der)
      pon(p.izq, anda_izq)
      pon(p.b1, not anda_der and not anda_izq and f % 8 < 3)
      pon(p.arr, t < 30 and v == 1)
      pon(p.aba, t < 30 and v == 0)
      pon(p.b2, f % 900 >= 450 and f % 900 < 453)
    end
  end
end
