-- G2.2 en CPS1: mide en MAME en qué ciclo atiende el 68000 cada IRQ de vblank (el momento en que lee el vector, en 0x68) y en
-- qué instrucción llegó (el PC apilado), para compararlo con `<juego>run --medir-irq`. Escribe una línea `n ciclo pc` por IRQ
-- (el ciclo es el tiempo de la máquina en ciclos del 68000) y sale tras MAME_IRQS entradas.
--
--   MAME_MEDIDA   archivo de salida (por omisión, medida_irq.txt)
--   MAME_IRQS     entradas tras las que MAME sale (600)
--   MAME_MHZ      reloj del 68000 del juego, el de su <id>_juego.c (10 o 12). Obligatorio: MAME no se lo dice a sus scripts
--
-- Entre «el 68000 lee el vector» y «empieza a atender la IRQ» (lo que anota <juego>run) hay siempre los mismos ciclos, así que
-- la diferencia entre las dos medidas tiene que ser constante. La entrada de prueba es la de volcado_cuadros.lua solo si se
-- carga ese script a la vez; este no toca las entradas.
local maquina = manager.machine
local cpu_dev = maquina.devices[":maincpu"]
local cpu = cpu_dev.spaces["program"]
local ruta = os.getenv("MAME_MEDIDA") or "medida_irq.txt"
local maximo = tonumber(os.getenv("MAME_IRQS") or "600")
local reloj = assert(tonumber(os.getenv("MAME_MHZ")), "medir_irq.lua: falta MAME_MHZ, el reloj del 68000 del juego") * 1000000
local f = assert(io.open(ruta, "wb"))
local n = 0
TAPS_MEDIDA = {}
local terminado = false
local function fin()
  if terminado then return end
  terminado = true
  f:close()
  maquina:exit()
end
TAPS_MEDIDA[1] = cpu:install_read_tap(0x68, 0x69, "irq2", function(offset, data, mask)
  if terminado or mask ~= 0xFFFF or cpu_dev.state["PC"].value ~= 0x68 then return end
  local ok, e = pcall(function()
    n = n + 1
    -- la pila de supervisor tiene ya SR (2 bytes) y PC (4 bytes)
    local sp = cpu_dev.state["SP"].value
    f:write(string.format("%d %d %06X\n", n, math.floor(maquina.time:as_double() * reloj + 0.5), cpu:read_u32(sp + 2) & 0xFFFFFF))
  end)
  if not ok then print("medir_irq.lua: ERROR " .. tostring(e)) end
  if not ok or n >= maximo then fin() end
end)
