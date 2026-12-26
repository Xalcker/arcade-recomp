-- Corre un programa inventado (programa_hd6301.py) en la segunda CPU de Double Dragon, un HD63701Y0, en MAME, y anota cada acceso a su RAM
-- (0040-013F y 8000-81FF) desde la marca: «R|W dir dato ciclo», con los ciclos contados desde ella. Variables de entorno: SONDA, el programa, y
-- SONDA_SALIDA, dónde anotar. La primera línea dice en qué ciclo desde el encendido cayó la marca
if SONDA_PUESTA then return end         -- MAME vuelve a correr el guion al reiniciar
SONDA_PUESTA = true
local maquina = manager.machine
local f = assert(io.open(os.getenv("SONDA"), "rb"))
local bytes = f:read("a")
f:close()
local BANCO = 0x2000

local rom = maquina.memory.regions[":sub"]
local function copiar(desde, hasta)
  for i = 0, BANCO - 1 do rom:write_u8(hasta + i, bytes:byte(desde + i + 1)) end
end
copiar(#bytes - BANCO, BANCO)
copiar(0, 0)
-- La principal, a dar vueltas: ni la detiene ni toca la RAM que comparten
local otra = maquina.memory.regions[":maincpu"]
for a, v in pairs({ [0xFFFE] = 0x80, [0xFFFF] = 0x00, [0x8000] = 0x20, [0x8001] = 0xFE }) do otra:write_u8(a, v) end

-- Esta CPU lee su vector al reiniciarse, antes de que corra el guion
maquina.devices[":sub"].state["PC"].value = bytes:byte(-2) << 8 | bytes:byte(-1)

local mem = maquina.devices[":sub"].spaces["program"]
local reloj = 1500000
local attos = 1000000000000000000 // reloj
local sal = assert(io.open(os.getenv("SONDA_SALIDA"), "wb"))
local n, inicio, cerrado = 0, nil, false
local function ciclo()
  local hora = maquina.time
  return hora.seconds * reloj + (hora.attoseconds + attos // 2) // attos
end
local function cerrar(que)
  cerrado = true
  sal:close()
  print("sonda: " .. que)
  maquina:exit()
end
SONDA_TAPS = {}
for i, zona in ipairs({ { 0x0040, 0x013F }, { 0x8000, 0x81FF } }) do
  SONDA_TAPS[2 * i - 1] = mem:install_write_tap(zona[1], zona[2], "sonda_w" .. i, function(o, d)
    if cerrado then return end
    if not inicio and o == 0x81FE then
      inicio = ciclo()
      sal:write(string.format("inicio %d\n", inicio))
    end
    if o == 0x81F0 then copiar(d * BANCO, 0) end
    if inicio then sal:write(string.format("W %04x %02x %d\n", o, d & 0xFF, ciclo() - inicio)) end
    if o == 0x81FA then cerrar("fin") end
  end)
  SONDA_TAPS[2 * i] = mem:install_read_tap(zona[1], zona[2], "sonda_r" .. i, function(o, d)
    if cerrado or not inicio then return end
    sal:write(string.format("R %04x %02x %d\n", o, d & 0xFF, ciclo() - inicio))
  end)
end
emu.register_frame_done(function()
  n = n + 1
  if n > 300 and not cerrado then cerrar("no termina") end
end)
