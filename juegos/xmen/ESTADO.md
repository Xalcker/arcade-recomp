# Estado de xmen

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/ficha_desde_mame.py xmen --clones todos --carpeta juegos --mame …` (MAME 0.289): 11 sets y 143 ROM con CRC-32 y SHA-1. `python tools/alta/validar_juego.py juegos/xmen --roms … --mame …`: la ficha coincide con MAME en los 11 sets y los 143 archivos coinciden en tamaño, CRC-32 y SHA-1; 0 errores (2 avisos: los campos de G1 y G2, y la sección de sets que no se soportan). `python tools/pruebas.py` con las ROM, MAME y las SingleStepTests sobre el árbol `c31dc7c` (la rama del PR 74): todo pasó; la diferencia con esta rama son `ESTADO.md` y la ficha nueva de xmen, sin código | 2026-12-23 | [72](https://github.com/Xalcker/arcade-recomp/pull/72) | Fuera del alta: `xmen6p` y `xmen6pu` (6 jugadores en dos pantallas) y el bootleg `xmenabl` (otro hardware); van a la revisión final |
| G1 CPU y ROM | hecha | `python tools/pruebas.py` con las ROM, MAME 0.289 y las SingleStepTests sobre el árbol `62412dc` (la rama de G1 con `main`): todo pasó. Dentro, las pruebas de `juegos/xmen/tests`: el cargador lee los 11 sets (143 archivos con CRC-32 y SHA-1) y rechaza los dañados, truncados o ausentes; la ventana de ROM del 68000 de cada set, las regiones del Z80, de gráficos y de muestras del padre y las lecturas sin dispositivo son las de MAME; las SingleStepTests del 68000 con el bus de la placa pasan 1 000 058 de 1 000 058 | 2026-12-24 | [75](https://github.com/Xalcker/arcade-recomp/pull/75) | — |
| G2 Arranque | hecha | `python tools/pruebas.py` con las ROM, MAME 0.289 y las SingleStepTests sobre el árbol `8d6fb4a` (la rama de G2 con `main`): todo pasó. Dentro: los 11 sets arrancan con un volcado válido y determinista; en 600 entradas a la IRQ de nivel 3 (3000 en el padre) los hashes de las memorias y los eventos son los de MAME; en 3000 cuadros del padre las IRQ (más de 4000) caen con el mismo nivel y PC apilada que en MAME, y los toques al perro guardián (más de 2000) también; las SingleStepTests con la placa pasan todas | 2026-12-24 | [76](https://github.com/Xalcker/arcade-recomp/pull/76) | Explicado: el ciclo de cada IRQ sale 6 más que en MAME (aquí se anota al terminar de leer el vector; MAME, al empezar) y el de cada toque al perro guardián, 4 más (MAME da la hora al empezar el acceso; con `CLR.B`, 0) |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
