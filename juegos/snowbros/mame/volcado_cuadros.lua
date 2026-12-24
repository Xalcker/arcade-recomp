-- Volcado por cuadro de snowbros (y de sus clones) en MAME, con la entrada de prueba de la ficha. Escribe el formato v1 del
-- oráculo (docs/ORACULO.md), el mismo que `snowbrosrun --dump-frames`; se compara con tools/oraculo/oraculo.py.
--
-- Cuadro: cada entrada del 68000 a la IRQ de nivel 4 (línea 32 del cuadro). La muestra se toma cuando el 68000 lee el vector
-- (dirección 0x70): el contexto ya está apilado y todavía no corre el manejador.
--
-- Variables de entorno (todas opcionales):
--   MAME_SALIDA       carpeta de salida (debe existir; por defecto la carpeta actual)
--   MAME_VOLCADO      archivo del volcado (por defecto MAME_SALIDA/volcado.txt)
--   MAME_IRQS         cuadros (entradas a la IRQ) tras los que MAME sale (1500)
--   MAME_BINARIOS     1 = escribir también cuadro_NNNNN.bin con la RAM, la paleta y los sprites (0)
--   MAME_SIN_ENTRADA  1 = no tocar las entradas (sin monedas ni botones) (0)
--   MAME_SEMILLA      semilla de la entrada (1)
--
-- Ejemplo (el padre y los clones, en subcarpetas, como en las pruebas):
--   mame snowbros -rompath "RUTA/roms/snowbros;RUTA/roms" -autoboot_script volcado_cuadros.lua -video none -sound none
--        -nothrottle -skip_gameinfo -seconds_to_run 100
--
-- Nota técnica: los manejadores que devuelve install_write_tap tienen que quedar en una variable global. Si Lua los recoge
-- como basura, MAME quita el tap sin avisar.
local salida = os.getenv("MAME_SALIDA") or "."
local ruta = os.getenv("MAME_VOLCADO") or (salida .. "/volcado.txt")
local max_irqs = tonumber(os.getenv("MAME_IRQS") or "1500")
local binarios = (os.getenv("MAME_BINARIOS") or "0") == "1"
local sin_entrada = (os.getenv("MAME_SIN_ENTRADA") or "0") == "1"
local semilla = tonumber(os.getenv("MAME_SEMILLA") or "1")

local maquina = manager.machine
local ports = maquina.ioport.ports
local function campo(puerto, mascara)
  for _, f in pairs(ports[puerto].fields) do
    if f.mask == mascara then return f end
  end
end
local moneda = campo(":SYSTEM", 0x0400)
local start = campo(":SYSTEM", 0x0100)
local p1 = {}                               -- arriba, abajo, izquierda, derecha, B1, B2 y B3 (bits 8-14 de DSW1)
for b = 0, 6 do p1[b] = campo(":DSW1", 0x100 << b) end

local pantalla = maquina.screens[":screen"]
local cpu_dev = maquina.devices[":maincpu"]
local cpu = cpu_dev.spaces["program"]
local z80_dev = maquina.devices[":soundcpu"]
local z80_mem = z80_dev.spaces["program"]
local z80_es = z80_dev.spaces["io"]

-- "wb": finales de línea LF también en Windows, como pide el formato
local f = assert(io.open(ruta, "wb"))
local okv, version = pcall(emu.app_version)
local okn, romname = pcall(emu.romname)
f:write("# oraculo 1\n# juego snowbros\n")
f:write(string.format("# set %s\n# emisor mame %s\n", okn and romname or "snowbros", okv and tostring(version) or ""))
f:write(string.format("# irq main %06x\n# hash adler32\n", (cpu:read_u16(0x70) << 16) | cpu:read_u16(0x72)))
f:write("# region ram main 100000 4000\n# region pal main 600000 200\n# region spr main 700000 2000\n")
f:write("# region zram audio 8000 800\n# region ram_sin_pila main 100000 3e00\n")
f:write("# entrada " .. (sin_entrada and "ninguna" or
  "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha") .. "\n")
f:write("# observa W main 300000 300001\n# observa W main 400000 400001\n# observa W main 800000 a00001\n")
f:write("# observa W audio 0002 0004\n")
f:write("# observa R main 300000 300001\n# observa R main 500000 500005 primeras 64\n")

local cuadro = 0        -- entradas a la IRQ de nivel 4 ya tomadas
local vblanks = 0       -- fotogramas de vídeo terminados (solo se anotan en el pie)
local terminado = false
local lecturas = 0      -- de las 64 primeras de los puertos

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

-- El 68000 accede por líneas de byte: el offset es el de la palabra y la máscara dice qué byte (0x00FF = el impar)
local function anotar(tipo, offset, data, mask)
  local dir, valor, ancho = offset, data & 0xFFFF, 4
  if mask == 0x00FF then dir, valor, ancho = offset + 1, data & 0xFF, 2
  elseif mask == 0xFF00 then dir, valor, ancho = offset, (data >> 8) & 0xFF, 2 end
  f:write(string.format("%s %d main %06x %0" .. ancho .. "x\n", tipo, cuadro, dir, valor))
end
local function tap_w(ini, fin_, nombre)
  TAPS_VOLCADO[#TAPS_VOLCADO + 1] = cpu:install_write_tap(ini, fin_, nombre, protegido(function(offset, data, mask)
    if not terminado then anotar("W", offset, data, mask) end
  end))
end
tap_w(0x300000, 0x300001, "latch_w")
tap_w(0x400000, 0x400001, "volteo")
tap_w(0x800000, 0x800001, "ack4")
tap_w(0x900000, 0x900001, "ack3")
tap_w(0xA00000, 0xA00001, "ack2")

TAPS_VOLCADO[#TAPS_VOLCADO + 1] = cpu:install_read_tap(0x300000, 0x300001, "latch_r", protegido(function(offset, data, mask)
  if not terminado then anotar("R", offset, data, mask) end
end))
TAPS_VOLCADO[#TAPS_VOLCADO + 1] = cpu:install_read_tap(0x500000, 0x500005, "puertos", protegido(function(offset, data, mask)
  if terminado or lecturas >= 64 then return end
  lecturas = lecturas + 1
  anotar("R", offset, data, mask)
end))

-- Lo que el Z80 escribe en el YM3812 (puertos 2 y 3) y en el latch (puerto 4)
TAPS_VOLCADO[#TAPS_VOLCADO + 1] = z80_es:install_write_tap(0x02, 0x04, "z80_es", protegido(function(offset, data, mask)
  if not terminado then f:write(string.format("W %d audio %04x %02x\n", cuadro, offset & 0xFF, data & 0xFF)) end
end))

-- Lectura de una región como cadena (read_range si esta MAME lo tiene; si no, byte a byte)
local function leer(base, tam)
  local ok, s = pcall(cpu.read_range, cpu, base, base + tam - 1, 8)
  if ok and type(s) == "string" and #s == tam then return s end
  local t = {}
  for a = base, base + tam - 1 do t[#t + 1] = string.char(cpu:read_u8(a)) end
  return table.concat(t)
end

-- Adler-32 (el de zlib): módulo diferido cada 5552 bytes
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

-- Punto de muestra: lectura de 16 bits del vector de la IRQ 4 (autovector, 0x70) con el PC en 0x70, que es como ve MAME la
-- entrada a la excepción. Otras lecturas en 0x70 que no son la IRQ no cuentan.
TAPS_VOLCADO[#TAPS_VOLCADO + 1] = cpu:install_read_tap(0x70, 0x71, "irq4", protegido(function(offset, data, mask)
  if terminado or mask ~= 0xFFFF or cpu_dev.state["PC"].value ~= 0x70 then return end
  if max_irqs > 0 and cuadro >= max_irqs then
    fin("fin")
    manager.machine:exit()
    return
  end
  cuadro = cuadro + 1
  local ram = leer(0x100000, 0x4000)
  local pal = leer(0x600000, 0x200)
  local spr = leer(0x700000, 0x2000)
  local zt = {}
  for a = 0x8000, 0x87FF do zt[#zt + 1] = string.char(z80_mem:read_u8(a)) end
  local zram = table.concat(zt)
  f:write(string.format("H %d %08x %08x %08x %08x %08x\n", cuadro, adler32(ram), adler32(pal), adler32(spr),
    adler32(zram), adler32(ram:sub(1, 0x3E00))))
  if binarios then
    local b = io.open(string.format("%s/cuadro_%05d.bin", salida, cuadro), "wb")
    b:write(ram, pal, spr, zram)
    b:close()
  end
end))

-- La entrada de la ficha (la misma que entrada() de tools/snowbrosrun.c): k es el fotograma, contado desde 0
local function entrada(k)
  moneda:set_value((k % 500 >= 300 and k % 500 < 303) and 1 or 0)
  start:set_value((k % 500 >= 330 and k % 500 < 333) and 1 or 0)
  local b = ((k // 40) * 7 + semilla) % 8
  for i = 0, 6 do p1[i]:set_value((k % 40 < 8 and i == b) and 1 or 0) end
end

emu.register_frame_done(function()
  local ok, e = pcall(function()
    vblanks = vblanks + 1
    -- MAME llama a frame_done al empezar el vblank: lo que se ponga aquí lo ve el fotograma siguiente
    if not sin_entrada then entrada(pantalla:frame_number() + 1) end
  end)
  if not ok then print("ERROR", e) end
end)
TAPS_VOLCADO.parar = emu.add_machine_stop_notifier(function() fin("fin") end)
