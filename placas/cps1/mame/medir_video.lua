-- Mide en MAME el dibujo de un set de CPS1 sin leer su código: qué registros del CPS-B mandan en la paleta, en las capas y en la
-- prioridad, qué bits encienden cada capa y qué loseta sale con cada código. Para el 68000, llena la RAM de vídeo y mira la pantalla.
-- placas/cps1/tools/medir_juego.py lo corre y saca de ahí el CPS-B y el mapeador del set.
--
-- Variables de entorno:
--   CPS1_SALIDA   carpeta de salida (debe existir). Quedan video.txt (los registros y los códigos de cada escena), escenas.bin (de cada
--                 escena, 384 x 224 píxeles de cuatro bytes: el rojo es 17 veces el pen, y el 15 es transparente; en la de las estrellas,
--                 rojo, verde y azul son las tres cifras del color en la paleta) y gfx.bin (la región de gráficos)
--
-- Ejemplo (desde la carpeta de MAME):
--   mame.exe ffight -rompath "RUTA\roms" -autoboot_script RUTA\placas\cps1\mame\medir_video.lua -autoboot_delay 0 -video none
--            -sound none -nothrottle -skip_gameinfo -seconds_to_run 120
local cpu = manager.machine.devices[":maincpu"]
local prog = cpu.spaces["program"]
local pantalla = manager.machine.screens[":screen"]
local salida = assert(os.getenv("CPS1_SALIDA"))
local txt = assert(io.open(salida .. "/video.txt", "wb"))
local bin = assert(io.open(salida .. "/escenas.bin", "wb"))

local gfx = manager.machine.memory.regions[":gfx"]
do
  -- De cuatro en cuatro bytes, que es mucho más rápido; en qué orden vienen se ve comparando el principio byte a byte
  local uno, otro, bytes = {}, {}, {}
  for i = 0, 0xFFF do bytes[#bytes + 1] = string.char(gfx:read_u8(i)) end
  for i = 0, 0xFFF, 4 do
    uno[#uno + 1] = string.pack("<I4", gfx:read_u32(i))
    otro[#otro + 1] = string.pack(">I4", gfx:read_u32(i))
  end
  local orden = table.concat(uno) == table.concat(bytes) and "<I4" or ">I4"
  assert(orden == "<I4" or table.concat(otro) == table.concat(bytes), "no se sabe leer la región de gráficos")
  local f, trozo = assert(io.open(salida .. "/gfx.bin", "wb")), {}
  for i = 0, gfx.size - 1, 4 do
    trozo[#trozo + 1] = string.pack(orden, gfx:read_u32(i))
    if #trozo == 8192 then f:write(table.concat(trozo)) trozo = {} end
  end
  f:write(table.concat(trozo))
  f:close()
end

local ANCHO, ALTO = 384, 224
local CPSA, CPSB = 0x800100, 0x800140
-- Dónde va cada cosa en la RAM de vídeo; el registro del CPS-A lleva la dirección entre 256
local OBJ, S1, S2, S3, OTRA, PALETA = 0x910000, 0x904000, 0x908000, 0x90C000, 0x914000, 0x918000
local PASO = 0x100              -- cada cuántas unidades de 8x8 se prueba un código
local POR_PASO = 4              -- y cuántos en cada tramo

-- El 68000 se queda en un salto a sí mismo, sin interrupciones
local QUIETO = 0x000400
local rom = manager.machine.memory.regions[":maincpu"]
local function congelar()
  rom:write_u16(QUIETO, 0x60FE)
  cpu.state["SR"].value = 0x2700
  cpu.state["PC"].value = QUIETO
end

local function cpsb(reg, v) prog:write_u16(CPSB + reg, v) end
local function cpsb_en_cero() for r = 0, 0x3E, 2 do cpsb(r, 0) end end
local function cpsa(reg, v) prog:write_u16(CPSA + reg, v) end

local function preparar_cpsa()
  for r = 0, 0x3E, 2 do cpsa(r, 0) end
  cpsa(0x00, OBJ >> 8)
  cpsa(0x02, S1 >> 8)
  cpsa(0x04, S2 >> 8)
  cpsa(0x06, S3 >> 8)
  cpsa(0x08, OTRA >> 8)
  cpsa(0x16, 16)                -- SCROLL3 baja media loseta: así caben siete filas enteras
  cpsa(0x22, 0x000E)            -- las tres capas encendidas, sin desplazamiento por línea
end

-- El color dice el pen (rojo) y la página de la paleta (azul): 0 los sprites y 1 a 3 las capas. El pen 15 es también el del fondo
local function escribir_paleta(marca)
  for i = 0, 0xBFF do prog:write_u16(PALETA + 2 * i, 0xF000 | (i & 15) << 8 | marca << 4 | (i >> 9 & 7)) end
end

-- La pantalla: cuatro bytes por píxel (azul, verde, rojo y otro), 17 por cada paso de color
local function mirar()
  local s, w, h = pantalla:pixels()
  assert(w == ANCHO and h == ALTO, "la pantalla mide " .. w .. " x " .. h)
  return s
end
local function pen(s, x, y) return s:byte(4 * (y * ANCHO + x) + 3) // 17 end
local function pagina(s, x, y) return s:byte(4 * (y * ANCHO + x) + 1) // 17 end

-- Posición en la RAM de una loseta de cada capa y dónde cae lo visible: columna, fila, cuántas y lado
local CAPAS = {
  { base = S1, tipo = "s1", c0 = 8, f0 = 2, nc = 48, nf = 28, lado = 8, unidades = 1, codigos = 0x10000,
    pos = function(c, f) return (f & 0x1F) + (c << 5) + ((f & 0x20) << 6) end },
  { base = S2, tipo = "s2", c0 = 4, f0 = 1, nc = 24, nf = 14, lado = 16, unidades = 2, codigos = 0x10000,
    pos = function(c, f) return (f & 0x0F) + (c << 4) + ((f & 0x30) << 6) end },
  { base = S3, tipo = "s3", c0 = 2, f0 = 1, nc = 12, nf = 7, lado = 32, unidades = 8, codigos = 0x4000,
    pos = function(c, f) return (f & 0x07) + (c << 3) + ((f & 0x38) << 6) end },
}
local function loseta(capa, c, f, codigo, atributo)
  local a = capa.base + 4 * capa.pos(capa.c0 + c, capa.f0 + f)
  prog:write_u16(a, codigo)
  prog:write_u16(a + 2, atributo or 0)
end
local function sprite(i, x, y, codigo)
  local a = OBJ + 8 * i
  prog:write_u16(a, x)
  prog:write_u16(a + 2, y)
  prog:write_u16(a + 4, codigo)
  prog:write_u16(a + 6, 0)
end
local function sin_sprites() prog:write_u16(OBJ + 6, 0xFF00) end

-- Los códigos que se prueban de un tipo: POR_PASO en cada tramo de PASO unidades, repartidos
local function codigos_de(unidades, total)
  local res, tramo = {}, PASO // unidades
  for ini = 0, total - 1, tramo do
    for k = 0, POR_PASO - 1 do res[#res + 1] = ini + (k * tramo) // POR_PASO + (k * 5 + ini // tramo) % (tramo // POR_PASO) end
  end
  return res
end

local espera = 3                -- fotogramas entre escribir una escena y verla (los sprites van uno detrás)
local function ver()
  for _ = 1, espera do coroutine.yield() end
  return mirar()
end

local escena = 0
local function guardar(imagen, linea)
  bin:write(imagen)
  txt:write("escena " .. escena .. " " .. linea .. "\n")
  escena = escena + 1
end

local function medir()
  coroutine.yield()
  preparar_cpsa()
  sin_sprites()

  -- 1. El registro de la paleta: el que, puesto, hace que se copie
  local colores = manager.machine.palettes[":palette"]
  local paleta
  cpsb_en_cero()
  for r = 0, 0x3E, 2 do
    escribir_paleta(1 + (r // 2) % 14)
    local antes = colores:pen_color(0x207)
    cpsb(r, 0x3F)
    cpsa(0x0A, PALETA >> 8)
    if colores:pen_color(0x207) ~= antes then
      txt:write(string.format("paleta %02x\n", r))
      paleta = paleta or r
    end
    cpsb(r, 0)
  end
  if not paleta then return "ningún registro del CPS-B copia la paleta" end
  escribir_paleta(0)
  cpsb(paleta, 0x3F)
  cpsa(0x0A, PALETA >> 8)
  local vacia = ver()

  -- 2. El control de capas: el que enseña algo. Cada capa lleva losetas de todos los códigos
  for _, capa in ipairs(CAPAS) do
    local n = capa.nc * capa.nf
    for i = 0, n - 1 do loseta(capa, i % capa.nc, i // capa.nc, (i * (capa.codigos // n) + i % 13) & 0xFFFF) end
  end
  local capas, mejor = nil, 0
  for r = 0, 0x3E, 2 do
    if r ~= paleta then
      local ve = 0
      for c = 1, 3 do
        cpsb(r, c * 0x55 << 6 | 0x3F)       -- las cuatro posiciones, para la misma capa
        if ver() ~= vacia then ve = ve + 1 end
      end
      cpsb(r, 0)
      if ve > mejor then capas, mejor = r, ve end
    end
  end
  if not capas then return "ningún registro del CPS-B enciende las capas" end
  txt:write(string.format("capas %02x\n", capas))

  -- 3. Los bits que enseñan algo sin ninguna capa puesta son los de las estrellas; los demás, qué encienden
  local estrellas = 0
  for b = 0, 5 do
    cpsb(capas, 1 << b)
    if ver() ~= vacia then estrellas = estrellas | 1 << b end
  end
  txt:write(string.format("estrellas %02x\n", estrellas))
  if estrellas ~= 0 then                -- una escena con ellas: el fotograma, que manda en su parpadeo, y sus desplazamientos
    local desp = { 0x123, 0x45, 0x2B7, 0x1D8 }
    for i = 0, 0xBFF do prog:write_u16(PALETA + 2 * i, 0xF000 | i) end
    cpsa(0x0A, PALETA >> 8)
    for i, v in ipairs(desp) do cpsa(0x16 + 2 * i, v) end
    cpsb(capas, estrellas)
    local imagen = ver()
    guardar(imagen, string.format("estrellas %x %x %x %x %x", pantalla:frame_number(), table.unpack(desp)))
    cpsb(capas, 0)
    for i = 1, #desp do cpsa(0x16 + 2 * i, 0) end
    escribir_paleta(0)
    cpsa(0x0A, PALETA >> 8)
  end
  local enciende = {}
  for c = 1, 3 do
    enciende[c] = 0
    for b = 0, 5 do
      cpsb(capas, c * 0x55 << 6 | 1 << b)
      if estrellas >> b & 1 == 0 and ver() ~= vacia then enciende[c] = enciende[c] | 1 << b end
    end
    txt:write(string.format("enciende %d %02x\n", c, enciende[c]))
  end

  -- 4. Qué loseta sale con cada código. De paso, un código de SCROLL2 y uno de sprite sin ningún hueco, para lo que sigue
  local lleno = {}
  local function lleno_de(imagen, tipo, x, y, codigo)
    if lleno[tipo] then return end
    for f = 0, 15 do
      for c = 0, 15 do if pen(imagen, x + c, y + f) == 15 then return end end
    end
    lleno[tipo] = codigo
  end
  for c, capa in ipairs(CAPAS) do
    local lista, por_escena = codigos_de(capa.unidades, capa.codigos), capa.nc * capa.nf
    cpsb(capas, c * 0x55 << 6 | enciende[c])
    for ini = 1, #lista, por_escena do
      local trozo = {}
      for i = 0, por_escena - 1 do
        local codigo = lista[ini + i]
        if codigo then trozo[#trozo + 1] = string.format("%x", codigo) end
        loseta(capa, i % capa.nc, i // capa.nc, codigo or lista[ini])
      end
      local imagen = ver()
      guardar(imagen, capa.tipo .. " " .. table.concat(trozo, " "))
      if c == 2 then
        for i = 0, #trozo - 1 do lleno_de(imagen, "s2", i % capa.nc * 16, i // capa.nc * 16, lista[ini + i]) end
      end
    end
  end
  cpsb(capas, 0)                        -- solo sprites
  local lista = codigos_de(2, 0x10000)
  for ini = 1, #lista, 255 do
    local trozo = {}
    for i = 0, 254 do
      local codigo = lista[ini + i]
      if codigo then
        trozo[#trozo + 1] = string.format("%x", codigo)
        sprite(i, 64 + i % 24 * 16, 16 + i // 24 * 16, codigo)
      end
    end
    prog:write_u16(OBJ + 8 * #trozo + 6, 0xFF00)
    local imagen = ver()
    guardar(imagen, "obj " .. table.concat(trozo, " "))
    for i = 0, #trozo - 1 do lleno_de(imagen, "obj", i % 24 * 16, i // 24 * 16, lista[ini + i]) end
  end

  -- 5. La prioridad: SCROLL2 justo detrás de los sprites, una fila de losetas por grupo. El registro de un grupo es el que, con todos
  -- los pens puestos, deja su fila delante
  if not lleno.s2 or not lleno.obj then return "no hay una loseta sin huecos para medir la prioridad" end
  for i = 0, 254 do sprite(i, 64 + i % 24 * 16, 16 + i // 24 * 16, lleno.obj) end
  prog:write_u16(OBJ + 8 * 255 + 6, 0xFF00)
  local s2 = CAPAS[2]
  for i = 0, s2.nc * s2.nf - 1 do loseta(s2, i % s2.nc, i // s2.nc, lleno.s2, (i // s2.nc % 4) << 7) end
  -- Hay CPS-B que encienden las tres capas con los mismos bits: SCROLL3 se apaga en el CPS-A y SCROLL1 queda atrás de SCROLL2, que la tapa
  cpsa(0x22, 0x0006)
  cpsb(capas, (1 | 2 << 2 | 0 << 4 | 3 << 6) << 6 | enciende[2])
  for r = 0, 0x3E, 2 do
    if r ~= paleta and r ~= capas then
      cpsb(r, 0xFFFF)
      local imagen = ver()
      for g = 0, 3 do
        if pagina(imagen, 8, g * 16 + 8) == 2 then txt:write(string.format("prioridad %d %02x\n", g, r)) end
      end
      cpsb(r, 0)
    end
  end
end

local hilo = coroutine.create(medir)
congelar()
emu.register_frame_done(function()
  if not hilo then return end
  congelar()
  local ok, e = coroutine.resume(hilo)
  if not ok then print("ERROR " .. tostring(e)) txt:write("error " .. tostring(e) .. "\n") end
  if ok and e then txt:write("error " .. e .. "\n") end
  if coroutine.status(hilo) == "dead" then
    txt:write("fin\n")
    txt:close()
    bin:close()
    hilo = nil
    manager.machine:exit()
  end
end)
