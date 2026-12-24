-- Volcado por cuadro de xmen (y de sus clones) en MAME, con la entrada de prueba de la ficha. Escribe el formato v1 del
-- oráculo (docs/ORACULO.md), el mismo que `xmenrun --dump-frames`; se compara con tools/oraculo/oraculo.py.
--
-- Cuadro: cada entrada del 68000 a la IRQ de nivel 3 (inicio del vblank). La muestra se toma cuando el 68000 lee el vector
-- (dirección 0x6C): el contexto ya está apilado y todavía no corre el manejador.
--
-- Variables de entorno (todas opcionales):
--   MAME_SALIDA       carpeta de salida (debe existir; por defecto la carpeta actual)
--   MAME_VOLCADO      archivo del volcado (por defecto MAME_SALIDA/volcado.txt)
--   MAME_IRQS         cuadros (entradas a la IRQ) tras los que MAME sale (1500)
--   MAME_BINARIOS     1 = escribir también cuadro_NNNNN.bin con las RAM y la paleta (0)
--   MAME_SIN_ENTRADA, MAME_SEMILLA   la entrada de prueba (ver entrada.lua)
--
-- Ejemplo (el padre y los clones, en subcarpetas, como en las pruebas). La EEPROM tiene que salir de fábrica: usa una carpeta
-- de NVRAM vacía.
--   mame xmen -rompath "RUTA/roms/xmen;RUTA/roms" -autoboot_script volcado_cuadros.lua -autoboot_delay 0
--        -nvram_directory VACIA -video none -sound none -nothrottle -skip_gameinfo -seconds_to_run 100
--
-- Nota técnica: los manejadores que devuelve install_write_tap tienen que quedar en una variable global. Si Lua los recoge
-- como basura, MAME quita el tap sin avisar.
local salida = os.getenv("MAME_SALIDA") or "."
local ruta = os.getenv("MAME_VOLCADO") or (salida .. "/volcado.txt")
local max_irqs = tonumber(os.getenv("MAME_IRQS") or "1500")
local binarios = (os.getenv("MAME_BINARIOS") or "0") == "1"

local maquina = manager.machine
-- La entrada de prueba: entrada.lua, junto a este script
local entrada = dofile((debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or "") .. "entrada.lua")
local pantalla = maquina.screens[":screen"]
local cpu_dev = maquina.devices[":maincpu"]
local cpu = cpu_dev.spaces["program"]

-- "wb": finales de línea LF también en Windows, como pide el formato
local f = assert(io.open(ruta, "wb"))
local okv, version = pcall(emu.app_version)
local okn, romname = pcall(emu.romname)
f:write("# oraculo 1\n# juego xmen\n")
f:write(string.format("# set %s\n# emisor mame %s\n", okn and romname or "xmen", okv and tostring(version) or ""))
f:write(string.format("# irq main %06x\n# hash adler32\n", (cpu:read_u16(0x6C) << 16) | cpu:read_u16(0x6E)))
f:write("# region ram main 110000 4000\n# region ram2 main 101000 1000\n# region pal main 104000 1000\n")
f:write("# region zram audio c000 2000\n# region ram_sin_pila main 110000 3d00\n")
f:write("# entrada " .. entrada.texto .. "\n")
f:write("# observa W main 108000 108001\n# observa W main 108020 108027\n# observa W main 108040 10804f\n")
f:write("# observa W main 108060 10807f\n# observa W main 18fa00 18fa01\n")
f:write("# observa R main 108050 108055\n# observa R main 10a000 10a005 primeras 64\n# observa R main 10a00c 10a00d\n")
f:write("# observa W audio e000 e22f\n# observa W audio e800 ec01\n# observa W audio f000 f000\n# observa W audio f800 f800\n")
local sonido = maquina.devices[":audiocpu"].spaces["program"]

local cuadro = 0        -- entradas a la IRQ de nivel 3 ya tomadas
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
local function tap_w(ini, fin_, nombre, filtro)
  TAPS_VOLCADO[#TAPS_VOLCADO + 1] = cpu:install_write_tap(ini, fin_, nombre, protegido(function(offset, data, mask)
    if not terminado and (not filtro or filtro(mask)) then anotar("W", offset, data, mask) end
  end))
end
local function tap_r(ini, fin_, nombre, filtro)
  TAPS_VOLCADO[#TAPS_VOLCADO + 1] = cpu:install_read_tap(ini, fin_, nombre, protegido(function(offset, data, mask)
    if not terminado and (not filtro or filtro()) then anotar("R", offset, data, mask) end
  end))
end
tap_w(0x108000, 0x108001, "control")
tap_w(0x108020, 0x108027, "k053246")
tap_w(0x108040, 0x10804F, "sonido")
tap_w(0x108060, 0x10807F, "k053251")
tap_w(0x18FA00, 0x18FA01, "k052109_irq", function(mask) return mask & 0x00FF ~= 0 end)
tap_r(0x108050, 0x108055, "latch_z80")
tap_r(0x10A000, 0x10A005, "puertos", function()
  if lecturas >= 64 then return false end
  lecturas = lecturas + 1
  return true
end)
tap_r(0x10A00C, 0x10A00D, "rom_sprites")

-- Lo que el Z80 escribe en los chips, el latch y el banco, en orden
local function tap_z(ini, fin_, nombre)
  TAPS_VOLCADO[#TAPS_VOLCADO + 1] = sonido:install_write_tap(ini, fin_, nombre, protegido(function(offset, data)
    if not terminado then f:write(string.format("W %d audio %04x %02x\n", cuadro, offset, data)) end
  end))
end
tap_z(0xE000, 0xE22F, "k054539")
tap_z(0xE800, 0xEC01, "ym2151")
tap_z(0xF000, 0xF000, "latch68k")
tap_z(0xF800, 0xF800, "banco")

-- La RAM del Z80 se toma al empezar el vblank (la misma marca que usa el recompilador)
local zram = string.rep("\0", 0x2000)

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

-- Punto de muestra: lectura de 16 bits del vector de la IRQ 3 (autovector, 0x6C) con el PC en 0x6C, que es como ve MAME la
-- entrada a la excepción. Otras lecturas en 0x6C que no son la IRQ no cuentan.
TAPS_VOLCADO[#TAPS_VOLCADO + 1] = cpu:install_read_tap(0x6C, 0x6D, "irq3", protegido(function(offset, data, mask)
  if terminado or mask ~= 0xFFFF or cpu_dev.state["PC"].value ~= 0x6C then return end
  if max_irqs > 0 and cuadro >= max_irqs then
    fin("fin")
    manager.machine:exit()
    return
  end
  cuadro = cuadro + 1
  local ram = leer(0x110000, 0x4000)
  local ram2 = leer(0x101000, 0x1000)
  local pal = leer(0x104000, 0x1000)
  f:write(string.format("H %d %08x %08x %08x %08x %08x\n", cuadro, adler32(ram), adler32(ram2), adler32(pal),
    adler32(zram), adler32(ram:sub(1, 0x3D00))))
  if binarios then
    local b = io.open(string.format("%s/cuadro_%05d.bin", salida, cuadro), "wb")
    b:write(ram, ram2, pal, zram)
    b:close()
  end
end))

emu.register_frame_done(function()
  local ok, e = pcall(function()
    vblanks = vblanks + 1
    local t = {}
    for a = 0xC000, 0xDFFF do t[#t + 1] = string.char(sonido:read_u8(a)) end
    zram = table.concat(t)
    -- MAME llama a frame_done al empezar el vblank: lo que se ponga aquí lo ve el fotograma siguiente
    if entrada.poner then entrada.poner(pantalla:frame_number() + 1) end
  end)
  if not ok then print("ERROR", e) end
end)
TAPS_VOLCADO.parar = emu.add_machine_stop_notifier(function() fin("fin") end)
