# Estado de xmen

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/ficha_desde_mame.py xmen --clones todos --carpeta juegos --mame …` (MAME 0.289): 11 sets y 143 ROM con CRC-32 y SHA-1. `python tools/alta/validar_juego.py juegos/xmen --roms … --mame …`: la ficha coincide con MAME en los 11 sets y los 143 archivos coinciden en tamaño, CRC-32 y SHA-1; 0 errores (2 avisos: los campos de G1 y G2, y la sección de sets que no se soportan). `python tools/pruebas.py` con las ROM, MAME y las SingleStepTests sobre el árbol `c31dc7c` (la rama del PR 74): todo pasó; la diferencia con esta rama son `ESTADO.md` y la ficha nueva de xmen, sin código | 2026-12-23 | [72](https://github.com/Xalcker/arcade-recomp/pull/72) | Fuera del alta: `xmen6p` y `xmen6pu` (6 jugadores en dos pantallas) y el bootleg `xmenabl` (otro hardware); van a la revisión final |
| G1 CPU y ROM | pendiente | | | | |
| G2 Arranque | pendiente | | | | |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
