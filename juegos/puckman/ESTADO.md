# Estado de puckman

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/nuevo_juego.py puckman --clones todos --mame …` (MAME 0.289): 41 sets, 579 ROM con CRC-32 y SHA-1. `python tools/alta/validar_juego.py juegos/puckman --roms … --mame …`: la ficha coincide con MAME en los 41 sets y los 579 archivos coinciden en tamaño, CRC-32 y SHA-1; sin archivos del juego versionados; 0 errores (1 aviso: los campos que se rellenan de G1 a G5). `python tools/pruebas.py` por partes, con las ROM, MAME y las SingleStepTests del 68000, sobre el commit `14d6310` (la rama de este PR; después solo cambian este archivo y la procedencia de la ficha): 442 pruebas sin ninguna falla (19 se saltan: las que piden los repos de antes de Sunset, Simpsons y retrorecomp, las SingleStepTests del Z80 y las tres partidas largas opcionales), y los diez juegos compilan sin avisos y pasan `ctest` | 2026-12-25 | [99](https://github.com/Xalcker/arcade-recomp/pull/99) | El chasis es para placas con 68000. Antes de G1 se abre al Z80, en su propio PR |
| G1 CPU y ROM | pendiente | | | | |
| G2 Arranque | pendiente | | | | |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
