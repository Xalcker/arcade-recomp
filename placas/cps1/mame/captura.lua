-- Capturas de pantalla de un juego de CPS1 en MAME con la entrada de prueba de la ficha (la misma de volcado_cuadros.lua y
-- de `<juego>run`). Guarda una captura cada MAME_CADA fotogramas de vídeo; la captura k se toma al terminar el fotograma k,
-- que es la que `<juego>run --png` guarda como cuadro_<k + 1>.png (se compara con `oraculo.py imagenes`).
--
--   MAME_CADA       una captura cada N fotogramas (250)
--   MAME_CUADROS    el último fotograma (3000); al terminarlo, MAME sale
--   MAME_SEMILLA    la semilla de la entrada de P1 (1)
--   MAME_SIN_ENTRADA  1 = no tocar las entradas (0)
--
-- Ejemplo (desde la carpeta de MAME; el padre y los clones, en subcarpetas, como en las pruebas):
--   set MAME_CADA=250
--   mame.exe sf2 -rompath "RUTA\roms\sf2;RUTA\roms" -autoboot_script RUTA\placas\cps1\mame\captura.lua -video none
--            -sound none -nothrottle -skip_gameinfo -autoboot_delay 0 -snapshot_directory CARPETA_DE_CAPTURAS
-- Las capturas quedan en CARPETA_DE_CAPTURAS\sf2\0000.png, 0001.png, ...
local cada = tonumber(os.getenv("MAME_CADA") or "250")
local ultimo = tonumber(os.getenv("MAME_CUADROS") or "3000")
local semilla = tonumber(os.getenv("MAME_SEMILLA") or "1")
local sin_entrada = (os.getenv("MAME_SIN_ENTRADA") or "0") == "1"
local pantalla = manager.machine.screens[":screen"]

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
if not sin_entrada then
  moneda = campo("Coin 1", "P1 Select")
  start = campo("1 Player Start")
  teclas = { campo("P1 Right"), campo("P1 Left"), campo("P1 Down"), campo("P1 Up"),
             campo("P1 Jab Punch", "P1 Button 1"), campo("P1 Strong Punch", "P1 Button 2"),
             campo("P1 Fierce Punch", "P1 Button 3"), opcional("P1 Short Kick", "P1 Button 4"),
             opcional("P1 Forward Kick", "P1 Button 5"), opcional("P1 Roundhouse Kick", "P1 Button 6") }
end

local function paso()
  local k = pantalla:frame_number()
  if not sin_entrada then
    -- la entrada que verá el fotograma siguiente: la regla de `<juego>run` (entrada en cps1run.c)
    moneda:set_value((k % 500 >= 100 and k % 500 < 103) and 1 or 0)
    start:set_value((k % 500 >= 130 and k % 500 < 133) and 1 or 0)
    local elegida = (k % 40 < 8) and (((k // 40) * 7 + semilla) % 10) + 1 or 0
    for i, c in ipairs(teclas) do c:set_value(i == elegida and 1 or 0) end
  end
  if (k + 1) % cada == 0 then
    manager.machine.video:snapshot()
    print("captura", k)
  end
  if k >= ultimo then
    print("fin")
    manager.machine:exit()
  end
end

emu.register_frame_done(function()
  local ok, e = pcall(paso)
  if not ok then print("ERROR", e) end
  io.stdout:flush()
end)
