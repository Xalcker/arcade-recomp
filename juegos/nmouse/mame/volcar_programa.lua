-- Lo que MAME ve de las ROM de Naughty Mouse, para compararlo con `nmouserun --comprobar --volcar`: placas/namco-pacman/mame/volcar_programa.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/namco-pacman/mame/volcar_programa.lua")()
