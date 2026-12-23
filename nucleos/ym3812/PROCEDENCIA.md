# Procedencia de `nucleos/ym3812`

Por ahora solo están los **temporizadores y el estado** del YM3812 (OPL2). La síntesis no está: falta traer `ymfm_opl` (ymfm,
de Aaron Giles, BSD-3-Clause), el núcleo que usa MAME 0.289 para este chip.

| Archivo | Origen | Licencia |
|---|---|---|
| `opl2_temporizadores.c` y `.h` | Código de este repo. Los periodos, la recarga y el primer periodo corto del temporizador 2 siguen la lógica de `ymfm_fm.ipp`, ya presente en `nucleos/ym2151/opm_temporizadores.c`; el significado de los registros 2, 3 y 4 y del estado, la hoja de datos del YM3812. Los bits 1 y 2 del estado en 1 se midieron en MAME 0.289 | BSD-3-Clause (aviso en `opl2_temporizadores.c`) |

**Búsqueda de una alternativa MIT (2026-12-23):** `digital-sound-antiques/emu8950` es MIT; `aaronsgiles/ymfm` es BSD-3-Clause;
`Nuked-OPL2-Lite` es LGPL-2.1 y `YM3812-LLE` GPL-2.0 (no entran); `oplon` es MIT pero está escrito en Rust. Se elige `ymfm` para
la síntesis por ser permisiva, ser la que usa MAME para este chip (el audio se puede comparar muestra a muestra) y porque el repo
ya lleva un port suyo a C (`nucleos/ym2151`).

Lo usa `juegos/snowbros`.
