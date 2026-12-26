-- Un programa inventado en lugar del de Pac-Man, con los gráficos y las formas de onda de su ROM, y las capturas de
-- placas/comun/mame/captura.lua (con sus opciones). Lo usa tests/test_puckman.py.
--
--   MAME_PROGRAMA   el archivo del programa: 16 KB
if puckman_programa then return end             -- MAME vuelve a correr el guion en cada reinicio del perro guardián
puckman_programa = true
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
local f = assert(io.open(os.getenv("MAME_PROGRAMA"), "rb"))
local bytes = f:read("a")
f:close()
local rom = manager.machine.memory.regions[":maincpu"]
for i = 1, 0x4000 do rom:write_u8(i - 1, bytes:byte(i)) end
dofile(aqui .. "../../../placas/comun/mame/captura.lua")({})
