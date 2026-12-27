# Estado de 1941

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/auto.py 1941` con las ROM y MAME 0.289: pruebas corridas: 1; sets: 4; sin fallos | 2026-12-27 | [139](https://github.com/Xalcker/arcade-recomp/pull/139) |  |
| G1 CPU y ROM | hecha | `python tools/alta/auto.py 1941` con las ROM y MAME 0.289: pruebas corridas: 2; sets: 4; sin fallos | 2026-12-27 | [139](https://github.com/Xalcker/arcade-recomp/pull/139) |  |
| G2 Arranque | hecha | `python tools/alta/auto.py 1941` con las ROM y MAME 0.289: pruebas corridas: 2; sets: 4; sin fallos | 2026-12-27 | [139](https://github.com/Xalcker/arcade-recomp/pull/139) |  |
| G3 Recompilación | hecha | `python tools/alta/auto.py 1941` con las ROM y MAME 0.289: pruebas corridas: 3; sets: 4; sin fallos | 2026-12-27 | [139](https://github.com/Xalcker/arcade-recomp/pull/139) |  |
| G4 Vídeo | hecha | `python tools/alta/auto.py 1941` con las ROM y MAME 0.289: pruebas corridas: 1; sets: 4; sin fallos | 2026-12-27 | [139](https://github.com/Xalcker/arcade-recomp/pull/139) |  |
| G5 Sonido | hecha | `python tools/alta/auto.py 1941` con las ROM y MAME 0.289: pruebas corridas: 1; sets: 4; sin fallos | 2026-12-27 | [139](https://github.com/Xalcker/arcade-recomp/pull/139) |  |
| G6 Partida | hecha | `python tools/alta/auto.py 1941` con las ROM y MAME 0.289: pruebas corridas: 2; sets: 4; sin fallos | 2026-12-27 | [139](https://github.com/Xalcker/arcade-recomp/pull/139) | Con juego libre y las monedas A en 3 por 1 el juego se puede caer, también en MAME, y desde ahí la pila no es idéntica (ver la ficha). Aceptada por el usuario el 2026-12-27 |
| G7 Cierre | hecha | `python tools/alta/auto.py 1941` con las ROM y MAME 0.289: pruebas corridas: 2; sets: 4; sin fallos. **Desde el lanzador,** sin nadie a los mandos (2026-12-27): `arcade --verificar 1941` lo da por completo, `arcade --preparar 1941` lo recompila y `arcade 1941 --cuadros 2600 --sin-ritmo --guion ...`, que mete moneda, Start y botones, corre el código recompilado con audio, sale con 0 y su foto muestra la partida en marcha | 2026-12-27 | [139](https://github.com/Xalcker/arcade-recomp/pull/139) | Falta que alguien lo juegue en la ventana |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
