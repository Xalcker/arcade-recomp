-- TMNT2 (G2.2): mide en MAME los ciclos entre los toques al watchdog (0x1C0400), para compararlos con los de `tmnt2run --medir-watchdog`.
-- El juego lo toca desde su bucle principal y desde los bucles de espera, así que cada diferencia de un ciclo por instrucción se
-- acumula. Escribe una línea `n ciclo pc` por toque (el ciclo es el tiempo de la máquina en ciclos del 68000, a 16 MHz) y sale tras
-- MAME_TOQUES toques.
--
--   MAME_MEDIDA   archivo de salida (por omisión, medida_watchdog.txt)
--   MAME_TOQUES   toques tras los que MAME sale (800)
--
-- Ojo: la CPU de MAME (Musashi) carga los ciclos de una instrucción al terminarla, así que el tiempo que ve el tap es el del
-- principio de la instrucción; `tmnt2run` anota el ciclo del acceso (con los accesos de la instrucción ya contados). Por eso se
-- comparan las diferencias entre toques consecutivos del mismo PC, no el ciclo absoluto.
local maquina = manager.machine
local cpu_dev = maquina.devices[":maincpu"]
local cpu = cpu_dev.spaces["program"]
local ruta = os.getenv("MAME_MEDIDA") or "medida_watchdog.txt"
local maximo = tonumber(os.getenv("MAME_TOQUES") or "800")
local f = assert(io.open(ruta, "wb"))
local n = 0
TAPS_MEDIDA = {}
TAPS_MEDIDA[1] = cpu:install_write_tap(0x1C0400, 0x1C0401, "wd", function(offset, data, mask)
  n = n + 1
  local ciclos = math.floor(maquina.time:as_double() * 16000000 + 0.5)
  f:write(string.format("%d %d %06X\n", n, ciclos, cpu_dev.state["PC"].value))
  if n >= maximo then
    f:close()
    maquina:exit()
  end
end)
