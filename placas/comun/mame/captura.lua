-- Capturas de pantalla en MAME con la entrada de prueba, para compararlas con las de `<id>run --png` (`oraculo.py imagenes`). No se
-- corre solo: lo llama el mame/captura.lua de cada juego o placa con su entrada.lua. La captura k se toma al terminar el fotograma
-- de vídeo k, que es cuando `<id>run --png` guarda cuadro_<k + 1>.png.
--
--   MAME_CADA       una captura cada N fotogramas (250)
--   MAME_DESDE      el primer fotograma del que se guarda captura (0): para comparar un tramo seguido
--   MAME_CUADROS    el último fotograma (3000); al terminarlo, MAME sale
-- Las de la entrada de prueba, en entrada.lua.
--
-- Ejemplo (el padre y los clones, en subcarpetas):
--   mame tmnt2 -rompath "RUTA/roms/tmnt2;RUTA/roms" -autoboot_script RUTA/juegos/tmnt2/mame/captura.lua -autoboot_delay 0
--        -video none -sound none -nothrottle -skip_gameinfo -snapshot_directory CAPTURAS
-- Quedan en CAPTURAS/tmnt2/0000.png, 0001.png, ... con el tamaño del área visible.
return function(entrada)
  local maquina = manager.machine
  local pantalla = maquina.screens[":screen"]
  local cada = tonumber(os.getenv("MAME_CADA") or "250")
  local desde = tonumber(os.getenv("MAME_DESDE") or "0")
  local ultimo = tonumber(os.getenv("MAME_CUADROS") or "3000")

  emu.register_frame_done(function()
    local ok, e = pcall(function()
      local k = pantalla:frame_number()
      if k >= desde and (k + 1) % cada == 0 then maquina.video:snapshot() end
      if entrada.poner then entrada.poner(k) end
      if k >= ultimo then maquina:exit() end
    end)
    if not ok then
      print("captura.lua: ERROR " .. tostring(e))
      maquina:exit()
    end
  end)
end
