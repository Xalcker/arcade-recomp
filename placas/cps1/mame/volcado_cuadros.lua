-- Volcado por cuadro de un juego de CPS1 en MAME, con la entrada de prueba de la ficha. Escribe el formato v1 del oráculo
-- (docs/ORACULO.md), el mismo que `<juego>run --dump-frames`; se compara con tools/oraculo/oraculo.py. Sirve para localizar el
-- primer cuadro en el que nuestra placa se separa de MAME.
--
-- Cuadro: cada entrada del 68000 a la IRQ de vblank (nivel 2). No es el fotograma de vídeo: los fotogramas sin IRQ (la
-- prueba de RAM del arranque) no cuentan, y la entrada de prueba sí avanza por fotograma. La muestra se toma cuando el 68000
-- lee el vector (dirección 0x68): el contexto ya está apilado y todavía no corre el manejador.
--
-- Variables de entorno (todas opcionales):
--   MAME_SALIDA    carpeta de salida (debe existir; por defecto la carpeta actual)
--   MAME_VOLCADO   archivo del volcado (por defecto MAME_SALIDA/volcado.txt)
--   MAME_JUEGO     el juego de este repo (sf2, sf2ce, sf2hf o sfzch). Obligatorio con un clon; por defecto, el set
--   MAME_IRQS      cuadros (entradas a la IRQ) tras los que MAME sale (600)
--   MAME_HASTA     último fotograma de vídeo; MAME sale al terminarlo aunque falten cuadros (0 = sin límite)
--   MAME_BINARIOS  1 = escribir también cuadro_NNNNN.bin con la RAM, la RAM de vídeo y la RAM del Z80 completas (0)
--   MAME_SIN_ENTRADA  1 = no tocar las entradas (0)
--   MAME_SEMILLA   semilla de la entrada de P1 (1)
--   MAME_ENTRADA   avanzar = jugar de verdad, como `<juego>run --avanzar` (mame/avanzar.lua; MAME_JUGADORES). Por defecto, la
--                  entrada de la ficha
--
-- Salida:
--   H cuadro ram video zram [tramos]  Adler-32 de la RAM de trabajo 0xFF0000-0xFFFFFF, de la RAM de vídeo
--                                0x900000-0x92FFFF, de la RAM del Z80 0xD000-0xD7FF y de la RAM de trabajo sin las pilas
--                                (las regiones *_sin_pila)
--   W cuadro main dir valor      el 68000 escribe en la E/S (0x800000-0x8001FF)
--   R cuadro main dir valor      el 68000 lee la E/S: las 256 primeras
--   W cuadro audio dir valor     el Z80 escribe en el YM2151, el OKI, el banco o el pin 7 (0xF000-0xF00F)
--
-- Ejemplo (desde la carpeta de MAME):
--   set MAME_SALIDA=C:\salida
--   mame.exe sf2 -rompath "RUTA\roms\sf2;RUTA\roms" -autoboot_script RUTA\placas\cps1\mame\volcado_cuadros.lua -video none
--            -sound none -nothrottle -skip_gameinfo -autoboot_delay 0
--
-- Nota técnica: los manejadores que devuelve install_write_tap tienen que quedar en una variable global. Si Lua los recoge
-- como basura, MAME quita el tap sin avisar.
local salida = os.getenv("MAME_SALIDA") or "."
local ruta = os.getenv("MAME_VOLCADO") or (salida .. "/volcado.txt")
local max_irqs = tonumber(os.getenv("MAME_IRQS") or "600")
local hasta = tonumber(os.getenv("MAME_HASTA") or "0")
local binarios = (os.getenv("MAME_BINARIOS") or "0") == "1"
local sin_entrada = (os.getenv("MAME_SIN_ENTRADA") or "0") == "1"
local semilla = tonumber(os.getenv("MAME_SEMILLA") or "1")
local set = emu.romname()
local juego = os.getenv("MAME_JUEGO") or set

local cpu_dev = manager.machine.devices[":maincpu"]
local cpu = cpu_dev.spaces["program"]
local audio = manager.machine.devices[":audiocpu"].spaces["program"]
local pantalla = manager.machine.screens[":screen"]

-- Lo que guarda la pila de supervisor depende del punto exacto donde llega la IRQ: se dejan fuera de estas regiones los 0x100
-- bytes que quedan bajo el SSP inicial (la misma regla que placas/cps1/src/cps1_oraculo.c)
local SIN_PILA = {}
do
  local cima = cpu:read_u32(0) & 0xFFFFFF
  if cima == 0 then cima = 0x1000000 end
  if cima < 0xFF0100 or cima > 0x1000000 then        -- la pila no está en esta RAM
    SIN_PILA[1] = { "ram_baja_sin_pila", 0xFF0000, 0x10000 }
  else
    SIN_PILA[1] = { "ram_baja_sin_pila", 0xFF0000, cima - 0x100 - 0xFF0000 }
    if cima < 0x1000000 then SIN_PILA[2] = { "ram_alta_sin_pila", cima, 0x1000000 - cima } end
  end
end

-- Los campos de entrada por su nombre en MAME (el CPS Changer tiene Select en vez de monedas)
local campos = {}
for _, tag in ipairs({ ":IN0", ":IN1", ":IN2", ":IN3" }) do
  local puerto = manager.machine.ioport.ports[tag]
  if puerto then
    for nombre, c in pairs(puerto.fields) do campos[nombre] = c end
  end
end
local function campo(...)
  for _, n in ipairs({ ... }) do
    if campos[n] then return campos[n] end
  end
  error("no hay campo " .. table.concat({ ... }, " / "))
end
-- Los juegos de tres botones no tienen los de 4 a 6: la regla de la entrada los elige igual y ahí no pulsan nada
local function opcional(...)
  for _, n in ipairs({ ... }) do
    if campos[n] then return campos[n] end
  end
  return { set_value = function() end }
end
local moneda, start, teclas
local avanzar                    -- MAME_ENTRADA=avanzar: función(k) que pone las entradas
if not sin_entrada and os.getenv("MAME_ENTRADA") == "avanzar" then
  local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
  avanzar = dofile(aqui .. "avanzar.lua")(campos)
end
if not sin_entrada and not avanzar then
  moneda = campo("Coin 1", "P1 Select")
  start = campo("1 Player Start")
  teclas = { campo("P1 Right"), campo("P1 Left"), campo("P1 Down"), campo("P1 Up"),
             campo("P1 Jab Punch", "P1 Button 1"), campo("P1 Strong Punch", "P1 Button 2"),
             campo("P1 Fierce Punch", "P1 Button 3"), opcional("P1 Short Kick", "P1 Button 4"),
             opcional("P1 Forward Kick", "P1 Button 5"), opcional("P1 Roundhouse Kick", "P1 Button 6") }
end

-- "wb": finales de línea LF también en Windows, como pide el formato
local f = assert(io.open(ruta, "wb"))
f:write("# oraculo 1\n")
f:write(string.format("# juego %s\n# set %s\n# emisor mame %s\n", juego, set, emu.app_version()))
f:write(string.format("# irq main %06x\n# hash adler32\n", cpu:read_u32(0x68)))
f:write("# region ram main ff0000 10000\n# region video main 900000 30000\n# region zram audio d000 800\n")
for _, t in ipairs(SIN_PILA) do f:write(string.format("# region %s main %06x %x\n", t[1], t[2], t[3])) end
f:write("# entrada " .. (sin_entrada and "ninguna" or avanzar and "avanzar" or
  "moneda 1 en los fotogramas 100-102 de cada 500, Start 1 en los 130-132 y P1 con la regla de la ficha") .. "\n")
f:write("# observa W main 800000 8001ff\n# observa R main 800000 8001ff primeras 256\n# observa W audio f000 f00f\n")

local cuadro = 0        -- entradas a la IRQ ya tomadas
local vblanks = 0       -- fotogramas de vídeo terminados (solo se anotan en el pie)
local terminado = false
local lecturas = 0

local function fin(motivo)
  if terminado then return end
  terminado = true
  f:write(string.format("# fin cuadros %d fotogramas %d\n", cuadro, vblanks))
  f:close()
  print(string.format("volcado_cuadros.lua: %s; %d cuadros, %d fotogramas en %s", motivo, cuadro, vblanks, ruta))
end

-- Un error dentro de un tap no debe dejar MAME colgado ni el archivo sin cerrar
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

-- El 68000 accede por líneas de byte: el offset es el de la palabra y la máscara dice qué byte (0x00FF = el impar)
local function suceso(tipo, offset, data, mask)
  local dir, valor, ancho = offset, data & 0xFFFF, 4
  if mask == 0x00FF then dir, valor, ancho = offset + 1, data & 0xFF, 2
  elseif mask == 0xFF00 then dir, valor, ancho = offset, (data >> 8) & 0xFF, 2 end
  f:write(string.format("%s %d main %06x %0" .. ancho .. "x\n", tipo, cuadro, dir, valor))
end

TAPS_VOLCADO = {}      -- global a propósito (ver la nota técnica)
TAPS_VOLCADO[1] = cpu:install_write_tap(0x800000, 0x8001FF, "es_w", protegido(function(offset, data, mask)
  if not terminado then suceso("W", offset, data, mask) end
end))
TAPS_VOLCADO[2] = cpu:install_read_tap(0x800000, 0x8001FF, "es_r", protegido(function(offset, data, mask)
  if terminado or lecturas >= 256 then return end
  lecturas = lecturas + 1
  suceso("R", offset, data, mask)
end))

TAPS_VOLCADO[4] = audio:install_write_tap(0xF000, 0xF00F, "son_w", protegido(function(offset, data, mask)
  if not terminado then f:write(string.format("W %d audio %04x %02x\n", cuadro, offset, data & 0xFF)) end
end))

local function leer(base, tam) return cpu:read_range(base, base + tam - 1, 8) end

-- Adler-32 (el de zlib): módulo diferido cada 4096 bytes
local function adler32(s)
  local a, b = 1, 0
  local n = #s
  for i = 1, n, 4096 do
    local t = { s:byte(i, math.min(i + 4095, n)) }
    for k = 1, #t do
      a = a + t[k]
      b = b + a
    end
    a = a % 65521
    b = b % 65521
  end
  return (b << 16) | a
end

-- Punto de muestra: lectura de 16 bits del vector de la IRQ 2 (autovector, 0x68) con el PC en 0x68, que es como ve MAME la
-- entrada a la excepción. Otras lecturas en 0x68 (una suma de comprobación de la ROM, por ejemplo) no cuentan
TAPS_VOLCADO[3] = cpu:install_read_tap(0x68, 0x69, "irq2", protegido(function(offset, data, mask)
  if terminado or mask ~= 0xFFFF or cpu_dev.state["PC"].value ~= 0x68 then return end
  if max_irqs > 0 and cuadro >= max_irqs then
    fin("fin")
    manager.machine:exit()
    return
  end
  cuadro = cuadro + 1
  local ram = leer(0xFF0000, 0x10000)
  local video = leer(0x900000, 0x30000)
  -- La RAM del Z80: MAME junta las dos CPU en el reconocimiento de la IRQ, y aquí se ve como estaba en ese instante
  local zram = audio:read_range(0xD000, 0xD7FF, 8)
  local linea = { string.format("H %d %08x %08x %08x", cuadro, adler32(ram), adler32(video), adler32(zram)) }
  for _, t in ipairs(SIN_PILA) do
    local ini = t[2] - 0xFF0000 + 1
    linea[#linea + 1] = string.format("%08x", adler32(ram:sub(ini, ini + t[3] - 1)))
  end
  f:write(table.concat(linea, " ") .. "\n")
  if binarios then
    local b = assert(io.open(string.format("%s/cuadro_%05d.bin", salida, cuadro), "wb"))
    b:write(ram, video, zram)
    b:close()
  end
end))

local function paso()
  local k = pantalla:frame_number()
  vblanks = vblanks + 1
  if avanzar then
    avanzar(k)
  elseif not sin_entrada then
    -- la entrada que verá el fotograma siguiente: la regla de `<juego>run` (entrada en cps1run.c)
    moneda:set_value((k % 500 >= 100 and k % 500 < 103) and 1 or 0)
    start:set_value((k % 500 >= 130 and k % 500 < 133) and 1 or 0)
    local elegida = (k % 40 < 8) and (((k // 40) * 7 + semilla) % 10) + 1 or 0
    for i, c in ipairs(teclas) do c:set_value(i == elegida and 1 or 0) end
  end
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
