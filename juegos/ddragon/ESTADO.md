# Estado de ddragon

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/nuevo_juego.py ddragon --clones todos` (MAME 0.289): camino D, 8 sets, 184 ROM con CRC-32 y SHA-1. `python tools/alta/validar_juego.py juegos/ddragon --roms … --mame …`: la ficha coincide con MAME en los 8 sets y los 184 archivos de las ROM coinciden en tamaño, CRC-32 y SHA-1; sin archivos del juego versionados; 0 errores (1 aviso: los campos que se rellenan en G1 y G2). `python tools/pruebas.py --hilos 2` con las ROM, MAME y las SingleStepTests definidas, sobre una copia de esta rama (desde entonces solo cambió este archivo): todo pasó | 2026-12-26 | [116](https://github.com/Xalcker/arcade-recomp/pull/116) | Quedan fuera los clones que son otro hardware o que MAME marca como preliminares (ver la ficha) |
| G1 CPU y ROM | pendiente | | | | |
| G2 Arranque | pendiente | | | | |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
