-- Volcado por cuadro de tmnt2 (y de sus clones) en MAME, con la entrada de prueba de la ficha. Escribe el formato v1 del
-- oráculo (docs/ORACULO.md), el mismo que `tmnt2run --dump-frames`; se compara con tools/oraculo/oraculo.py. Sirve para
-- localizar el primer cuadro en el que el emulador se separa de MAME.
--
-- Cuadro: cada entrada del 68000 a la IRQ de nivel 4 (la del K052109). No es el fotograma de vídeo de MAME: los fotogramas sin
-- IRQ no cuentan, y la entrada de prueba sí avanza por fotograma de vídeo. La muestra se toma cuando el 68000 lee el vector
-- (dirección 0x70): el contexto ya está apilado y todavía no corre el manejador.
--
-- Variables de entorno (todas opcionales):
--   MAME_SALIDA    carpeta de salida (debe existir; por defecto la carpeta actual)
--   MAME_VOLCADO   archivo del volcado (por defecto MAME_SALIDA/volcado.txt)
--   MAME_IRQS      cuadros (entradas a la IRQ) tras los que MAME sale (1500)
--   MAME_HASTA     último fotograma de vídeo; MAME sale al terminarlo aunque falten cuadros (0 = sin límite)
--   MAME_CADA      hash de la memoria en un cuadro de cada N (1; 0 = nunca)
--   MAME_BINARIOS  1 = escribir también cuadro_NNNNN.bin con las memorias completas (0)
--   MAME_SIN_ENTRADA  1 = no tocar las entradas (sin monedas ni botones) (0)
--   MAME_ENTRADA   ficha (por defecto: la de la ficha, P1 sola), azar o avanzar: las mismas reglas que `tmnt2run --juego` y `--avanzar`
--   MAME_JUGADORES N jugadores (con azar o avanzar), cada uno con su moneda (1; no puede pasar de los que tiene el set)
--   MAME_SEMILLA   semilla de la entrada (1)
--
-- Salida (formato v1; regiones y observaciones en la cabecera del archivo):
--   H cuadro ram spr pal zram baja media alta   Adler-32 de la RAM principal 0x104000-0x107FFF, la RAM de sprites 0x180000-0x183FFF,
--                                la paleta 0x140000-0x140FFF, la RAM del Z80 0xF000-0xF7FF y la RAM principal sin el contexto de la
--                                CPU interrumpida (las regiones *_sin_pila, ver la cabecera). La RAM del Z80 es la de la hora de
--                                esta lectura del vector, que en MAME es la del vblank: el Z80 solo avanza hasta el límite de cada
--                                franja de tiempo, y el vblank (que levanta la IRQ) es uno de esos límites (docs/ORACULO.md)
--   W cuadro main dir valor      el 68000 escribe en 0x5C0600-0x5C0605 (K053260 y disparo de la IRQ del Z80), en 0x1C0200
--                                (EEPROM y control de vídeo) o en 0x1C0300 (monedas y control)
--   W cuadro audio dir valor     el Z80 escribe en el YM2151 (0xF800-0xF801), en el K053260 (0xFA00-0xFA2F) o en 0xFC00 (arma el NMI)
--   R cuadro main dir valor      el 68000 lee 0x1C0100-0x1C0103 (monedas y EEPROM): las 64 primeras
-- Con MAME_BINARIOS=1, cuadro_NNNNN.bin lleva las cuatro memorias (RAM, sprites, paleta y RAM del Z80), en ese orden.
-- El audio que sale se graba con la opción de MAME -wavwrite archivo.wav (sin -sound none: saldría en silencio); se compara con el de
-- `tmnt2run --wav` con `oraculo.py audio`.
--
-- Ejemplo (desde la carpeta de MAME; el padre y los clones, en subcarpetas, como en las pruebas):
--   set MAME_SALIDA=C:\salida & set MAME_IRQS=1500
--   mame.exe tmnt2 -rompath "RUTA\roms\tmnt2;RUTA\roms" -autoboot_script RUTA\juegos\tmnt2\mame\volcado_cuadros.lua -video none
--            -sound none -nothrottle -skip_gameinfo -seconds_to_run 100          (con -wavwrite C:\salida\sonido.wav, sin -sound none)
--
-- Nota técnica: los manejadores que devuelve install_write_tap tienen que quedar en una variable global. Si Lua los recoge
-- como basura, MAME quita el tap sin avisar.
local salida = os.getenv("MAME_SALIDA") or "."
local ruta = os.getenv("MAME_VOLCADO") or (salida .. "/volcado.txt")
local max_irqs = tonumber(os.getenv("MAME_IRQS") or "1500")
local hasta = tonumber(os.getenv("MAME_HASTA") or "0")
local cada = tonumber(os.getenv("MAME_CADA") or "1")
local binarios = (os.getenv("MAME_BINARIOS") or "0") == "1"
local sin_entrada = (os.getenv("MAME_SIN_ENTRADA") or "0") == "1"

local modo_entrada = os.getenv("MAME_ENTRADA") or "ficha"
assert(modo_entrada == "ficha" or modo_entrada == "azar" or modo_entrada == "avanzar", "MAME_ENTRADA: ficha, azar o avanzar")
local n_jug = tonumber(os.getenv("MAME_JUGADORES") or "1")
local semilla = tonumber(os.getenv("MAME_SEMILLA") or "1")

local ports = manager.machine.ioport.ports
local function campo(puerto, mascara)
  for _, f in pairs(ports[puerto].fields) do
    if f.mask == mascara then return f end
  end
end
-- las monedas 1-4 (bits 0-3) y los puertos de P1-P4 (bits 0-7: direcciones, botones 1 y 2 y, si el set lo trae, Start). Los campos que
-- el set no tiene quedan en nil
local monedas, puertos = {}, {}
for j = 0, 3 do
  monedas[j] = campo(":COINS", 1 << j)
  puertos[j] = {}
  for b = 0, 7 do puertos[j][b] = campo(":P" .. (j + 1), 1 << b) end
end
local moneda = monedas[0]
local p1 = puertos[0]
local con_start = p1[7] ~= nil
local set_jugadores = puertos[2][0] and 4 or 2
assert(n_jug >= 1 and n_jug <= set_jugadores, "MAME_JUGADORES va de 1 a " .. set_jugadores .. " en este set")
assert(n_jug == 1 or modo_entrada ~= "ficha", "MAME_JUGADORES necesita MAME_ENTRADA=azar o avanzar")

local pantalla = manager.machine.screens[":screen"]
local cpu_dev = manager.machine.devices[":maincpu"]
local cpu = cpu_dev.spaces["program"]
local z80 = manager.machine.devices[":audiocpu"].spaces["program"]

-- "wb": finales de línea LF también en Windows, como pide el formato
local f = assert(io.open(ruta, "wb"))
local okv, version = pcall(emu.app_version)
local okn, romname = pcall(emu.romname)
f:write("# oraculo 1\n# juego tmnt2\n")
f:write(string.format("# set %s\n# emisor mame %s\n", okn and romname or "tmnt2", okv and tostring(version) or ""))
f:write(string.format("# irq main %06x\n# hash adler32\n", (cpu:read_u16(0x70) << 16) | cpu:read_u16(0x72)))
f:write("# region ram main 104000 4000\n# region spr main 180000 4000\n# region pal main 140000 1000\n# region zram audio f000 800\n")
-- Las pilas del 68000 y los registros que guarda el manejador de la IRQ dependen del punto exacto donde llega: se dejan fuera de
-- estas tres regiones, que son el resto de la RAM principal. Dónde están se midió volcando la RAM entera en cada IRQ
-- (MAME_BINARIOS=1) en MAME y en tmnt2run y viendo qué bytes difieren (ver la ficha, «Regiones del oráculo»): USP en 0x104900 y
-- SSP en 0x104b00, con 0x200 bytes cada una, y los registros guardados con MOVEM.L en 0x104440-0x10447b.
f:write("# region ram_baja_sin_pila main 104000 440\n# region ram_media_sin_pila main 10447c 284\n")
f:write("# region ram_alta_sin_pila main 104b00 3500\n")
f:write("# nota las pilas (USP 104900 y SSP 104b00, 200 bytes cada una) y los registros que guarda el manejador de la IRQ "
  .. "(104440-10447b) quedan fuera de las tres regiones *_sin_pila: dependen del punto exacto donde llega la IRQ\n")
local texto_entrada = "moneda 1 en los fotogramas 100-102 de cada 500, P1 con la regla de la ficha"
if modo_entrada ~= "ficha" then texto_entrada = string.format("%s, %d jugadores, semilla %d", modo_entrada, n_jug, semilla) end
f:write("# entrada " .. (sin_entrada and "ninguna" or texto_entrada) .. "\n")
f:write("# observa W main 5c0600 5c0605\n# observa W main 1c0200 1c0201\n# observa W main 1c0300 1c0301\n")
f:write("# observa W audio f800 f801\n# observa W audio fa00 fa2f\n# observa W audio fc00 fc00\n")
f:write("# observa R main 1c0100 1c0103 primeras 64\n")

local cuadro = 0        -- entradas a la IRQ ya tomadas
local vblanks = 0       -- fotogramas de vídeo terminados (solo se anotan en el pie)
local terminado = false
local lecturas = 0      -- de las 64 primeras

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
local function w68(offset, data, mask)
  if terminado then return end
  local dir, valor, ancho = offset, data & 0xFFFF, 4
  if mask == 0x00FF then dir, valor, ancho = offset + 1, data & 0xFF, 2
  elseif mask == 0xFF00 then dir, valor, ancho = offset, (data >> 8) & 0xFF, 2 end
  f:write(string.format("W %d main %06x %0" .. ancho .. "x\n", cuadro, dir, valor))
end
tap_w(cpu, 0x5C0600, 0x5C0605, "latch68k", w68)
tap_w(cpu, 0x1C0200, 0x1C0201, "eeprom_w", w68)
tap_w(cpu, 0x1C0300, 0x1C0301, "ctl_w", w68)

-- El Z80 escribe por bytes: el offset es la dirección
local function z(offset, data)
  if terminado then return end
  f:write(string.format("W %d audio %04x %02x\n", cuadro, offset & 0xFFFF, data & 0xFF))
end
tap_w(z80, 0xF800, 0xF801, "ym2151", z)
tap_w(z80, 0xFA00, 0xFA2F, "k053260", z)
tap_w(z80, 0xFC00, 0xFC00, "nmi", z)

-- Lecturas de las monedas y de la EEPROM (las 64 primeras, para el estado inicial)
TAPS_VOLCADO[#TAPS_VOLCADO + 1] = cpu:install_read_tap(0x1C0100, 0x1C0103, "estado_r", protegido(function(offset, data, mask)
  if terminado or lecturas >= 64 then return end
  lecturas = lecturas + 1
  local dir, valor, ancho = offset, data & 0xFFFF, 4
  if mask == 0x00FF then dir, valor, ancho = offset + 1, data & 0xFF, 2
  elseif mask == 0xFF00 then dir, valor, ancho = offset, (data >> 8) & 0xFF, 2 end
  f:write(string.format("R %d main %06x %0" .. ancho .. "x\n", cuadro, dir, valor))
end))

-- Lectura de una región como cadena (read_range si esta MAME lo tiene; si no, byte a byte)
local function leer(espacio, base, tam)
  local ok, s = pcall(espacio.read_range, espacio, base, base + tam - 1, 8)
  if ok and type(s) == "string" and #s == tam then return s end
  local t = {}
  for a = base, base + tam - 1 do t[#t + 1] = string.char(espacio:read_u8(a)) end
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
-- entrada a la excepción. Otras lecturas en 0x70 que no son la IRQ (un bucle de suma de comprobación de la ROM que lee
-- bytes, por ejemplo) no cuentan.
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
    f:write(string.format("H %d %08x %08x %08x %08x %08x %08x %08x\n", cuadro, adler32(ram), adler32(spr), adler32(pal), adler32(zr),
      adler32(ram:sub(1, 0x440)), adler32(ram:sub(0x47C + 1, 0x47C + 0x284)), adler32(ram:sub(0xB00 + 1))))
    if binarios then
      local b = io.open(string.format("%s/cuadro_%05d.bin", salida, cuadro), "wb")
      b:write(ram, spr, pal, zr)
      b:close()
    end
  end
end))

-- Las dos entradas de tmnt2run (mando_al_azar y mando_de_avanzar de tools/tmnt2run.c): k es el fotograma, j el jugador (0-3)
local START = con_start and 0x80 or 0

local function entrada_azar(k, j)
  if k >= 800 and k < 810 then return 0x10 | START end
  if k < 810 then return 0 end
  local r = ((k // 12) * 2654435761 + semilla + j * 977) & 0xFFFFFFFF
  r = r ~ (r >> 15)
  r = (r * 2246822519) & 0xFFFFFFFF
  r = r ~ (r >> 13)
  local m = 1 << (r & 3)
  if r & 0x100 ~= 0 then m = m | (1 << ((r >> 4) & 3)) end
  if k % 6 < 3 then m = m | 0x10 end
  if (r >> 9) & 1 ~= 0 and k % 24 < 10 then m = m | 0x20 end
  if con_start and (r >> 12) & 1 ~= 0 and k % 300 < 5 then m = m | 0x80 end
  return m
end

local function entrada_avanzar(k, j)
  if k >= 800 and k < 810 then return 0x10 | START end
  if k < 810 then return 0 end
  local f = k + j * 37 + (semilla - 1) * 11
  local m = (f % 240 >= 200 and f % 240 < 220) and 0x01 or 0x02
  if f % 8 < 4 then m = m | 0x10 end
  if f % 90 < 6 then m = m | 0x20 end
  if (f // 45) % 4 == 1 then m = m | 0x04
  elseif (f // 45) % 4 == 3 then m = m | 0x08 end
  if con_start and f % 300 < 5 then m = m | 0x80 end
  return m
end

local function paso()
  local k = pantalla:frame_number()
  vblanks = vblanks + 1
  if not sin_entrada then
    -- entrada que verá el fotograma siguiente (la regla de ssrun y de captura.lua de Sunset): una moneda por jugador en los
    -- fotogramas 100-102 de cada 500
    local hay_moneda = (k % 500 >= 100 and k % 500 < 103) and 1 or 0
    for j = 0, n_jug - 1 do monedas[j]:set_value(hay_moneda) end
    if modo_entrada == "ficha" then
      local m = 1 << (((k // 40) * 7 + semilla) % 8)
      local pulsado = (k % 40 < 8)
      if k >= 800 and k < 810 then m = 0x10; pulsado = true end
      for b = 0, 5 do p1[b]:set_value((pulsado and (m & (1 << b)) ~= 0) and 1 or 0) end
    else
      local regla = modo_entrada == "azar" and entrada_azar or entrada_avanzar
      for j = 0, n_jug - 1 do
        local m = regla(k, j)
        for b = 0, 7 do
          if puertos[j][b] then puertos[j][b]:set_value((m & (1 << b)) ~= 0 and 1 or 0) end
        end
      end
    end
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
