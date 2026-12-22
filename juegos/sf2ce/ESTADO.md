# Estado de sf2ce

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/validar_juego.py juegos/sf2ce --roms <roms>/sf2ce --mame <mame 0.289>`: 0 errores; 39 sets, la ficha coincide con MAME y 847 archivos coinciden en tamaño, CRC-32 y SHA-1 | 2026-12-22 | [#42](https://github.com/Xalcker/arcade-recomp/pull/42) | Hay 3 ROM sin buen volcado en MAME que no se comprueban. Los archivos que el set «merged» guarda con otro nombre se copiaron a la carpeta de su clon por SHA-1 |
| G1 CPU y ROM | hecha | `python -m unittest discover -s placas/cps1/tests -p "test_*.py"` con `CPS1_ROMS`, `MAME_EXE` (0.289), `MAME_ROMPATH` y `SST_M68K`: 5 pruebas, todas bien. (1) `sf2cecheck <roms>/sf2ce --set <set> --correr 200000`: los 39 sets cargan (tamaño, CRC-32 y SHA-1 de cada archivo) y el 68000 corre 200 000 instrucciones sin detenerse y sin más excepciones que los `TRAP` del programa. (2) Con `placas/cps1/mame/volcar_regiones.lua`, en todos los sets las regiones maincpu, gfx, audiocpu y oki son idénticas byte a byte a las de MAME (salvo lo que MAME no tiene volcado, que aquí queda en ceros), las direcciones que se comportan como RAM son las mismas y 8 direcciones sin dispositivo se leen igual. (3) SingleStepTests con la cabecera de `placas/cps1/src`: 1 000 058 de 1 000 058 en el intérprete y en el camino del código generado. (4) `test_cps1.c` detecta 10 cambios hechos a propósito en el cargador y el bus | 2026-12-22 | [#43](https://github.com/Xalcker/arcade-recomp/pull/43) | A `sf2amf` le falta en MAME un volcado del programa. `sf2bhh`, `sf2dongb`, `sf2rb` y `sf2rb2` tienen un chip de protección en la ventana de ROM, para G2. |
| G2 Arranque | pendiente | | | | |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada y aceptada).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
