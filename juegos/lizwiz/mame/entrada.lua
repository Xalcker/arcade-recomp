-- La entrada de prueba de Lizard Wizard en MAME, la de su placa: placas/namco-pacman/mame/entrada.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
return dofile(aqui .. "../../../placas/namco-pacman/mame/entrada.lua")
