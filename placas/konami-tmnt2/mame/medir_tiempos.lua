-- Los ciclos del 68000 de los juegos de la placa konami-tmnt2 en MAME: cada IRQ y cada toque al perro guardián. Las opciones, en
-- placas/comun/mame/medir_tiempos.lua. Lo llama el guion de cada juego con su entrada.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
return function(entrada)
  dofile(aqui .. "../../comun/mame/medir_tiempos.lua") {
    reloj = 16000000,
    niveles = { 4 },
    perro = 0x1C0400,
    perro_lee = true,                             -- los juegos lo tocan leyéndolo
    entrada = entrada,
  }
end
