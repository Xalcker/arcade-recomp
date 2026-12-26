# Estado de pengo

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/nuevo_juego.py` con el padre y el clon `pengoj` (MAME 0.289): 2 sets, 28 ROM con CRC-32 y SHA-1, y el esqueleto de un juego con Z80. `python tools/alta/validar_juego.py juegos/pengo --roms … --mame …`: la ficha coincide con MAME en los 2 sets y los 28 archivos coinciden en tamaño, CRC-32 y SHA-1; 0 errores (los avisos son los huecos que se rellenan de G1 a G7) | 2026-12-26 | [111](https://github.com/Xalcker/arcade-recomp/pull/111) | Fuera, por ahora, los clones cifrados que lista la ficha: el Z80 lee otra cosa al buscar una instrucción que como dato, y `nucleos/z80` solo tiene un programa |
| G1 CPU y ROM | pendiente | | | | |
| G2 Arranque | pendiente | | | | |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
