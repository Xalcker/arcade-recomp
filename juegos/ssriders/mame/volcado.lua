-- Con la entrada de prueba de entrada.lua, al terminar el fotograma MAME_CUADRO (1499) vuelca la RAM principal, la de sprites y la
-- paleta a volcado_*.bin en la carpeta actual y sale.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local entrada = dofile(aqui .. "entrada.lua")
local pantalla = manager.machine.screens[":screen"]
local objetivo = tonumber(os.getenv("MAME_CUADRO") or "1499")
local mem = manager.machine.devices[":maincpu"].spaces["program"]

local function volcar(nombre, base, tam)
  local f = assert(io.open(nombre, "wb"))
  f:write(mem:read_range(base, base + tam - 1, 8))
  f:close()
end

local function paso()
  local k = pantalla:frame_number()
  if entrada.poner then entrada.poner(k) end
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
