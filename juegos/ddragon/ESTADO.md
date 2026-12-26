# Estado de ddragon

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/nuevo_juego.py ddragon --clones todos` (MAME 0.289): camino D, 8 sets, 184 ROM con CRC-32 y SHA-1. `python tools/alta/validar_juego.py juegos/ddragon --roms … --mame …`: la ficha coincide con MAME en los 8 sets y los 184 archivos de las ROM coinciden en tamaño, CRC-32 y SHA-1; sin archivos del juego versionados; 0 errores (1 aviso: los campos que se rellenan en G1 y G2). `python tools/pruebas.py --hilos 2` con las ROM, MAME y las SingleStepTests definidas, sobre una copia de esta rama (desde entonces solo cambió este archivo): todo pasó | 2026-12-26 | [116](https://github.com/Xalcker/arcade-recomp/pull/116) | Quedan fuera los clones que son otro hardware o que MAME marca como preliminares (ver la ficha) |
| G1 CPU y ROM | hecha | `python tools/pruebas.py --hilos 3` con las ROM, MAME 0.289 y las SingleStepTests, sobre una copia del árbol `a74295f`, que ya tenía escritas las compuertas G1 a G7 (desde entonces solo cambiaron este archivo y una frase de la ficha): todo pasó. Dentro, las pruebas `g1` de `juegos/ddragon/tests`: el cargador de los 8 sets coincide con la ficha (CRC-32 y SHA-1), y sin las ROM lo dice; la CPU corre desde el reset en todos; las ROM de las tres CPU, de los gráficos y de las voces, y las lecturas sin dispositivo, son las de MAME. El 6809 no tiene SingleStepTests: `nucleos/m6809` y `nucleos/hd6301` se comparan con MAME acceso por acceso, con programas inventados. `validar_juego.py --roms --mame`: 0 errores | 2026-12-26 | [122](https://github.com/Xalcker/arcade-recomp/pull/122) | — |
| G2 Arranque | hecha | `python tools/pruebas.py --hilos 3` con las ROM, MAME 0.289 y las SingleStepTests, sobre una copia del árbol `a74295f`, que ya tenía escritas las compuertas G1 a G7 (desde entonces solo cambiaron este archivo y una frase de la ficha): todo pasó. Dentro, las pruebas `g2`: el volcado de `ddragonrun` es el de MAME en los 8 sets (6000 cuadros del padre y 1500 de cada clon; las 8 regiones de las tres CPU, con sus pilas, y todos los sucesos), y cada interrupción cae con el mismo nivel y PC, siempre 3 ciclos después (MAME anota la lectura del vector y aquí, el final de la entrada). Aparte, con el padre, 6000 cuadros: 97 737 interrupciones, ninguna distinta. `validar_juego.py --roms --mame`: 0 errores | 2026-12-26 | [123](https://github.com/Xalcker/arcade-recomp/pull/123) | — |
| G3 Recompilación | en curso | | | | |
| G4 Vídeo | en curso | | | | |
| G5 Sonido | en curso | | | | |
| G6 Partida | en curso | | | | |
| G7 Cierre | en curso | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
