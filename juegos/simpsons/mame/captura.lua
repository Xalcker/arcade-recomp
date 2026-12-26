-- Capturas de pantalla de The Simpsons en MAME, con la entrada de prueba de entrada.lua (la misma del volcado). Las opciones y un
-- ejemplo, en placas/comun/mame/captura.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/captura.lua")(dofile(aqui .. "entrada.lua"))
