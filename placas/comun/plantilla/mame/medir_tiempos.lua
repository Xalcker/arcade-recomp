-- Los ciclos del @CPU@ en MAME: cada IRQ y cada toque al perro guardián, con la entrada de prueba de entrada.lua. Las opciones, en
-- placas/comun/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/medir_tiempos.lua") {
  reloj = @RELOJ@,
  @IRQ_MEDIR@
  perro = @PERRO@,             -- POR COMPLETAR (G2): la dirección del perro guardián, o nada si no tiene
  entrada = dofile(aqui .. "entrada.lua"),
}
