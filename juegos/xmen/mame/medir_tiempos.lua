-- X-Men (G2.2): los ciclos del 68000 en MAME, para compararlos con los de xmenrun --medir-irq y --medir-watchdog. Escribe
-- una línea por cada lectura del vector de una IRQ autovector (número, nivel, ciclo y PC apilada) en MAME_IRQ, y una por cada
-- toque al perro guardián (número, ciclo y PC) en MAME_WD. Con la entrada de prueba de la ficha (entrada.lua).
--
--   MAME_IRQ, MAME_WD   los dos archivos
--   MAME_FOTOGRAMAS     fotogramas tras los que MAME sale (1500)
local maquina = manager.machine
local cpu_dev = maquina.devices[":maincpu"]
local cpu = cpu_dev.spaces["program"]
local pantalla = maquina.screens[":screen"]
local entrada = dofile((debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or "") .. "entrada.lua")

local firq = assert(io.open(assert(os.getenv("MAME_IRQ"), "falta MAME_IRQ"), "wb"))
local fwd = assert(io.open(assert(os.getenv("MAME_WD"), "falta MAME_WD"), "wb"))
local hasta = tonumber(os.getenv("MAME_FOTOGRAMAS") or "1500")

-- El ciclo del 68000 (16 MHz: 62 500 000 000 attosegundos) de la hora actual
local function ciclo()
  local t = maquina.time
  return t.seconds * 16000000 + t.attoseconds // 62500000000
end

local vectores, toques = 0, 0
TAPS_MEDIDA = {}
for _, nivel in ipairs({ 3, 5 }) do
  local v = 0x60 + nivel * 4
  TAPS_MEDIDA[#TAPS_MEDIDA + 1] = cpu:install_read_tap(v, v + 1, "vec" .. nivel, function(offset, data, mask)
    if mask ~= 0xFFFF or cpu_dev.state["PC"].value ~= v then return end
    vectores = vectores + 1
    local sp = cpu_dev.state["SP"].value
    local pc = (cpu:read_u16(sp + 2) << 16) | cpu:read_u16(sp + 4)
    firq:write(string.format("%d %d %d %06X\n", vectores, nivel, ciclo(), pc & 0xFFFFFF))
  end)
end
TAPS_MEDIDA[#TAPS_MEDIDA + 1] = cpu:install_write_tap(0x10A000, 0x10A001, "wd", function(offset, data, mask)
  toques = toques + 1
  fwd:write(string.format("%d %d %06X\n", toques, ciclo(), cpu_dev.state["PC"].value & 0xFFFFFF))
end)

emu.register_frame_done(function()
  local ok, e = pcall(function()
    local k = pantalla:frame_number()
    if entrada.poner then entrada.poner(k) end
    if k + 1 >= hasta then
      firq:close()
      fwd:close()
      maquina:exit()
    end
  end)
  if not ok then print("ERROR", e) end
end)
