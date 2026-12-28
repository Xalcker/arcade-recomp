-- Las capturas de NAM-1975 en MAME, para compararlas con las de `nam1975run --png`. Las opciones y un ejemplo, en
-- placas/comun/mame/captura.lua. La hora de la máquina va fija con `-input_directory <carpeta> -playback fijo.inp` (placas/neogeo).
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/captura.lua")(dofile(aqui .. "../../../placas/neogeo/mame/entrada.lua"))
