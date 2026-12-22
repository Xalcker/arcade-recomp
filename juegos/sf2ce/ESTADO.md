# Estado de sf2ce

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/validar_juego.py juegos/sf2ce --roms <roms>/sf2ce --mame <mame 0.289>`: 0 errores; 39 sets, la ficha coincide con MAME y 847 archivos coinciden en tamaño, CRC-32 y SHA-1 | 2026-12-22 | [#42](https://github.com/Xalcker/arcade-recomp/pull/42) | Hay 3 ROM sin buen volcado en MAME que no se comprueban. Los archivos que el set «merged» guarda con otro nombre se copiaron a la carpeta de su clon por SHA-1 |
| G1 CPU y ROM | pendiente | | | | |
| G2 Arranque | pendiente | | | | |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada y aceptada).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
