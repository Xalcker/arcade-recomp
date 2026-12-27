# Estado de unsquad

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/auto.py unsquad` con las ROM y MAME 0.289: pruebas corridas: 1; sets: 2; sin fallos | 2026-12-26 | [138](https://github.com/Xalcker/arcade-recomp/pull/138) |  |
| G1 CPU y ROM | hecha | `python tools/alta/auto.py unsquad` con las ROM y MAME 0.289: pruebas corridas: 2; sets: 2; sin fallos | 2026-12-26 | [138](https://github.com/Xalcker/arcade-recomp/pull/138) |  |
| G2 Arranque | hecha | `python tools/alta/auto.py unsquad` con las ROM y MAME 0.289: pruebas corridas: 2; sets: 2; sin fallos | 2026-12-26 | [138](https://github.com/Xalcker/arcade-recomp/pull/138) |  |
| G3 Recompilación | hecha | `python tools/alta/auto.py unsquad` con las ROM y MAME 0.289: pruebas corridas: 3; sets: 2; sin fallos | 2026-12-26 | [138](https://github.com/Xalcker/arcade-recomp/pull/138) |  |
| G4 Vídeo | hecha | `python tools/alta/auto.py unsquad` con las ROM y MAME 0.289: pruebas corridas: 1; sets: 2; sin fallos | 2026-12-26 | [138](https://github.com/Xalcker/arcade-recomp/pull/138) |  |
| G5 Sonido | hecha | `python tools/alta/auto.py unsquad` con las ROM y MAME 0.289: pruebas corridas: 1; sets: 2; sin fallos | 2026-12-26 | [138](https://github.com/Xalcker/arcade-recomp/pull/138) |  |
| G6 Partida | hecha | `python tools/alta/auto.py unsquad` con las ROM y MAME 0.289: pruebas corridas: 2; sets: 2; sin fallos | 2026-12-26 | [138](https://github.com/Xalcker/arcade-recomp/pull/138) |  |
| G7 Cierre | hecha | `python tools/alta/auto.py unsquad` con las ROM y MAME 0.289: pruebas corridas: 2; sets: 2; sin fallos. **Desde el lanzador,** sin pantalla ni altavoz (2026-12-27): `arcade --verificar unsquad` lo da por completo, `arcade --preparar unsquad` lo recompila y `arcade unsquad --cuadros 1500 --sin-ritmo` corre el código recompilado con audio y sale con 0 | 2026-12-27 | [138](https://github.com/Xalcker/arcade-recomp/pull/138) | Falta que alguien lo juegue en la ventana |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
