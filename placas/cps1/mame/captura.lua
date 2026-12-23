-- Capturas de pantalla de un juego de CPS1 en MAME con la entrada de prueba de entrada.lua (la misma de
-- volcado_cuadros.lua y de `<juego>run`). Guarda una captura cada MAME_CADA fotogramas de vídeo; la captura k se toma al terminar el fotograma k,
-- que es la que `<juego>run --png` guarda como cuadro_<k + 1>.png (se compara con `oraculo.py imagenes`).
--
--   MAME_CADA       una captura cada N fotogramas (250)
--   MAME_CUADROS    el último fotograma (3000); al terminarlo, MAME sale
--   MAME_SIN_ENTRADA, MAME_ENTRADA, MAME_JUGADORES, MAME_SEMILLA   la entrada de prueba (ver entrada.lua)
--
-- Ejemplo (desde la carpeta de MAME; el padre y los clones, en subcarpetas, como en las pruebas):
--   set MAME_CADA=250
--   mame.exe sf2 -rompath "RUTA\roms\sf2;RUTA\roms" -autoboot_script RUTA\placas\cps1\mame\captura.lua -video none
--            -sound none -nothrottle -skip_gameinfo -autoboot_delay 0 -snapshot_directory CARPETA_DE_CAPTURAS
-- Las capturas quedan en CARPETA_DE_CAPTURAS\sf2\0000.png, 0001.png, ...
local cada = tonumber(os.getenv("MAME_CADA") or "250")
local ultimo = tonumber(os.getenv("MAME_CUADROS") or "3000")
local pantalla = manager.machine.screens[":screen"]

-- La entrada de prueba: entrada.lua, junto a este script
local entrada = dofile((debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or "") .. "entrada.lua")

local function paso()
  local k = pantalla:frame_number()
  if entrada.poner then entrada.poner(k) end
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
