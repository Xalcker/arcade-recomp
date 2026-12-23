-- Capturas de pantalla de snowbros (y de sus clones) en MAME con la entrada de prueba de la ficha (la misma de
-- volcado_cuadros.lua y de `snowbrosrun`). Guarda una captura cada MAME_CADA fotogramas de vídeo; la captura k se toma al
-- terminar el fotograma k, que es cuando `snowbrosrun --png` guarda cuadro_<k + 1>.png (se compara con `oraculo.py imagenes`).
--
--   MAME_CADA       una captura cada N fotogramas (250)
--   MAME_CUADROS    el último fotograma (3000); al terminarlo, MAME sale
--   MAME_SEMILLA    la semilla de la entrada (1)
--   MAME_SIN_ENTRADA  1 = no tocar las entradas (0)
--
-- Ejemplo (el padre y los clones, en subcarpetas, como en las pruebas):
--   set MAME_CADA=250
--   mame.exe snowbros -rompath "RUTA\roms\snowbros;RUTA\roms" -autoboot_script RUTA\juegos\snowbros\mame\captura.lua
--            -video none -sound none -nothrottle -skip_gameinfo -snapshot_directory CARPETA_DE_CAPTURAS -seconds_to_run 100
-- Las capturas quedan en CARPETA_DE_CAPTURAS\snowbros\0000.png, 0001.png, ... (256 x 224, el área visible)
local ports = manager.machine.ioport.ports
local function campo(puerto, mascara)
  for _, f in pairs(ports[puerto].fields) do
    if f.mask == mascara then return f end
  end
end
local moneda = campo(":SYSTEM", 0x0400)
local start = campo(":SYSTEM", 0x0100)
local p1 = {}
for b = 0, 6 do p1[b] = campo(":DSW1", 0x100 << b) end

local pantalla = manager.machine.screens[":screen"]
local cada = tonumber(os.getenv("MAME_CADA") or "250")
local ultimo_cuadro = tonumber(os.getenv("MAME_CUADROS") or "3000")
local semilla = tonumber(os.getenv("MAME_SEMILLA") or "1")
local sin_entrada = (os.getenv("MAME_SIN_ENTRADA") or "0") == "1"

-- Misma regla que entrada() de tools/snowbrosrun.c, por fotograma k contado desde 0
local function entrada(k)
  moneda:set_value((k % 500 >= 300 and k % 500 < 303) and 1 or 0)
  start:set_value((k % 500 >= 330 and k % 500 < 333) and 1 or 0)
  local b = ((k // 40) * 7 + semilla) % 8
  for i = 0, 6 do p1[i]:set_value((k % 40 < 8 and i == b) and 1 or 0) end
end

emu.register_frame_done(function()
  local ok, e = pcall(function()
    local k = pantalla:frame_number()
    if (k + 1) % cada == 0 then
      manager.machine.video:snapshot()
    end
    if not sin_entrada then entrada(k + 1) end      -- lo que se pone aquí lo ve el fotograma siguiente
    if k >= ultimo_cuadro then manager.machine:exit() end
  end)
  if not ok then print("ERROR", e) end
end)
