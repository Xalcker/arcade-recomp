-- volcar_programa.lua sin la carpeta de ningún juego: la corre tools/medir_juego.py, que mide los que todavía no la tienen.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "volcar_programa.lua")()
