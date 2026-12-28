-- Lo que tools/medir_juego.py necesita saber de un set y no está en `mame -listxml`: el mapa de memoria, qué se lee en cada puerto, qué línea
-- mueve cada mando y a dónde entran las interrupciones. Las ROM las da volcar_programa.lua.
--
--   MAME_SALIDA      el archivo que escribe, una línea por dato:
--
--     mapa ESPACIO PRIMERA-ÚLTIMA ESPEJO LECTURA ESCRITURA   cada fila del mapa del Z80; del manejador, solo de qué tipo es
--     chip ETIQUETA NOMBRE                                   cada dispositivo
--     puerto NOMBRE VALOR                                    lo que se lee sin tocar nada
--     nadie VALOR                                            lo que se lee en 0x4800, donde no hay ningún chip
--     contesta DIRECCIÓN LEÍDO PUERTO VALOR                  la primera dirección de los puertos, espejos incluidos, que no da el suyo
--     mando PUERTO MÁSCARA NOMBRE                            una línea que cambia con un mando o un interruptor
--     latch SALIDA VECES                                     fotogramas en los que esa salida del latch (0x5000-0x5007) se apagó y se
--                                                            encendió: es lo que hace la rutina de la IRQ con la que la abre
--     im1 VECES                                              entradas a la rutina de 0x0038 con IM 1
--     im2 ESCRITO ENTRADA RUTINA VECES                       con IM 2: lo último que el juego escribió en el puerto 0, de qué dirección de la
--                                                            tabla salió la rutina, y cuál es
--     fin
--
--   MAME_FOTOGRAMAS  cuántos corre (1500), con la moneda y el Start de la entrada de prueba
--   MAME_ENTRADA     jugar
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local maquina = manager.machine
local cpu = maquina.devices[":maincpu"]
local programa, puertos = cpu.spaces["program"], cpu.spaces["io"]
local fotogramas = tonumber(os.getenv("MAME_FOTOGRAMAS") or "1500")
local sal = assert(io.open(assert(os.getenv("MAME_SALIDA"), "medir_juego.lua: falta MAME_SALIDA"), "w"))
local function linea(...) sal:write(string.format(...), "\n") end

for nombre, espacio in pairs(cpu.spaces) do
  for _, e in pairs(espacio.map and espacio.map.entries or {}) do
    linea("mapa %s %04x-%04x %04x %s %s", nombre, e.address_start, e.address_end, e.address_mirror, e.read.handlertype, e.write.handlertype)
  end
end
linea("nadie %02x", programa:read_u8(0x4800))
for etiqueta, d in pairs(maquina.devices) do linea("chip %s %s", etiqueta, d.name) end
for etiqueta, p in pairs(maquina.ioport.ports) do
  linea("puerto %s %02x", etiqueta:sub(2), p:read())
  for _, c in pairs(p.fields) do linea("mando %s %02x %s", etiqueta:sub(2), c.mask, c.name) end
end
local function contesta()
  for a = 0x5000, 0x50FF do
    local nombre = ({ "IN0", "IN1", "DSW1", "DSW2" })[(a >> 6 & 3) + 1]
    local p, v = maquina.ioport.ports[":" .. nombre], programa:read_u8(a)
    if p and p:read() ~= v then return linea("contesta %04x %02x %s %02x", a, v, nombre, p:read()) end
  end
end
contesta()
sal:flush()         -- si el set tiene otros mandos, la entrada de prueba no se deja cargar: que al menos se sepa cuáles son
local entrada = dofile(aqui .. "entrada.lua")

-- La CPU, al aceptar una IRQ con IM 2, apila el PC y enseguida lee la dirección de la rutina: en ese momento lo último que se escribió es el
-- propio PC. Así se distingue de las demás lecturas de la página de I, que puede ser parte del código. La pila puede no ser RAM todavía
local cuentas, orden, TAPS = {}, {}, {}
local function contar(texto)
  if not cuentas[texto] then orden[#orden + 1] = texto end
  cuentas[texto] = (cuentas[texto] or 0) + 1
end
local escrito, apilado, paginas = 0xFF, 0, {}
TAPS[1] = programa:install_write_tap(0x4000, 0xFFFF, "pila", function(_, d) apilado = apilado << 8 & 0xFF00 | d & 0xFF end)
TAPS[2] = programa:install_read_tap(0x0038, 0x0038, "im1", function()
  if cpu.state["PC"].value == 0x38 and cpu.state["IM"].value == 1 then contar("im1") end
end)
if puertos then TAPS[3] = puertos:install_write_tap(0x00, 0xFF, "vector", function(_, d) escrito = d & 0xFF end) end
local apagada, volvio, veces = {}, {}, {}
for i = 0, 7 do veces[i] = 0 end
TAPS[#TAPS + 1] = programa:install_write_tap(0x5000, 0x5007, "latch", function(a, d)
  local i = a & 7
  if d & 1 == 0 then apagada[i] = true elseif apagada[i] then volvio[i] = true end
end)
local function contar_latch()           -- cada salida, a lo más una vez por fotograma: al encender, hay juegos que las mueven miles
  for i in pairs(volvio) do veces[i] = veces[i] + 1 end
  apagada, volvio = {}, {}
end
local rom = maquina.memory.regions[":maincpu"]
local function mirar_pagina()
  local i = cpu.state["I"].value & 0xFF
  if cpu.state["IM"].value ~= 2 or paginas[i] then return end
  paginas[i] = true
  TAPS[#TAPS + 1] = programa:install_read_tap(i << 8, (i << 8) + 0xFF, "im2" .. i, function(a)
    if a % 2 == 0 and apilado == cpu.state["PC"].value and a ~= apilado and cpu.state["IM"].value == 2 then
      contar(string.format("im2 %02x %04x %04x", escrito, a, rom:read_u8(a) | rom:read_u8(a + 1) << 8))
    end
  end)
end

local k = 0
TAPS[#TAPS + 1] = emu.add_machine_frame_notifier(function()
  mirar_pagina()
  contar_latch()
  if entrada.poner then entrada.poner(k) end
  k = k + 1
  if k == fotogramas then
    for i = 0, 7 do linea("latch %d %d", i, veces[i]) end
    for _, texto in ipairs(orden) do linea("%s %d", texto, cuentas[texto]) end
    linea("fin")
    sal:close()
    maquina:exit()
  end
end)
