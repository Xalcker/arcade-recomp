-- Los ciclos del 68000 de los juegos de Neo Geo en MAME: cada IRQ y cada toque al perro guardián, con la entrada de prueba de la placa. Las
-- opciones, en placas/comun/mame/medir_tiempos.lua. Lo llama el guion de cada juego: (su entrada).
-- La hora va fija, como en volcado_cuadros.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""

return function(entrada)
  dofile(aqui .. "../../comun/mame/medir_tiempos.lua") {
    reloj = 12000000,
    niveles = { 1, 2, 3 },            -- vblank, posición y encendido
    perro = 0x300000,
    entrada = entrada,
  }
end
