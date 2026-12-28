-- Lo que MAME ve de las ROM de NAM-1975: placas/neogeo/mame/volcar_programa.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/neogeo/mame/volcar_programa.lua")()
