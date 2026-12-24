-- Capturas de pantalla de xmen (y de sus clones) en MAME con la entrada de prueba de entrada.lua (la misma de
-- volcado_cuadros.lua y de `xmenrun`). Guarda una captura cada MAME_CADA fotogramas de vídeo; la captura k se toma al terminar
-- el fotograma k, que es cuando `xmenrun --png` guarda cuadro_<k + 1>.png (se compara con `oraculo.py imagenes`).
--
--   MAME_CADA       una captura cada N fotogramas (250)
--   MAME_DESDE      el primer fotograma del que se guarda captura (0): para la comparación densa de un tramo
--   MAME_CUADROS    el último fotograma (3000); al terminarlo, MAME sale
--   MAME_SEMILLA, MAME_SIN_ENTRADA   la entrada de prueba (ver entrada.lua)
--
-- Ejemplo (el padre y los clones, en subcarpetas, como en las pruebas):
--   set MAME_CADA=250
--   mame.exe xmen -rompath "RUTA\roms\xmen;RUTA\roms" -autoboot_delay 0 -autoboot_script RUTA\juegos\xmen\mame\captura.lua
--            -video none -sound none -nothrottle -skip_gameinfo -snapshot_directory CARPETA_DE_CAPTURAS -seconds_to_run 100
-- Las capturas quedan en CARPETA_DE_CAPTURAS\xmen\0000.png, 0001.png, ... (304 x 224, el área visible)
-- La entrada de prueba: entrada.lua, junto a este script
local entrada = dofile((debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or "") .. "entrada.lua")

local pantalla = manager.machine.screens[":screen"]
local cada = tonumber(os.getenv("MAME_CADA") or "250")
local ultimo_cuadro = tonumber(os.getenv("MAME_CUADROS") or "3000")
local desde = tonumber(os.getenv("MAME_DESDE") or "0")

emu.register_frame_done(function()
  local ok, e = pcall(function()
    local k = pantalla:frame_number()
    if k >= desde and (k + 1) % cada == 0 then
      manager.machine.video:snapshot()
    end
    if entrada.poner then entrada.poner(k + 1) end  -- lo que se pone aquí lo ve el fotograma siguiente
    if k >= ultimo_cuadro then manager.machine:exit() end
  end)
  if not ok then print("ERROR", e) end
end)
