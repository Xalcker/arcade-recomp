-- Los ciclos del Z80 en MAME: cada IRQ y cada toque al perro guardián, con la entrada de prueba de entrada.lua. Las opciones, en
-- placas/comun/mame/medir_tiempos.lua.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
dofile(aqui .. "../../../placas/comun/mame/medir_tiempos.lua") {
  reloj = 3072000,
  rutina = 0x38,                -- POR COMPLETAR (G2): en IM 2, vector = la dirección de su entrada de la tabla
  perro = 0x9000,             -- POR COMPLETAR (G2): la dirección del perro guardián, o nada si no tiene
  entrada = dofile(aqui .. "entrada.lua"),
}
