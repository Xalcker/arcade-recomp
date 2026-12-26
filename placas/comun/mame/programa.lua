-- Un programa inventado en lugar del que trae el set, con sus gráficos y su sonido, y las capturas de captura.lua (con sus opciones).
-- Es lo mismo que hace `<id>run --programa`. Lo usa tests/programa_al_azar.py.
--
--   MAME_PROGRAMA   el archivo del programa, que va desde la dirección 0. Lo que sobra de la ROM queda en 0
if programa_puesto then return end              -- MAME vuelve a correr el guion en cada reinicio del perro guardián
programa_puesto = true
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local f = assert(io.open(os.getenv("MAME_PROGRAMA"), "rb"))
local bytes = f:read("a")
f:close()
local rom = manager.machine.memory.regions[":maincpu"]
assert(#bytes <= rom.size, "MAME_PROGRAMA: no cabe en la ROM")
for i = 1, rom.size do rom:write_u8(i - 1, bytes:byte(i) or 0) end
dofile(aqui .. "captura.lua")({})
