# Estado de snowbros

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/ficha_desde_mame.py snowbros --clones todos --carpeta juegos --mame …` (MAME 0.289): 6 sets, 24 ROM con CRC-32 y SHA-1. `python tools/alta/validar_juego.py juegos/snowbros --roms … --mame …`: la ficha coincide con MAME en los 6 sets y los 24 archivos de las ROM coinciden en tamaño, CRC-32 y SHA-1; sin archivos del juego versionados; 0 errores (1 aviso: los campos que se rellenan en G1 y G2). `python tools/pruebas.py` con las ROM, MAME y las SingleStepTests definidas, sobre `main` más esta ficha: todo pasó | 2026-12-23 | [61](https://github.com/Xalcker/arcade-recomp/pull/61) | — |
| G1 CPU y ROM | hecha | `python tools/pruebas.py` con las ROM, MAME 0.289 y las SingleStepTests definidas, sobre el árbol de esta rama antes de traer el PR 60 (SF2, que no toca `juegos/snowbros`): todo pasó. Dentro, las 14 pruebas de `juegos/snowbros/tests`: el cargador de los 6 sets coincide con la ficha (CRC-32 y SHA-1) y rechaza archivos dañados, truncados o ausentes; la ROM del 68000 y las lecturas sin dispositivo son las de MAME; y el 68000 con la placa de este juego da 1 000 058 de 1 000 058 SingleStepTests. `validar_juego.py --roms --mame`: 0 errores (1 aviso: los campos que se rellenan en G2) | 2026-12-23 | [62](https://github.com/Xalcker/arcade-recomp/pull/62) | — |
| G2 Arranque | hecha | `python tools/pruebas.py` con las ROM, MAME 0.289 y las SingleStepTests, sobre el árbol de la rama antes de traer `main` (desde entonces solo cambiaron archivos `ESTADO.md`): todo pasó. Dentro, las 17 pruebas de `juegos/snowbros/tests`: el volcado de `snowbrosrun` es el de MAME en los 6 sets (6000 cuadros del padre y 600 de cada clon, todos los hashes y eventos); en 1500 fotogramas cada IRQ cae con el mismo nivel y PC, 6 ciclos después (se anota al terminar de leer el vector), y cada toque del perro guardián 4 ciclos después (MAME da la hora al empezar el acceso). Aparte, con el padre: `oraculo.py validar` en los dos volcados y `comparar`: iguales en 6000 cuadros. Mover una línea la IRQ de nivel 4 en una copia hace fallar la comparación de ciclos. `validar_juego.py --roms --mame --volcado`: 0 errores, 0 avisos | 2026-12-23 | [64](https://github.com/Xalcker/arcade-recomp/pull/64) | — |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
