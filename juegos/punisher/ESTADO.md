# Estado de punisher

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/auto.py punisher` con las ROM y MAME 0.289: pruebas corridas: 1; sets: 4; sin fallos | 2026-12-28 | [153](https://github.com/Xalcker/arcade-recomp/pull/153) |  |
| G1 CPU y ROM | hecha | `python tools/alta/auto.py punisher` con las ROM y MAME 0.289: pruebas corridas: 2; sets: 4; sin fallos | 2026-12-28 | [153](https://github.com/Xalcker/arcade-recomp/pull/153) |  |
| G2 Arranque | hecha | `python tools/alta/auto.py punisher` con las ROM y MAME 0.289: pruebas corridas: 3; sets: 4; sin fallos | 2026-12-28 | [153](https://github.com/Xalcker/arcade-recomp/pull/153) |  |
| G3 Recompilación | hecha | `python tools/alta/auto.py punisher` con las ROM y MAME 0.289: pruebas corridas: 3; sets: 4; sin fallos | 2026-12-28 | [153](https://github.com/Xalcker/arcade-recomp/pull/153) |  |
| G4 Vídeo | hecha | `python tools/alta/auto.py punisher` con las ROM y MAME 0.289: pruebas corridas: 1; sets: 4; sin fallos | 2026-12-28 | [153](https://github.com/Xalcker/arcade-recomp/pull/153) |  |
| G5 Sonido | hecha | `python tools/alta/auto.py punisher` con las ROM y MAME 0.289: pruebas corridas: 1; sets: 4; sin fallos | 2026-12-28 | [153](https://github.com/Xalcker/arcade-recomp/pull/153) |  |
| G6 Partida | hecha | `python tools/alta/auto.py punisher` con las ROM y MAME 0.289: pruebas corridas: 2; sets: 4; sin fallos | 2026-12-28 | [153](https://github.com/Xalcker/arcade-recomp/pull/153) |  |
| G7 Cierre | hecha | `python tools/alta/auto.py punisher` con las ROM y MAME 0.289: pruebas corridas: 2; sets: 4; sin fallos. **Desde el lanzador,** sin nadie a los mandos (2026-12-28): `arcade --verificar punisher` lo da por completo, `arcade --preparar punisher` lo recompila y `arcade punisher --cuadros 2600 --sin-ritmo --guion ...`, que mete moneda, Start y botones, corre el código recompilado con audio, sale con 0 y su foto muestra la partida en marcha | 2026-12-28 | [153](https://github.com/Xalcker/arcade-recomp/pull/153) | Falta que alguien lo juegue en la ventana |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
