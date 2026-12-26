# Estado de puckman

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/nuevo_juego.py puckman --clones todos --mame …` (MAME 0.289): 41 sets, 579 ROM con CRC-32 y SHA-1. `python tools/alta/validar_juego.py juegos/puckman --roms … --mame …`: la ficha coincide con MAME en los 41 sets y los 579 archivos coinciden en tamaño, CRC-32 y SHA-1; sin archivos del juego versionados; 0 errores (1 aviso: los campos que se rellenan de G1 a G5). `python tools/pruebas.py` por partes, con las ROM, MAME y las SingleStepTests del 68000, sobre el commit `14d6310` (la rama de este PR; después solo cambian este archivo y la procedencia de la ficha): 442 pruebas sin ninguna falla (19 se saltan: las que piden los repos de antes de Sunset, Simpsons y retrorecomp, las SingleStepTests del Z80 y las tres partidas largas opcionales), y los diez juegos compilan sin avisos y pasan `ctest` | 2026-12-25 | [99](https://github.com/Xalcker/arcade-recomp/pull/99) | El chasis es para placas con 68000. Antes de G1 se abre al Z80, en su propio PR |
| G1 CPU y ROM | hecha | Sus pruebas, con las ROM y MAME 0.289, sobre el árbol `c896dc3` (la rama de G1; después solo cambian este archivo y el README corto): todas pasan. Dentro: los 41 sets cargan (tamaño, CRC-32 y SHA-1) y lo dañado o ausente se rechaza con su mensaje; los 32 KB de ROM que ve el Z80, las demás regiones y 13 lecturas de prueba, con sus espejos, son byte a byte las de MAME en los 41; el Z80 corre 200 000 instrucciones de cada set desde el reset. Además, la batería completa de `python tools/pruebas.py`, por partes, con las ROM, MAME 0.289 y las SingleStepTests, sobre el árbol `36fa258`: de 493 pruebas (19 saltadas) falló una, porque `juegos/puckman/mame/entrada.lua` repetía la regla común de la entrada de prueba, y los once juegos compilan sin avisos y pasan `ctest`. Corregido ese archivo, que es lo único que cambia y solo lo leen las pruebas de Pac-Man, se repitieron esa prueba y todas las de Pac-Man sobre el árbol `9c3ca3c`: todas pasan. Los dos árboles son los de G7, que lleva todo este código: una sola batería para las siete compuertas, como aceptó el usuario el 2026-12-25 | 2026-12-25 | [101](https://github.com/Xalcker/arcade-recomp/pull/101) | — |
| G2 Arranque | pendiente | | | | |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
