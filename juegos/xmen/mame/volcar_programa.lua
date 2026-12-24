-- X-Men (G1): vuelca la ventana de ROM del 68000 (0x000000-0x0FFFFF) tal como la ve MAME, las regiones de ROM y unas
-- lecturas con la API de memoria de MAME, para compararlas con las de xmencheck (juegos/xmen/tools/xmencheck.c).
--
--   XMEN_SALIDA     prefijo de los archivos de salida: SALIDA.rom (1 MB, la ventana del 68000), SALIDA.zrom, SALIDA.tiles,
--                   SALIDA.sprites, SALIDA.pcm (las regiones de ROM) y SALIDA.txt (una línea `leer DIR 16=VVVV 8=VV` por
--                   dirección, con el mismo formato que `xmencheck --leer`)
--   XMEN_LECTURAS   direcciones hexadecimales separadas por comas (sin dispositivo)
--   XMEN_REGIONES   1: vuelca también las regiones de ROM (unos 9 MB); sin ella, solo la ventana del 68000 y las lecturas
--
-- Se corre al empezar (antes de que la CPU ejecute nada): la ROM y las lecturas no dependen del tiempo.
--   mame xmen -rompath "RUTA/roms/xmen;RUTA/roms" -video none -sound none -seconds_to_run 1 -autoboot_delay 0
--        -autoboot_script volcar_programa.lua
local maquina = manager.machine
local prog = maquina.devices[":maincpu"].spaces["program"]
local salida = assert(os.getenv("XMEN_SALIDA"), "falta XMEN_SALIDA")

local rom = assert(io.open(salida .. ".rom", "wb"))
rom:write(prog:read_range(0x000000, 0x0FFFFF, 8))
rom:close()

local function volcar_region(etiqueta, ruta)
  local r = assert(maquina.memory.regions[etiqueta], "falta la región " .. etiqueta)
  local f = assert(io.open(ruta, "wb"))
  local bloque = {}
  for i = 0, r.size - 1, 4096 do
    local n = math.min(4096, r.size - i)
    for j = 0, n - 1 do bloque[j + 1] = r:read_u8(i + j) end
    f:write(string.char(table.unpack(bloque, 1, n)))
  end
  f:close()
end

if os.getenv("XMEN_REGIONES") == "1" then
  volcar_region(":audiocpu", salida .. ".zrom")
  volcar_region(":k052109", salida .. ".tiles")
  volcar_region(":k053246", salida .. ".sprites")
  volcar_region(":k054539", salida .. ".pcm")
end

local txt = assert(io.open(salida .. ".txt", "wb"))
for dir in string.gmatch(os.getenv("XMEN_LECTURAS") or "", "[^,]+") do
  local a = tonumber(dir, 16)
  txt:write(string.format("leer %06x 16=%04x 8=%02x\n", a, prog:read_u16(a), prog:read_u8(a)))
end
txt:write("fin\n")
txt:close()

maquina:exit()
