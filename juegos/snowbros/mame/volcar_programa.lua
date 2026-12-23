-- Snow Bros (G1): vuelca la ventana de ROM del 68000 (0x000000-0x03FFFF) tal como la ve MAME y lee unas direcciones con la
-- API de memoria de MAME, para compararlas con las de snowbroscheck (juegos/snowbros/tools/snowbroscheck.c).
--
--   SNOWBROS_SALIDA     prefijo de los archivos de salida: SALIDA.rom (256 KB) y SALIDA.txt (una línea `leer DIR 16=VVVV 8=VV`
--                       por dirección, con el mismo formato que `snowbroscheck --leer`)
--   SNOWBROS_LECTURAS   direcciones hexadecimales separadas por comas (hay que elegir direcciones sin dispositivo, aunque
--                       caigan entre las de la E/S, como 0x400002 o 0x500006)
--
-- Se corre al empezar (antes de que la CPU ejecute nada): la ROM y las lecturas no dependen del tiempo.
--   mame snowbros -rompath "RUTA/roms/snowbros;RUTA/roms" -video none -sound none -seconds_to_run 1 -autoboot_script volcar_programa.lua
local maquina = manager.machine
local prog = maquina.devices[":maincpu"].spaces["program"]
local salida = assert(os.getenv("SNOWBROS_SALIDA"), "falta SNOWBROS_SALIDA")

local rom = assert(io.open(salida .. ".rom", "wb"))
rom:write(prog:read_range(0x000000, 0x03FFFF, 8))
rom:close()

local txt = assert(io.open(salida .. ".txt", "wb"))
for dir in string.gmatch(os.getenv("SNOWBROS_LECTURAS") or "", "[^,]+") do
  local a = tonumber(dir, 16)
  txt:write(string.format("leer %06x 16=%04x 8=%02x\n", a, prog:read_u16(a), prog:read_u8(a)))
end
txt:write("fin\n")
txt:close()

maquina:exit()
