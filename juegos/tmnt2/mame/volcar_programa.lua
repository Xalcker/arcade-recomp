-- TMNT2 (G1): vuelca la ventana de ROM del 68000 (0x000000-0x0FFFFF) tal como la ve MAME y lee unas direcciones con la
-- API de memoria de MAME, para compararlas con las de tmnt2check (juegos/tmnt2/tools/tmnt2check.c).
--
--   TMNT2_SALIDA     prefijo de los archivos de salida: SALIDA.rom (1 MB) y SALIDA.txt (una línea `leer DIR 16=VVVV 8=VV` por
--                    dirección, con el mismo formato que `tmnt2check --leer`)
--   TMNT2_LECTURAS   direcciones hexadecimales separadas por comas (hay que elegir las que no tienen efectos: nada del
--                    rango de E/S, 0x1C0000-0x1C08FF, 0x5A0000-0x5C07FF ni 0x600000-0x603FFF)
--
-- Se corre al empezar (antes de que la CPU ejecute nada): la ROM y las lecturas no dependen del tiempo.
--   mame tmnt2 -rompath "RUTA/roms/tmnt2;RUTA/roms" -video none -sound none -seconds_to_run 1 -autoboot_script volcar_programa.lua
local maquina = manager.machine
local prog = maquina.devices[":maincpu"].spaces["program"]
local salida = assert(os.getenv("TMNT2_SALIDA"), "falta TMNT2_SALIDA")

local rom = assert(io.open(salida .. ".rom", "wb"))
rom:write(prog:read_range(0x000000, 0x0FFFFF, 8))
rom:close()

local txt = assert(io.open(salida .. ".txt", "wb"))
for dir in string.gmatch(os.getenv("TMNT2_LECTURAS") or "", "[^,]+") do
  local a = tonumber(dir, 16)
  txt:write(string.format("leer %06x 16=%04x 8=%02x\n", a, prog:read_u16(a), prog:read_u8(a)))
end
txt:write("fin\n")
txt:close()

maquina:exit()
