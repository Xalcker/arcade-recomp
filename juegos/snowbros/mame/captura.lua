-- Capturas de pantalla de snowbros (y de sus clones) en MAME con la entrada de prueba de entrada.lua (la misma de
-- volcado_cuadros.lua y de `snowbrosrun`). Guarda una captura cada MAME_CADA fotogramas de vídeo; la captura k se toma al
-- terminar el fotograma k, que es cuando `snowbrosrun --png` guarda cuadro_<k + 1>.png (se compara con `oraculo.py imagenes`).
--
--   MAME_CADA       una captura cada N fotogramas (250)
--   MAME_CUADROS    el último fotograma (3000); al terminarlo, MAME sale
--   MAME_SIN_ENTRADA, MAME_ENTRADA, MAME_JUGADORES, MAME_SEMILLA   la entrada de prueba (ver entrada.lua)
--
-- Ejemplo (el padre y los clones, en subcarpetas, como en las pruebas):
--   set MAME_CADA=250
--   mame.exe snowbros -rompath "RUTA\roms\snowbros;RUTA\roms" -autoboot_script RUTA\juegos\snowbros\mame\captura.lua
--            -video none -sound none -nothrottle -skip_gameinfo -snapshot_directory CARPETA_DE_CAPTURAS -seconds_to_run 100
-- Las capturas quedan en CARPETA_DE_CAPTURAS\snowbros\0000.png, 0001.png, ... (256 x 224, el área visible)
-- La entrada de prueba: entrada.lua, junto a este script
local entrada = dofile((debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or "") .. "entrada.lua")

local pantalla = manager.machine.screens[":screen"]
local cada = tonumber(os.getenv("MAME_CADA") or "250")
local ultimo_cuadro = tonumber(os.getenv("MAME_CUADROS") or "3000")

emu.register_frame_done(function()
  local ok, e = pcall(function()
    local k = pantalla:frame_number()
    if (k + 1) % cada == 0 then
      manager.machine.video:snapshot()
    end
    if entrada.poner then entrada.poner(k + 1) end  -- lo que se pone aquí lo ve el fotograma siguiente
    if k >= ultimo_cuadro then manager.machine:exit() end
  end)
  if not ok then print("ERROR", e) end
end)
