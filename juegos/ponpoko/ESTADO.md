# Estado de ponpoko

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/validar_juego.py juegos/ponpoko --roms ... --mame ...`: 0 errores, con las ROM de los 3 sets | 2026-12-27 | [145](https://github.com/Xalcker/arcade-recomp/pull/145) | |
| G1 CPU y ROM | hecha | `python -m unittest discover -s juegos/ponpoko/tests -p "test_*.py" -k test_g1`, con las ROM y MAME 0.289: 6 pruebas, 1 saltada (la de los 68000). Los 3 sets cargan, y las ROM, las lecturas y las demás regiones son las de MAME | 2026-12-27 | [145](https://github.com/Xalcker/arcade-recomp/pull/145) | |
| G2 Arranque | hecha | Lo mismo con `-k test_g2`: los 3 sets arrancan como en MAME (memorias y sucesos), y cada IRQ y cada toque al perro guardián cae en su ciclo | 2026-12-27 | [145](https://github.com/Xalcker/arcade-recomp/pull/145) | |
| G3 Recompilación | hecha | Lo mismo con `-k test_g3`: un programa inventado y los 3 sets corren igual recompilados que con el intérprete | 2026-12-27 | [145](https://github.com/Xalcker/arcade-recomp/pull/145) | |
| G4 Vídeo | hecha | Lo mismo con `-k test_g4`: las capturas de los 3 sets, 600 fotogramas seguidos y un programa que escribe al azar se ven como en MAME, píxel a píxel | 2026-12-27 | [145](https://github.com/Xalcker/arcade-recomp/pull/145) | |
| G5 Sonido | hecha | Lo mismo con `-k test_g5` y `-k test_g2_y_g5`: el audio de los 3 sets y el de un programa que escribe al azar es el de MAME, muestra a muestra | 2026-12-27 | [145](https://github.com/Xalcker/arcade-recomp/pull/145) | |
| G6 Partida | hecha | Lo mismo con `-k test_g6`: la partida grabada pasa el primer nivel sin perder una vida; ella y la de dos jugadores son las de MAME en 12 000 cuadros (memorias, sucesos, audio y capturas), y también con cada valor de los interruptores. Con `CUADROS_PARTIDA=30000`, las dos en los 3 sets: iguales. Sin reinicios del perro guardián | 2026-12-27 | [145](https://github.com/Xalcker/arcade-recomp/pull/145) | |
| G7 Cierre | hecha | Lo mismo con `-k test_g7`: el driver cumple el contrato, y guarda y carga el estado. Con la familia de Pac-Man terminada, la batería completa (`python tools/pruebas.py --hilos 2`, con las ROM, MAME 0.289 y las SingleStepTests, sobre `3f9da76`): 931 pruebas, 36 saltadas, y los 41 juegos compilan; sin fallos | 2026-12-27 | [145](https://github.com/Xalcker/arcade-recomp/pull/145) | Falta que alguien lo juegue en la ventana |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
