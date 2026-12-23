-- Caracteriza en MAME la E/S de un set CPS1 como la ve el 68000, sin leer su código: qué contesta cada palabra de
-- 0x800000-0x8001FF y en qué palabra y bit aparece cada botón. `<juego>check CARPETA --set S --perfil ARCHIVO` escribe lo mismo
-- desde nuestra placa, y la prueba compara los dos archivos (placas/cps1/tests/test_cps1.py).
--
-- Variables de entorno:
--   CPS1_SALIDA   carpeta de salida (debe existir); ahí queda perfil.txt
--
-- Ejemplo (desde la carpeta de MAME):
--   mame.exe sf2 -rompath "RUTA\roms" -autoboot_script RUTA\placas\cps1\mame\perfil_es.lua -autoboot_delay 0 -video none
--            -sound none -nothrottle -skip_gameinfo -seconds_to_run 20
local prog = manager.machine.devices[":maincpu"].spaces["program"]
local salida = assert(os.getenv("CPS1_SALIDA"))
local f = assert(io.open(salida .. "/perfil.txt", "wb"))

local function leer(desde, n)
  local t = {}
  for i = 0, n - 1 do t[#t + 1] = string.format("%04x", prog:read_u16(desde + 2 * i)) end
  return table.concat(t, " ")
end

-- Un primo distinto en cada registro del CPS-B (así se sabe de qué factores sale un producto)
local primos = { 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97, 101, 103, 107,
                 109, 113, 127, 131, 137 }
local function escribir(base, factor)
  for i = 0, 31 do prog:write_u16(base + 2 * i, primos[i + 1] * factor) end
end
local function cpsb(nombre)
  f:write("cpsb140_" .. nombre .. " " .. leer(0x800140, 32) .. "\n")
  f:write("cpsb1c0_" .. nombre .. " " .. leer(0x8001C0, 32) .. "\n")
end
escribir(0x800140, 1)
cpsb("a")
escribir(0x800140, 257)   -- factores grandes: el producto ocupa las dos palabras del resultado
cpsb("b")
escribir(0x8001C0, 3)
cpsb("c")
f:write("es0 " .. leer(0x800000, 160) .. "\n")
f:write("es180 " .. leer(0x800180, 32) .. "\n")

-- Direcciones de la ventana de ROM donde algunos piratas tienen un chip de protección
local prot = {}
for _, a in ipairs({ 0x180000, 0x180001, 0x1F7040, 0x1F7041, 0x201201, 0x281201 }) do
  prot[#prot + 1] = string.format("%06x=%02x", a, prog:read_u8(a))
end
f:write("prot " .. table.concat(prot, " ") .. "\n")

-- El nombre propio de cada botón a partir del nombre de campo de MAME
local golpes = { ["Jab Punch"] = "b1", ["Strong Punch"] = "b2", ["Fierce Punch"] = "b3", ["Short Kick"] = "b4",
                 ["Forward Kick"] = "b5", ["Roundhouse Kick"] = "b6", Right = "der", Left = "izq", Down = "aba", Up = "arr",
                 Select = "moneda", ["Button 1"] = "b1", ["Button 2"] = "b2", ["Button 3"] = "b3", ["Button 4"] = "b4",
                 ["Button 5"] = "b5", ["Button 6"] = "b6" }
local otros = { ["Coin 1"] = "p1.moneda", ["Coin 2"] = "p2.moneda", ["1 Player Start"] = "p1.start",
                ["2 Players Start"] = "p2.start", ["Service 1"] = "servicio", ["Service Mode"] = "prueba" }
local campos = {}
for _, tag in ipairs({ ":IN0", ":IN1", ":IN2", ":IN3" }) do
  local puerto = manager.machine.ioport.ports[tag]
  if puerto then
    for nombre, c in pairs(puerto.fields) do
      local propio = otros[nombre]
      if not propio then
        local jugador, que = nombre:match("^P(%d) (.+)$")
        if jugador and golpes[que] then propio = "p" .. jugador .. "." .. golpes[que] end
      end
      campos[#campos + 1] = { nombre = propio or ("?" .. nombre), c = c }
    end
  end
end
table.sort(campos, function(a, b) return a.nombre < b.nombre end)

-- Las monedas se prueban con el bloqueo puesto (0x800030 = 0) y quitado (bits 10 y 11); lo demás, sin bloqueo
local pasos = {}
for _, x in ipairs(campos) do
  if x.nombre:match("moneda$") then pasos[#pasos + 1] = { x = x, bloqueo = 0 } end
  pasos[#pasos + 1] = { x = x, bloqueo = 0x0C00 }
  -- Un campo de palanca (el «Service Mode» de ffight) queda puesto al soltarlo: otro pulso, sin anotar, lo quita
  if x.c.toggle then pasos[#pasos + 1] = { x = x, bloqueo = 0x0C00, mudo = true } end
end

local function foto()
  local t = {}
  for i = 0, 255 do t[i] = prog:read_u16(0x800000 + 2 * i) end
  return t
end

local n, k, reposo = 0, 1, nil
local function fin()
  f:close()
  manager.machine:exit()
end
-- Las entradas tardan un fotograma en verse: con 6 fotogramas por botón se lee el reposo, se pulsa, se lee y se suelta
emu.register_frame_done(function()
  local ok, e = pcall(function()
    local paso = pasos[k]
    if not paso then
      f:write("fin\n")
      fin()
      return
    end
    prog:write_u16(0x800030, paso.bloqueo)
    local fase = n % 6
    if fase == 2 then
      reposo = foto()
      paso.x.c:set_value(1)
    elseif fase == 5 then
      local ahora = foto()
      local cambios = {}
      for i = 0, 255 do
        if ahora[i] ~= reposo[i] then
          cambios[#cambios + 1] = string.format("%06x:%04x>%04x", 0x800000 + 2 * i, reposo[i], ahora[i])
        end
      end
      if not paso.mudo then
        f:write(string.format("boton %s %04x %s\n", paso.x.nombre, paso.bloqueo, table.concat(cambios, " ")))
      end
      paso.x.c:set_value(0)
      k = k + 1
    end
    n = n + 1
  end)
  if not ok then
    print("ERROR " .. tostring(e))
    fin()
  end
end)
