-- Misma entrada que captura.lua; al terminar el cuadro MAME_CUADRO vuelca la RAM principal, la de sprites,
-- la paleta y la del K052109 a volcado_*.bin en la carpeta actual y sale.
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
local objetivo = tonumber(os.getenv("MAME_CUADRO") or "1499")
local mem = manager.machine.devices[":maincpu"].spaces["program"]

local function volcar(nombre, base, tam)
  local f = io.open(nombre, "wb")
  local partes = {}
  for a = base, base + tam - 1 do partes[#partes + 1] = string.char(mem:read_u8(a)) end
  f:write(table.concat(partes))
  f:close()
end

local function paso()
  local k = pantalla:frame_number()
  moneda:set_value((k % 500 >= 100 and k % 500 < 103) and 1 or 0)
  local m = 1 << (((k // 40) * 7 + 1) % 8)
  local pulsado = (k % 40 < 8)
  if k >= 800 and k < 810 then m = 0x10; pulsado = true end
  for b = 0, 5 do p1[b]:set_value((pulsado and (m & (1 << b)) ~= 0) and 1 or 0) end
  if k == objetivo then
    volcar("volcado_ram.bin", 0x104000, 0x4000)
    volcar("volcado_spr.bin", 0x180000, 0x4000)
    volcar("volcado_pal.bin", 0x140000, 0x1000)
    print("volcado hecho en", k)
    manager.machine:exit()
  end
end

emu.register_frame_done(function()
  local ok, e = pcall(paso)
  if not ok then print("ERROR", e) end
  io.stdout:flush()
end)
