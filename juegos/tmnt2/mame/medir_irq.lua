-- TMNT2 (G2.2): mide en MAME en qué ciclo atiende el 68000 cada IRQ de nivel 4 (el momento en que lee el vector, en 0x70), para
-- compararlo con `tmnt2run --medir-irq`. Escribe una línea `n ciclo` por IRQ (el ciclo es el tiempo de la máquina en ciclos del
-- 68000, a 16 MHz) y sale tras MAME_IRQS entradas.
--
--   MAME_MEDIDA   archivo de salida (por omisión, medida_irq.txt)
--   MAME_IRQS     entradas tras las que MAME sale (300)
--
-- Se comparan los intervalos entre entradas consecutivas (el desfase constante entre «lee el vector» y «empieza la entrada» no
-- cuenta).
local maquina = manager.machine
local cpu_dev = maquina.devices[":maincpu"]
local cpu = cpu_dev.spaces["program"]
local ruta = os.getenv("MAME_MEDIDA") or "medida_irq.txt"
local maximo = tonumber(os.getenv("MAME_IRQS") or "300")
local f = assert(io.open(ruta, "wb"))
local n = 0
TAPS_MEDIDA = {}
TAPS_MEDIDA[1] = cpu:install_read_tap(0x70, 0x71, "irq4", function(offset, data, mask)
  if mask ~= 0xFFFF or cpu_dev.state["PC"].value ~= 0x70 then return end
  n = n + 1
  f:write(string.format("%d %d\n", n, math.floor(maquina.time:as_double() * 16000000 + 0.5)))
  if n >= maximo then
    f:close()
    maquina:exit()
  end
end)
