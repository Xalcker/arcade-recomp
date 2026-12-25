-- Los ciclos del 68000 en MAME: cada IRQ y cada toque al perro guardián, con la entrada de prueba de entrada.lua. Las opciones, en
-- placas/comun/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/medir_tiempos.lua") {
  reloj = @RELOJ@,
  niveles = { 4 },              -- POR COMPLETAR (G2): los de src/mijuego_maquina.c
  perro = @PERRO@,             -- POR COMPLETAR (G2): la dirección del perro guardián, o nada si no tiene
  entrada = dofile(aqui .. "entrada.lua"),
}
