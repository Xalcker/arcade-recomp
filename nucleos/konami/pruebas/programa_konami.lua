-- Corre un programa inventado (programa_konami.py) en lugar del de The Simpsons, en MAME, y anota cada acceso a la RAM de trabajo (4000-5FFF)
-- con su ciclo: «R|W dir dato ciclo». Variables de entorno: SONDA, el programa, y SONDA_SALIDA, dónde anotar
if SONDA_PUESTA then return end         -- MAME vuelve a correr el guion al reiniciar
SONDA_PUESTA = true
local f = assert(io.open(os.getenv("SONDA"), "rb"))
local bytes = f:read("a")
f:close()
local rom = manager.machine.memory.regions[":maincpu"]
for i = 1, rom.size do rom:write_u8(i - 1, bytes:byte(i) or 0) end
local maquina = manager.machine
local cpu = maquina.devices[":maincpu"].spaces["program"]
local reloj = 3000000
local attos = 1000000000000000000 // reloj
local sal = assert(io.open(os.getenv("SONDA_SALIDA"), "wb"))
local n = 0
local function ciclo()
  local hora = maquina.time
  return hora.seconds * reloj + (hora.attoseconds + attos // 2) // attos
end
SONDA_TAPS = {}
local cerrado = false
SONDA_TAPS[1] = cpu:install_write_tap(0x4000, 0x5FFF, "sonda_w", function(o, d)
  if cerrado then return end
  sal:write(string.format("W %04x %02x %d\n", o, d & 0xFF, ciclo()))
  if o == 0x5FFA then
    cerrado = true
    sal:close()
    print("sonda: fin")
    maquina:exit()
  end
end)
SONDA_TAPS[2] = cpu:install_read_tap(0x4000, 0x5FFF, "sonda_r", function(o, d)
  if cerrado then return end
  sal:write(string.format("R %04x %02x %d\n", o, d & 0xFF, ciclo()))
end)
emu.register_frame_done(function()
  n = n + 1
  if n > 6000 and not cerrado then
    cerrado = true
    sal:close()
    print("sonda: no termina")
    maquina:exit()
  end
end)
