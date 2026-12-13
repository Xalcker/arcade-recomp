-- Reproduce la entrada de prueba de ssrun (monedas y botones) y guarda una captura cada 250 cuadros.
-- La captura k se toma al terminar el cuadro k (ssrun la toma cuando (k + 1) % 250 == 0).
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
local modo_juego = tonumber(os.getenv("MAME_JUEGO") or "0")  -- 1 o 2: misma entrada que ssrun --juego / --juego2
local cada = tonumber(os.getenv("MAME_CADA") or "250")
local ultimo_cuadro = tonumber(os.getenv("MAME_CUADROS") or "3000")

local function paso()
  local k = pantalla:frame_number()
  -- entrada que verá el cuadro siguiente
  moneda:set_value((k % 500 >= 100 and k % 500 < 103) and 1 or 0)
  local m = 1 << (((k // 40) * 7 + 1) % 8)
  local pulsado = (k % 40 < 8)
  if k >= 800 and k < 810 then m = 0x10; pulsado = true end
  if modo_juego == 1 and k >= 810 then
    local arriba = (k // 100) % 4 == 1 and k % 100 < 20
    local abajo = (k // 100) % 4 == 3 and k % 100 < 20
    m = 0x02 | ((k % 6 < 3) and 0x10 or 0) | ((k % 50 < 5) and 0x20 or 0) | (arriba and 0x04 or 0) | (abajo and 0x08 or 0)
    pulsado = true
  elseif modo_juego == 2 and k >= 810 then
    local fase = (k // 60) % 8
    m = 0x02
    if k % 6 < 3 then m = m | 0x10 end
    if k % 60 < 25 then m = m | 0x20 end
    if fase == 2 or fase == 3 then m = m | 0x04 end
    if fase == 6 then m = m | 0x08 end
    pulsado = true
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
