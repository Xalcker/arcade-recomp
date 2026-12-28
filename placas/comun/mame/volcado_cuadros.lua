-- Volcado por cuadro del oráculo en MAME (formato v1, docs/ORACULO.md): lo mismo que placas/comun/src/oraculo.c escribe en el
-- recompilador. No se corre solo: el mame/volcado_cuadros.lua de cada juego o placa declara qué se vuelca y qué se observa, y de
-- esa tabla salen la cabecera, las líneas H y los sucesos. El ejemplo corto es el de juegos/snowbros.
--
--   juego      el id del juego en este repo
--   irq        el nivel de la IRQ del 68000 que marca el cuadro o, con una CPU de 8 bits, una de estas dos:
--   vector     la dirección donde está la de su rutina de IRQ: el vector de un 6809 o la entrada de la tabla de un Z80 en IM 2
--   rutina     la de la rutina, si es fija: 0x38 en un Z80 en IM 1
--   cpus       las etiquetas de MAME ({ main = ":maincpu", audio = ":audiocpu" })
--   regiones   { nombre, cpu, dirección, tamaño }; con al_vblank = true, como estaba al empezar el último vblank. La que cae dentro
--              de otra anterior (las *_sin_pila) se saca de ella y no va en los binarios. Con leer = función, sus bytes los da ella
--              (una memoria que no está en el mapa de ninguna CPU, como la VRAM de Neo Geo) y la cpu es solo el nombre de la fuente
--   observa    { "W" o "R", cpu, desde, hasta }; primeras = N, solo las N primeras; espacio = "io", los puertos de un Z80;
--              carriles = 0x00FF, solo los accesos que tocan ese byte
--   nota       el texto de la línea «# nota»
--   entrada    la entrada de prueba, lo que devuelve su entrada.lua
--   hash       adler32 (por omisión) o fnv1a32
--
-- Cuadro: cada entrada de la CPU principal a esa IRQ, no el fotograma de vídeo: los fotogramas sin IRQ no cuentan, y la entrada de
-- prueba sí avanza por fotograma. La muestra se toma con el contexto ya apilado y antes de la primera instrucción del manejador.
--
-- Variables de entorno (todas opcionales; las de la entrada de prueba, en entrada.lua):
--   MAME_SALIDA    carpeta de salida (debe existir; por defecto la carpeta actual)
--   MAME_VOLCADO   archivo del volcado (MAME_SALIDA/volcado.txt)
--   MAME_IRQS      cuadros tras los que MAME sale (1500; 0 = sin límite)
--   MAME_HASTA     último fotograma de vídeo; MAME sale al terminarlo aunque falten cuadros (0 = sin límite)
--   MAME_CADA      línea H en un cuadro de cada N (1; 0 = nunca, solo sucesos)
--   MAME_BINARIOS  1 = escribir también cuadro_NNNNN.bin con las regiones completas, en su orden (0)
--
-- Ejemplo (el padre y los clones, en subcarpetas):
--   mame sf2 -rompath "RUTA/roms/sf2;RUTA/roms" -autoboot_script RUTA/placas/cps1/mame/volcado_cuadros.lua -autoboot_delay 0
--        -video none -sound none -nothrottle -skip_gameinfo
-- El audio se graba con -wavwrite archivo.wav (sin -sound none: saldría en silencio) y se compara con `oraculo.py audio`.
--
-- Los manejadores que devuelve install_write_tap tienen que quedar en una variable global: si Lua los recoge como basura, MAME
-- quita el tap sin avisar.

-- Adler-32 (el de zlib) por páginas: de un cuadro a otro casi toda la memoria sigue igual, y la suma de una página que no cambió
-- ya se sabe. `paginas` guarda, de cada una, su contenido y lo que suma empezando de cero
local PAGINA = 1024
local function adler32(s, paginas)
  local a, b = 1, 0
  for p = 1, #s, PAGINA do
    local trozo = s:sub(p, p + PAGINA - 1)
    local q = paginas[p]
    if not q or q.trozo ~= trozo then
      local x, y = 0, 0
      for _, v in ipairs({ trozo:byte(1, -1) }) do
        x = x + v
        y = y + x
      end
      q = { trozo = trozo, x = x, y = y }
      paginas[p] = q
    end
    b = (b + a * #trozo + q.y) % 65521
    a = (a + q.x) % 65521
  end
  return (b << 16) | a
end

local function fnv1a32(s)
  local h = 0x811C9DC5
  for i = 1, #s do h = ((h ~ s:byte(i)) * 0x01000193) & 0xFFFFFFFF end
  return h
end

return function(forma)
  local maquina = manager.machine
  local salida = os.getenv("MAME_SALIDA") or "."
  local ruta = os.getenv("MAME_VOLCADO") or (salida .. "/volcado.txt")
  local max_irqs = tonumber(os.getenv("MAME_IRQS") or "1500")
  local hasta = tonumber(os.getenv("MAME_HASTA") or "0")
  local cada = tonumber(os.getenv("MAME_CADA") or "1")
  local binarios = (os.getenv("MAME_BINARIOS") or "0") == "1"
  local entrada = forma.entrada or {}
  local hash = forma.hash or "adler32"
  local suma = assert(({ adler32 = adler32, fnv1a32 = fnv1a32 })[hash], "hash desconocido")
  local pantalla = maquina.screens[":screen"]

  local cpus = {}
  for fuente, etiqueta in pairs(forma.cpus or { main = ":maincpu", audio = ":audiocpu" }) do
    cpus[fuente] = assert(maquina.devices[etiqueta], "no hay CPU " .. etiqueta)
  end
  local function espacio(fuente, nombre) return cpus[fuente].spaces[nombre or "program"] end
  local function direccion(e) return e.address_mask > 0xFFFF and "%06x" or "%04x" end

  -- Dónde se nota la entrada a la IRQ. El 68000 lee su autovector con el PC puesto en él; una CPU de 8 bits lee el primer código de
  -- la rutina, con el PC en él (Z80) o ya en el byte siguiente (6809). En otras lecturas de esa dirección (una suma de comprobación
  -- de la ROM, por ejemplo), el PC está en otro sitio
  local main = espacio("main")
  local punto, rutina, pc_en
  if forma.irq then
    punto = 0x60 + 4 * forma.irq
    rutina, pc_en = main:read_u32(punto), punto
  else
    rutina = forma.rutina or main:read_u16(forma.vector)
    punto, pc_en = rutina, cpus.main.state["IM"] and rutina or rutina + 1       -- IM: es un Z80
  end

  local regiones = {}
  for i, d in ipairs(forma.regiones) do
    local r = { nombre = d[1], fuente = d[2], dir = d[3], tam = d[4], propia = d.leer, al_vblank = d.al_vblank, paginas = {} }
    if not r.propia then r.espacio = espacio(r.fuente) end
    for _, o in ipairs(regiones) do
      if not r.de and o.fuente == r.fuente and r.dir >= o.dir and r.dir + r.tam <= o.dir + o.tam then r.de = o end
    end
    if r.al_vblank then r.datos = string.rep("\0", r.tam) end
    regiones[i] = r
  end
  local function leer(r)
    if r.propia then r.datos = r.propia() else r.datos = r.espacio:read_range(r.dir, r.dir + r.tam - 1, 8) end
  end

  -- "wb": finales de línea LF también en Windows, como pide el formato
  local f = assert(io.open(ruta, "wb"))
  f:write("# oraculo 1\n# juego ", forma.juego, "\n# set ", emu.romname(), "\n# emisor mame ", emu.app_version(), "\n")
  f:write(string.format("# irq main " .. direccion(main) .. "\n# hash %s\n", rutina, hash))
  for _, r in ipairs(regiones) do
    local forma_dir = r.espacio and direccion(r.espacio) or "%04x"
    f:write(string.format("# region %s %s " .. forma_dir .. " %x\n", r.nombre, r.fuente, r.dir, r.tam))
  end
  if forma.nota then f:write("# nota ", forma.nota, "\n") end
  if entrada.texto then f:write("# entrada ", entrada.texto, "\n") end
  for _, o in ipairs(forma.observa) do
    local dir = direccion(espacio(o[2]))
    f:write(string.format("# observa %s %s " .. dir .. " " .. dir, table.unpack(o, 1, 4)), o.primeras and " primeras " .. o.primeras or "", "\n")
  end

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
  local function salir(motivo)
    fin(motivo)
    maquina:exit()
  end

  -- Un error dentro de un tap no debe dejar MAME colgado ni el archivo sin cerrar
  local function protegido(fn)
    return function(...)
      if terminado then return end
      local ok, e = pcall(fn, ...)
      if not ok then
        print("volcado_cuadros.lua: ERROR " .. tostring(e))
        salir("error")
      end
    end
  end

  TAPS_VOLCADO = {}      -- global a propósito (ver arriba)

  -- Un suceso, con la dirección y el ancho del acceso. El 68000 accede por carriles de byte: `offset` es la dirección de la palabra
  -- y la máscara dice qué byte (0x00FF, el impar)
  local function observar(i, o)
    local tipo, fuente, desde, hasta_dir = table.unpack(o, 1, 4)
    local e = espacio(fuente, o.espacio)
    local cabeza = string.format("%s %%d %s %s ", tipo, fuente, direccion(espacio(fuente)))
    local palabra, byte = cabeza .. "%04x\n", cabeza .. "%02x\n"
    local ocho_bits, mascara_dir = e.data_width == 8, e.address_mask
    local quedan = o.primeras or math.huge
    local instalar = tipo == "W" and e.install_write_tap or e.install_read_tap
    TAPS_VOLCADO[#TAPS_VOLCADO + 1] = instalar(e, desde, hasta_dir, "observa" .. i, protegido(function(offset, data, mask)
      if quedan <= 0 or (o.carriles and mask & o.carriles == 0) then return end
      quedan = quedan - 1
      offset = offset & mascara_dir
      if ocho_bits then f:write(string.format(byte, cuadro, offset, data & 0xFF))
      elseif mask == 0x00FF then f:write(string.format(byte, cuadro, offset + 1, data & 0xFF))
      elseif mask == 0xFF00 then f:write(string.format(byte, cuadro, offset, (data >> 8) & 0xFF))
      else f:write(string.format(palabra, cuadro, offset, data & 0xFFFF)) end
    end))
  end
  for i, o in ipairs(forma.observa) do observar(i, o) end

  local function muestra()
    local h = { "H " .. cuadro }
    for _, r in ipairs(regiones) do
      if r.de then r.datos = r.de.datos:sub(r.dir - r.de.dir + 1, r.dir - r.de.dir + r.tam)
      elseif not r.al_vblank then leer(r) end
      h[#h + 1] = string.format("%08x", suma(r.datos, r.paginas))
    end
    f:write(table.concat(h, " "), "\n")
    if binarios then
      local b = assert(io.open(string.format("%s/cuadro_%05d.bin", salida, cuadro), "wb"))
      for _, r in ipairs(regiones) do
        if not r.de then b:write(r.datos) end
      end
      b:close()
    end
  end

  local ancho = main.data_width // 8
  local entera = (1 << main.data_width) - 1
  local pc = cpus.main.state["PC"]
  TAPS_VOLCADO[#TAPS_VOLCADO + 1] = main:install_read_tap(punto, punto + ancho - 1, "irq", protegido(function(_, _, mask)
    if mask ~= entera or pc.value ~= pc_en then return end
    if max_irqs > 0 and cuadro >= max_irqs then return salir("fin") end
    cuadro = cuadro + 1
    if cada > 0 and cuadro % cada == 0 then muestra() end
  end))

  emu.register_frame_done(protegido(function()       -- MAME la llama al empezar el vblank
    local k = pantalla:frame_number()
    vblanks = vblanks + 1
    for _, r in ipairs(regiones) do
      if r.al_vblank then leer(r) end
    end
    if entrada.poner then entrada.poner(k) end
    if hasta > 0 and k >= hasta then salir("fin") end
    io.stdout:flush()
  end))
  TAPS_VOLCADO.parar = emu.add_machine_stop_notifier(function() fin("fin") end)
end
