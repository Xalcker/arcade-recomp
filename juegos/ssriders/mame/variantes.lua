-- Las 36 combinaciones de atenuado y sombra de `ssridersrun --png --variantes` en MAME: placas/konami-tmnt2/mame/variantes.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/konami-tmnt2/mame/variantes.lua")(dofile(aqui .. "entrada.lua"))
