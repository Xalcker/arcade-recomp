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
local ultimo_cuadro = tonumber(os.getenv("MAME_CUADROS") or "3000")

local function paso()
  local k = pantalla:frame_number()
  -- entrada que verá el cuadro siguiente
  moneda:set_value((k % 500 >= 100 and k % 500 < 103) and 1 or 0)
  local m = 1 << (((k // 40) * 7 + 1) % 8)
  local pulsado = (k % 40 < 8)
  if k >= 800 and k < 810 then m = 0x10; pulsado = true end
  for b = 0, 5 do p1[b]:set_value((pulsado and (m & (1 << b)) ~= 0) and 1 or 0) end
  if (k + 1) % 250 == 0 then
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
