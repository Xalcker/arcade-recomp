# Estado de ffight

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/ficha_desde_mame.py ffight --clones todos --carpeta juegos --mame …` (MAME 0.289): 13 sets, 324 ROM con CRC-32 y SHA-1. `python tools/alta/validar_juego.py juegos/ffight --roms … --mame …`: la ficha coincide con MAME en los 13 sets y 323 archivos de las ROM coinciden en tamaño, CRC-32 y SHA-1; sin archivos del juego versionados; 0 errores (1 aviso: los apartados que se rellenan en G1 y G2). `python tools/pruebas.py` con las ROM y MAME definidas, sobre `main` más esta ficha: todo pasó (105 min) | 2026-12-23 | [49](https://github.com/Xalcker/arcade-recomp/pull/49) | El archivo que falta de los 324 es un PLD de `ffightjh` que MAME da sin volcado |
| G1 CPU y ROM | pendiente | | | | |
| G2 Arranque | pendiente | | | | |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
