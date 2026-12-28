-- Lo que MAME ve de las ROM de Woodpecker, para compararlo con `woodpeckrun --comprobar --volcar`: placas/namco-pacman/mame/volcar_programa.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcar_programa.lua")()
