-- Corre un programa inventado (programa_m6809.py) en una de las dos CPU 6809 de Double Dragon, en MAME, y anota cada acceso a su RAM
-- (0000-0FFF) desde la primera marca: «R|W dir dato ciclo», con los ciclos contados desde ella. Variables de entorno: SONDA, el programa;
-- SONDA_CPU, principal o sonido, y SONDA_SALIDA, dónde anotar. La primera línea dice en qué ciclo desde el reset cayó la marca
if SONDA_PUESTA then return end         -- MAME vuelve a correr el guion al reiniciar
SONDA_PUESTA = true
local maquina = manager.machine
local principal = os.getenv("SONDA_CPU") == "principal"
local f = assert(io.open(os.getenv("SONDA"), "rb"))
local bytes = f:read("a")
f:close()
local BANCO, BANCOS = 0x4000, 8

local rom = maquina.memory.regions[principal and ":maincpu" or ":soundcpu"]
local function copiar(desde, hasta, cuantos)
  for i = 0, cuantos - 1 do rom:write_u8(hasta + i, bytes:byte(desde + i + 1)) end
end
local fija = #bytes - BANCO * BANCOS
copiar(BANCO * BANCOS, 0x10000 - fija, fija)
local mem = maquina.devices[principal and ":maincpu" or ":soundcpu"].spaces["program"]
if principal then
  copiar(0, 0x10000, BANCO * BANCOS)
else
  copiar(0, 0x8000, BANCO)
  -- La principal, a dar vueltas, y un dato en el pestillo del sonido, que nadie lee: la línea IRQ se queda puesta
  local otra = maquina.memory.regions[":maincpu"]
  for a, v in pairs({ [0xFFFE] = 0x80, [0xFFFF] = 0x00, [0x8000] = 0x20, [0x8001] = 0xFE }) do otra:write_u8(a, v) end
  maquina.devices[":maincpu"].spaces["program"]:write_u8(0x380E, 0)
end

local reloj = principal and 3000000 or 1500000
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
SONDA_TAPS[1] = mem:install_write_tap(0x0000, 0x0FFF, "sonda_w", function(o, d)
  if cerrado then return end
  if not inicio and o == 0x0FFE then
    inicio = ciclo()
    sal:write(string.format("inicio %d\n", inicio))
  end
  if o == 0x0FF0 and not principal then copiar((d & 7) * BANCO, 0x8000, BANCO) end
  if inicio then sal:write(string.format("W %04x %02x %d\n", o, d & 0xFF, ciclo() - inicio)) end
  if o == 0x0FFA then cerrar("fin") end
end)
SONDA_TAPS[2] = mem:install_read_tap(0x0000, 0x0FFF, "sonda_r", function(o, d)
  if cerrado or not inicio then return end
  sal:write(string.format("R %04x %02x %d\n", o, d & 0xFF, ciclo() - inicio))
end)
emu.register_frame_done(function()
  n = n + 1
  if n > 300 and not cerrado then cerrar("no termina") end
end)
