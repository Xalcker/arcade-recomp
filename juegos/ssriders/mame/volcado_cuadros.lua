-- Volcado por cuadro de ssriders en MAME, con la misma entrada de prueba de ssrun (la de captura.lua). Escribe el formato
-- v1 del oráculo (arcade-recomp, docs/ORACULO.md), el mismo que `ssrun --dump-frames`; se compara con
-- arcade-recomp/tools/oraculo/oraculo.py. Sirve para localizar el primer cuadro en el que el emulador se separa de MAME y
-- para comparar lo que el juego manda al sonido.
--
-- Cuadro: cada entrada del 68000 a la IRQ de nivel 4 (la del K052109). No es el cuadro de vídeo de MAME: los fotogramas
-- sin IRQ no cuentan, y la entrada de prueba sí avanza por fotograma de vídeo (como en ssrun). La muestra se toma cuando
-- el 68000 lee el vector (dirección 0x70): el contexto ya está apilado y todavía no corre el manejador, que es el mismo
-- punto en que `ssrun` toma la suya.
--
-- Variables de entorno (todas opcionales):
--   MAME_SALIDA   carpeta de salida (debe existir; por defecto la carpeta actual)
--   MAME_VOLCADO  archivo del volcado (por defecto MAME_SALIDA/volcado.txt)
--   MAME_IRQS     cuadros (entradas a la IRQ) tras los que MAME sale (1500)
--   MAME_HASTA    último fotograma de vídeo; MAME sale al terminarlo aunque falten cuadros (0 = sin límite)
--   MAME_CADA     hash de la memoria en un cuadro de cada N (1; 0 = nunca, solo eventos de sonido)
--   MAME_BINARIOS 1 = escribir también cuadro_NNNNN.bin con las memorias completas (0)
--
-- Salida (formato v1; regiones y observaciones en la cabecera del archivo):
--   H cuadro ram spr pal zram baja alta
--                                Adler-32 de la RAM principal 0x104000-0x107FFF, la RAM de sprites 0x180000-0x183FFF, la
--                                paleta 0x140000-0x140FFF, la RAM del Z80 0xF000-0xF7FF y la RAM principal sin las pilas:
--                                ram_baja_sin_pila 0x104000-0x1049FF y ram_alta_sin_pila 0x104E00-0x107FFF
--                                La RAM del Z80 es la de la hora del vblank, no la de esta lectura: MAME solo avanza el Z80
--                                hasta el límite de cada franja de tiempo, y el vblank (que levanta la IRQ) es uno de esos
--                                límites; `ssrun --dump-frames` toma la suya en ese mismo instante.
--   W cuadro main dir valor     el 68000 escribe en 0x5C0600-0x5C0605 (latch del K053260 y disparo de la IRQ del Z80);
--                                valor de 2 dígitos si es un byte (dir es la del byte), de 4 si es una palabra
--   W cuadro audio dir valor     el Z80 escribe en el YM2151 (0xF800-0xF801), en el K053260 (0xFA00-0xFA2F) o en 0xFC00
--                                (arma el NMI)
--   cuadro_NNNNN.bin             (si MAME_BINARIOS=1) las cuatro memorias en ese orden, al entrar en el cuadro NNNNN
--   El audio que sale se graba con la opción de MAME -wavwrite archivo.wav (sin -sound none: saldría en silencio)
--
-- Ejemplo (desde la carpeta de MAME):
--   set MAME_SALIDA=C:\salida & set MAME_IRQS=1500
--   mame.exe ssriders -rompath RUTA -autoboot_script RUTA\tools\mame\volcado_cuadros.lua -window -nothrottle
--            -skip_gameinfo -seconds_to_run 100 -wavwrite C:\salida\sonido.wav
--
-- Nota técnica: los manejadores que devuelve install_write_tap tienen que quedar en una variable global. Si Lua los
-- recoge como basura, MAME quita el tap sin avisar (parecía que leer memoria los desactivaba; era el recolector).
local salida = os.getenv("MAME_SALIDA") or "."
local ruta = os.getenv("MAME_VOLCADO") or (salida .. "/volcado.txt")
local max_irqs = tonumber(os.getenv("MAME_IRQS") or "1500")
local hasta = tonumber(os.getenv("MAME_HASTA") or "0")
local cada = tonumber(os.getenv("MAME_CADA") or "1")
local binarios = (os.getenv("MAME_BINARIOS") or "0") == "1"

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
local cpu_dev = manager.machine.devices[":maincpu"]
local cpu = cpu_dev.spaces["program"]
local z80 = manager.machine.devices[":audiocpu"].spaces["program"]

-- "wb": finales de línea LF también en Windows, como pide el formato
local f = assert(io.open(ruta, "wb"))
local okv, version = pcall(emu.app_version)
local okn, romname = pcall(emu.romname)
f:write("# oraculo 1\n# juego ssriders\n")
f:write(string.format("# set %s\n# emisor mame %s\n", okn and romname or "ssriders", okv and tostring(version) or ""))
f:write(string.format("# irq main %06x\n# hash adler32\n", (cpu:read_u16(0x70) << 16) | cpu:read_u16(0x72)))
f:write("# region ram main 104000 4000\n# region spr main 180000 4000\n# region pal main 140000 1000\n")
f:write("# region zram audio f000 800\n")
-- Las dos pilas del 68000 (USP en 0x104C00 y SSP en 0x104E00, 0x200 bytes cada una) dependen del punto exacto donde llega
-- la IRQ: se dejan fuera de estas dos regiones, que son el resto de la RAM principal.
f:write("# region ram_baja_sin_pila main 104000 a00\n# region ram_alta_sin_pila main 104e00 3200\n")
f:write("# nota las pilas (USP 104c00 y SSP 104e00, 200 bytes cada una) quedan fuera de las dos regiones *_sin_pila: "
  .. "dependen del punto exacto donde llega la IRQ\n")
f:write("# observa W main 5c0600 5c0605\n# observa W audio f800 f801\n# observa W audio fa00 fa2f\n")
f:write("# observa W audio fc00 fc00\n")

local cuadro = 0        -- entradas a la IRQ ya tomadas
local vblanks = 0       -- fotogramas de vídeo terminados (solo se anotan en el pie)
local terminado = false

local function fin(motivo)
  if terminado then return end
  terminado = true
  f:write(string.format("# fin cuadros %d fotogramas %d\n", cuadro, vblanks))
  f:close()
  print(string.format("volcado_cuadros.lua: %s; %d cuadros, %d fotogramas en %s", motivo, cuadro, vblanks, ruta))
end

-- Un error dentro de un tap no debe dejar MAME colgado ni el archivo sin cerrar.
local function protegido(fn)
  return function(...)
    local ok, e = pcall(fn, ...)
    if not ok then
      print("volcado_cuadros.lua: ERROR " .. tostring(e))
      fin("error")
      manager.machine:exit()
    end
  end
end

TAPS_VOLCADO = {}      -- global a propósito (ver la nota técnica)
local function tap_w(espacio, ini, fin_, nombre, fn)
  TAPS_VOLCADO[#TAPS_VOLCADO + 1] = espacio:install_write_tap(ini, fin_, nombre, protegido(fn))
end

-- El 68000 escribe por líneas de byte: el offset es el de la palabra y la máscara dice qué byte (0x00FF = el impar)
tap_w(cpu, 0x5C0600, 0x5C0605, "latch68k", function(offset, data, mask)
  if terminado then return end
  local dir, valor, ancho = offset, data & 0xFFFF, 4
  if mask == 0x00FF then dir, valor, ancho = offset + 1, data & 0xFF, 2
  elseif mask == 0xFF00 then dir, valor, ancho = offset, (data >> 8) & 0xFF, 2 end
  f:write(string.format("W %d main %06x %0" .. ancho .. "x\n", cuadro, dir, valor))
end)
local function z(offset, data)
  if terminado then return end
  f:write(string.format("W %d audio %04x %02x\n", cuadro, offset & 0xFFFF, data & 0xFF))
end
tap_w(z80, 0xF800, 0xF801, "ym2151", z)
tap_w(z80, 0xFA00, 0xFA2F, "k053260", z)
tap_w(z80, 0xFC00, 0xFC00, "nmi", z)

-- Lectura de una región como cadena (read_range si esta MAME lo tiene; si no, byte a byte)
local function leer(espacio, base, tam)
  local ok, s = pcall(espacio.read_range, espacio, base, base + tam - 1, 8)
  if ok and type(s) == "string" and #s == tam then return s end
  local t = {}
  for a = base, base + tam - 1 do t[#t + 1] = string.char(espacio:read_u8(a)) end
  return table.concat(t)
end

-- Adler-32 (el «Fletcher de 32 bits» de los scripts anteriores): módulo diferido cada 5552 bytes, como zlib
local function adler32(s)
  local a, b = 1, 0
  local n = #s
  local i = 1
  while i <= n do
    local j = math.min(i + 5551, n)
    for k = i, j do
      a = a + s:byte(k)
      b = b + a
    end
    a = a % 65521
    b = b % 65521
    i = j + 1
  end
  return (b << 16) | a
end

-- Punto de muestra: lectura de 16 bits del vector de la IRQ 4 (autovector, 0x70) con el PC en 0x70, que es como ve MAME
-- la entrada a la excepción. Hay otras lecturas en 0x70 que no son la IRQ (por ejemplo, un bucle de suma de comprobación
-- de la ROM que lee bytes), y esas no cuentan.
TAPS_VOLCADO[#TAPS_VOLCADO + 1] = cpu:install_read_tap(0x70, 0x71, "irq4", protegido(function(offset, data, mask)
  if terminado or mask ~= 0xFFFF or cpu_dev.state["PC"].value ~= 0x70 then return end
  if max_irqs > 0 and cuadro >= max_irqs then
    fin("fin")
    manager.machine:exit()
    return
  end
  cuadro = cuadro + 1
  if cada > 0 and cuadro % cada == 0 then
    local ram = leer(cpu, 0x104000, 0x4000)
    local spr = leer(cpu, 0x180000, 0x4000)
    local pal = leer(cpu, 0x140000, 0x1000)
    local zr = leer(z80, 0xF000, 0x800)
    f:write(string.format("H %d %08x %08x %08x %08x %08x %08x\n", cuadro, adler32(ram), adler32(spr), adler32(pal), adler32(zr),
      adler32(ram:sub(1, 0xA00)), adler32(ram:sub(0xE00 + 1))))
    if binarios then
      local b = io.open(string.format("%s/cuadro_%05d.bin", salida, cuadro), "wb")
      b:write(ram, spr, pal, zr)
      b:close()
    end
  end
end))

local function paso()
  local k = pantalla:frame_number()
  vblanks = vblanks + 1
  -- entrada que verá el fotograma siguiente (la misma regla que ssrun y captura.lua)
  moneda:set_value((k % 500 >= 100 and k % 500 < 103) and 1 or 0)
  local m = 1 << (((k // 40) * 7 + 1) % 8)
  local pulsado = (k % 40 < 8)
  if k >= 800 and k < 810 then m = 0x10; pulsado = true end
  for b = 0, 5 do p1[b]:set_value((pulsado and (m & (1 << b)) ~= 0) and 1 or 0) end
  if hasta > 0 and k >= hasta then
    fin("fin")
    manager.machine:exit()
  end
end

emu.register_frame_done(function()
  local ok, e = pcall(paso)
  if not ok then print("ERROR", e) end
  io.stdout:flush()
end)
TAPS_VOLCADO.parar = emu.add_machine_stop_notifier(function() fin("fin") end)
