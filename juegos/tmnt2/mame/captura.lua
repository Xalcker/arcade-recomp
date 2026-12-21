-- Capturas de pantalla de tmnt2 (y de sus clones) en MAME con la entrada de prueba de la ficha (la misma de volcado_cuadros.lua y
-- de `tmnt2run`). Guarda una captura cada MAME_CADA fotogramas de vídeo; la captura k se toma al terminar el fotograma k, que es
-- cuando `tmnt2run --png` guarda cuadro_<k + 1>.png (se compara con `oraculo.py imagenes`).
--
--   MAME_CADA       una captura cada N fotogramas (250)
--   MAME_CUADROS    el último fotograma (3000); al terminarlo, MAME sale
--   MAME_JUEGO      1 = la entrada al azar de `tmnt2run --juego` en vez de la de la ficha (0)
--   MAME_SEMILLA    la semilla de esa entrada (1)
--
-- Ejemplo (desde la carpeta de MAME; el padre y los clones, en subcarpetas, como en las pruebas):
--   set MAME_CADA=250
--   mame.exe tmnt2 -rompath "RUTA\roms\tmnt2;RUTA\roms" -autoboot_script RUTA\juegos\tmnt2\mame\captura.lua -video soft -window
--            -sound none -nothrottle -skip_gameinfo -snapshot_directory CARPETA_DE_CAPTURAS -seconds_to_run 100
-- Las capturas quedan en CARPETA_DE_CAPTURAS\tmnt2\0000.png, 0001.png, ...
local ports = manager.machine.ioport.ports
local function campo(puerto, mascara)
  for _, f in pairs(ports[puerto].fields) do
    if f.mask == mascara then return f end
  end
end
local moneda = campo(":COINS", 0x01)
local p1 = {}
for b = 0, 5 do p1[b] = campo(":P1", 1 << b) end

local pantalla = manager.machine.screens[":screen"]
local juego = (os.getenv("MAME_JUEGO") or "0") == "1"
local semilla = tonumber(os.getenv("MAME_SEMILLA") or "1")
local cada = tonumber(os.getenv("MAME_CADA") or "250")
local ultimo_cuadro = tonumber(os.getenv("MAME_CUADROS") or "3000")

-- Misma regla que entrada() de tools/tmnt2run.c (solo los seis bits que tiene el puerto P1 de MAME, y todo suelto al empezar
-- cada fotograma)
local function paso()
  local k = pantalla:frame_number()
  -- entrada que verá el fotograma siguiente
  moneda:set_value((k % 500 >= 100 and k % 500 < 103) and 1 or 0)
  local m, pulsado
  if juego then
    -- --juego: el botón 1 en los fotogramas 800-809 y, después, direcciones y botones al azar
    m, pulsado = 0, false
    if k >= 800 and k < 810 then m = 0x10; pulsado = true
    elseif k >= 810 then
      local r = ((k // 12) * 2654435761 + semilla) & 0xFFFFFFFF
      r = r ~ (r >> 15); r = (r * 2246822519) & 0xFFFFFFFF; r = r ~ (r >> 13)
      m = 1 << (r & 3)
      if (r & 0x100) ~= 0 then m = m | (1 << ((r >> 4) & 3)) end
      if k % 6 < 3 then m = m | 0x10 end
      if ((r >> 9) & 1) ~= 0 and k % 24 < 10 then m = m | 0x20 end
      pulsado = true
    end
  else
    m = 1 << (((k // 40) * 7 + semilla) % 8)
    pulsado = (k % 40 < 8)
    if k >= 800 and k < 810 then m = 0x10; pulsado = true end
  end
  for b = 0, 5 do p1[b]:set_value((pulsado and (m & (1 << b)) ~= 0) and 1 or 0) end
  if (k + 1) % cada == 0 then
    manager.machine.video:snapshot()
    print("captura", k)
  end
  if k >= ultimo_cuadro then print("fin") manager.machine:exit() end
end

emu.register_frame_done(function()
  local ok, e = pcall(paso)
  if not ok then print("ERROR", e) end
  io.stdout:flush()
end)
