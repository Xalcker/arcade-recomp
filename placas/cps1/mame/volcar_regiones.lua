-- CPS1 (G1): vuelca las regiones de ROM de un set tal como las deja MAME al arrancar, para compararlas con las del cargador
-- (placas/cps1/tools/cps1check.c) byte a byte.
--
--   CPS1_SALIDA     carpeta (ya creada) donde se escriben maincpu.bin, gfx.bin, audiocpu.bin y oki.bin; con la placa QSound, en vez de este,
--                   qsound.bin, dsp.bin y codigo.bin
--   CPS1_LECTURAS   opcional: direcciones hexadecimales separadas por comas, sin efectos (fuera de la E/S), que se leen por
--                   el bus del 68000; salen en lecturas.txt como las de `cps1check --leer`
--   CPS1_RAM        opcional: si está, sondea qué direcciones se comportan como RAM y lo escribe en ram.txt como
--                   `cps1check --ram`
--
-- Además escribe bus.bin: lo que lee el 68000 por el espacio de programa en 0x000000-0x3FFFFF. Es la región maincpu salvo
-- donde un hackeo tiene un chip de protección que contesta otra cosa.
--
-- Las regiones de 16 bits (maincpu) se escriben en el orden del bus: el byte de la dirección par primero.
--   mame SET -rompath "RUTA/roms/sf2;RUTA/roms" -video none -sound none -seconds_to_run 1 -autoboot_script volcar_regiones.lua
--
-- Corre antes de que la CPU ejecute nada, pero después de la preparación del driver: si MAME parchea o reordena la ROM de un
-- set (algunos hackeos), el volcado trae el resultado.
local maquina = manager.machine
local salida = assert(os.getenv("CPS1_SALIDA"), "falta CPS1_SALIDA")

local prog = maquina.devices[":maincpu"].spaces["program"]
local bus = assert(io.open(salida .. "/bus.bin", "wb"))
bus:write(prog:read_range(0x000000, 0x3FFFFF, 8))
bus:close()

local lecturas = os.getenv("CPS1_LECTURAS")
if lecturas then
  local txt = assert(io.open(salida .. "/lecturas.txt", "wb"))
  for dir in string.gmatch(lecturas, "[^,]+") do
    local a = tonumber(dir, 16)
    txt:write(string.format("leer %06x 16=%04x 8=%02x\n", a, prog:read_u16(a), prog:read_u8(a)))
  end
  txt:close()
end

-- Lo que el Z80 de la placa QSound lee como código de instrucción
local codigo = maquina.devices[":audiocpu"].spaces["opcodes"]
if codigo then
  local f = assert(io.open(salida .. "/codigo.bin", "wb"))
  f:write(codigo:read_range(0x0000, 0x7FFF, 8))
  f:close()
end

for _, x in ipairs({ { "maincpu" }, { "gfx" }, { "audiocpu" }, { "oki" }, { "qsound" }, { "dsp", "qsound:dsp" } }) do
  local nombre = x[1]
  local region = maquina.memory.regions[":" .. (x[2] or nombre)]
  if region then
    local f = assert(io.open(salida .. "/" .. nombre .. ".bin", "wb"))
    local trozo = {}
    for i = 0, region.size - 1 do
      trozo[#trozo + 1] = string.char(region:read_u8(i))
      if #trozo == 65536 then
        f:write(table.concat(trozo))
        trozo = {}
      end
    end
    f:write(table.concat(trozo))
    f:close()
  end
end

-- Al final, porque escribe (y restaura) en todo el mapa: una dirección es RAM si devuelve los dos patrones. Se mira por
-- bloques de 256 bytes, en su primera y en su última palabra.
if os.getenv("CPS1_RAM") then
  local function es_ram(a)
    local antes = prog:read_u16(a)
    prog:write_u16(a, 0x55AA)
    local uno = prog:read_u16(a)
    prog:write_u16(a, 0xAA55)
    local dos = prog:read_u16(a)
    prog:write_u16(a, antes)
    return uno == 0x55AA and dos == 0xAA55
  end
  local tramos, ini = {}, nil
  for a = 0x000000, 0x1000000, 0x100 do
    local ram = a < 0x1000000 and es_ram(a) and es_ram(a + 0xFE)
    if ram and not ini then
      ini = a
    elseif not ram and ini then
      tramos[#tramos + 1] = string.format("%06x-%06x", ini, a - 1)
      ini = nil
    end
  end
  local txt = assert(io.open(salida .. "/ram.txt", "wb"))
  txt:write("ram " .. table.concat(tramos, " ") .. "\n")
  txt:close()
end

maquina:exit()
