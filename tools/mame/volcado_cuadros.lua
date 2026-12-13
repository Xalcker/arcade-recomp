-- Volcado por cuadro de ssriders en MAME, con la misma entrada de prueba de ssrun (la de captura.lua). Vuelca la
-- memoria en cada cuadro y registra las escrituras al sonido con su cuadro. Sirve para localizar el primer cuadro
-- en el que el emulador se separa de MAME y para comparar lo que el juego manda al sonido.
--
-- Variables de entorno (todas opcionales):
--   MAME_SALIDA   carpeta de salida (debe existir; por defecto la carpeta actual)
--   MAME_HASTA    último cuadro; MAME sale al terminarlo (1499)
--   MAME_RAM      0 = no volcar la memoria, solo registrar el sonido (más rápido)   (1)
--   MAME_DESDE    primer cuadro cuya memoria se vuelca (0)
--   MAME_CADA     volcar la memoria solo de un cuadro de cada N (1)
--   MAME_BINARIOS 1 = escribir también cuadro_NNNNN.bin con las memorias completas (0)
--
-- Salidas:
--   resumen.csv        una línea por cuadro: cuadro y suma (Fletcher de 32 bits) de la RAM principal, de la RAM de
--                      sprites, de la paleta y de la RAM del Z80
--   cuadro_NNNNN.bin   (si MAME_BINARIOS=1) RAM principal 0x104000-0x107FFF (16 KB), RAM de sprites 0x180000-0x183FFF
--                      (16 KB), paleta 0x140000-0x140FFF (4 KB) y RAM del Z80 0xF000-0xF7FF (2 KB), en ese orden
--   sonido.log         "cuadro origen dirección valor": M = el 68000 escribe en 0x5C0600-0x5C0605 (latch del K053260 y
--                      disparo de la IRQ del Z80); Z = el Z80 escribe en el YM2151 (0xF800-0xF801), en el K053260
--                      (0xFA00-0xFA2F) o en 0xFC00 (arma el NMI). El cuadro es el que está en curso al escribir.
--   El audio que sale se graba con la opción de MAME -wavwrite archivo.wav
--
-- Ejemplo (desde la carpeta de MAME):
--   set MAME_SALIDA=C:\salida & set MAME_HASTA=1499
--   mame.exe ssriders -rompath RUTA -autoboot_script RUTA\tools\mame\volcado_cuadros.lua -window -nothrottle
--            -skip_gameinfo -seconds_to_run 100 -wavwrite C:\salida\sonido.wav
--
-- Nota técnica: los manejadores que devuelve install_write_tap tienen que quedar en una variable global. Si Lua los
-- recoge como basura, MAME quita el tap sin avisar (parecía que leer memoria los desactivaba; era el recolector).
local salida = os.getenv("MAME_SALIDA") or "."
local desde = tonumber(os.getenv("MAME_DESDE") or "0")
local hasta = tonumber(os.getenv("MAME_HASTA") or "1499")
local cada = tonumber(os.getenv("MAME_CADA") or "1")
local binarios = (os.getenv("MAME_BINARIOS") or "0") == "1"
local volcar_ram = (os.getenv("MAME_RAM") or "1") ~= "0"

local ports = manager.machine.ioport.ports
local function campo(puerto, mascara)
  for _, f in pairs(ports[puerto].fields) do
    if f.mask == mascara then return f end
  end
end
local moneda = campo(":COINS", 0x01)
local p1 = {}
for b = 0, 5 do p1[b] = campo(":P1", 1 << b) end

local pantalla = manager.machine.screens[":screen"]
local cpu = manager.machine.devices[":maincpu"].spaces["program"]
local z80 = manager.machine.devices[":audiocpu"].spaces["program"]

local resumen = io.open(salida .. "/resumen.csv", "w")
resumen:write("cuadro,ram,sprites,paleta,z80\n")
local log = io.open(salida .. "/sonido.log", "w")
local cuadro_actual = 0

TAPS_VOLCADO = {}      -- global a propósito (ver la nota técnica)
local function tap(espacio, ini, fin, nombre, origen)
  TAPS_VOLCADO[#TAPS_VOLCADO + 1] = espacio:install_write_tap(ini, fin, nombre, function(offset, data, mask)
    log:write(string.format("%d %s %06X %04X\n", cuadro_actual, origen, offset, data & 0xFFFF))
    return data
  end)
end
tap(cpu, 0x5C0600, 0x5C0605, "latch68k", "M")
tap(z80, 0xF800, 0xF801, "ym2151", "Z")
tap(z80, 0xFA00, 0xFA2F, "k053260", "Z")
tap(z80, 0xFC00, 0xFC00, "nmi", "Z")

local function leer(espacio, base, tam)
  local t = {}
  for a = base, base + tam - 1 do t[#t + 1] = string.char(espacio:read_u8(a)) end
  return table.concat(t)
end

local function suma(s)
  local a, b = 1, 0
  for i = 1, #s do
    a = (a + s:byte(i)) % 65521
    b = (b + a) % 65521
  end
  return (b << 16) | a
end

local function paso()
  local k = pantalla:frame_number()
  cuadro_actual = k + 1   -- lo que se escriba a partir de ahora ocurre durante el cuadro siguiente
  moneda:set_value((k % 500 >= 100 and k % 500 < 103) and 1 or 0)
  local m = 1 << (((k // 40) * 7 + 1) % 8)
  local pulsado = (k % 40 < 8)
  if k >= 800 and k < 810 then m = 0x10; pulsado = true end
  for b = 0, 5 do p1[b]:set_value((pulsado and (m & (1 << b)) ~= 0) and 1 or 0) end

  if volcar_ram and k >= desde and (k - desde) % cada == 0 then
    local ram = leer(cpu, 0x104000, 0x4000)
    local spr = leer(cpu, 0x180000, 0x4000)
    local pal = leer(cpu, 0x140000, 0x1000)
    local zr = leer(z80, 0xF000, 0x800)
    resumen:write(string.format("%d,%08X,%08X,%08X,%08X\n", k, suma(ram), suma(spr), suma(pal), suma(zr)))
    if binarios then
      local f = io.open(string.format("%s/cuadro_%05d.bin", salida, k), "wb")
      f:write(ram, spr, pal, zr)
      f:close()
    end
  end
  if k >= hasta then
    resumen:close()
    log:close()
    print("volcado terminado en el cuadro", k)
    manager.machine:exit()
  end
end

emu.register_frame_done(function()
  local ok, e = pcall(paso)
  if not ok then print("ERROR", e) end
  io.stdout:flush()
end)
