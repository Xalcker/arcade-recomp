-- Los ciclos de la CPU principal de los juegos de la placa technos-ddragon en MAME: cada IRQ, cada FIRQ y cada NMI, con la entrada de prueba de cada
-- uno. No hay perro guardián. Las opciones, en placas/comun/mame/medir_tiempos.lua. Lo llama el guion de cada juego: (su entrada.lua).
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
return function(entrada)
  dofile(aqui .. "../../comun/mame/medir_tiempos.lua") {
    reloj = 3000000,
    vectores = { { 1, 0xFFF8 }, { 2, 0xFFF6 }, { 3, 0xFFFC } },
    entrada = entrada,
  }
end
