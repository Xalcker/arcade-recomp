# Estado de snowbros

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/ficha_desde_mame.py snowbros --clones todos --carpeta juegos --mame …` (MAME 0.289): 6 sets, 24 ROM con CRC-32 y SHA-1. `python tools/alta/validar_juego.py juegos/snowbros --roms … --mame …`: la ficha coincide con MAME en los 6 sets y los 24 archivos de las ROM coinciden en tamaño, CRC-32 y SHA-1; sin archivos del juego versionados; 0 errores (1 aviso: los campos que se rellenan en G1 y G2). `python tools/pruebas.py` con las ROM, MAME y las SingleStepTests definidas, sobre `main` más esta ficha: todo pasó | 2026-12-23 | [61](https://github.com/Xalcker/arcade-recomp/pull/61) | — |
| G1 CPU y ROM | pendiente | | | | |
| G2 Arranque | pendiente | | | | |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
