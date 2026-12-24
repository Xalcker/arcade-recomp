# Procedencia de `nucleos/ym3812`

El YM3812 (OPL2): la síntesis (`opl2.c`) y los temporizadores con su registro de estado (`opl2_temporizadores.c`).

| Archivo | Origen | Licencia |
|---|---|---|
| `opl2.c` y `.h` | Port a C de `ymfm` (Aaron Giles) restringido al OPL2: `ymfm_opl.{h,cpp}` (`opl_registers_base<2>` y la salida del `ym3812`) y `ymfm.h`, `ymfm_fm.{h,ipp}` (el motor). Las tablas de seno, potencia e incrementos de la envolvente son las de `nucleos/ym2151/opm_tablas.h` | BSD-3-Clause (aviso en `opl2.c`) |
| `opl2_temporizadores.c` y `.h` | Código de este repo. Los periodos, la recarga y el primer periodo corto del temporizador 2 siguen la lógica de `ymfm_fm.ipp`; el significado de los registros 2, 3 y 4 y del estado, la hoja de datos del YM3812. Los bits 1 y 2 del estado en 1 se midieron en MAME 0.289 | BSD-3-Clause (aviso en `opl2_temporizadores.c`) |
| `cmp_opl2.cpp`, `opl2_secuencia.h`, `test_*` | Código de este repo: comparan el port con `ymfm` y vigilan que siga igual | MIT (este repo) |

## Fuente de `ymfm`

La de la etiqueta `mame0289` de `mamedev/mame`, la versión que usa el MAME de referencia (`3rdparty/ymfm/src`). Blobs de git:

| Archivo | Blob | Cómo se obtuvo |
|---|---|---|
| `ymfm_opl.cpp` | `46f93c708df1f51e913a4b0d02adb889f35adbe2` | Descargado de `mamedev/mame` (2026-12-23, autorizado por el titular del repo) |
| `ymfm_opl.h` | `71b098e974a1f6cf01576bf6a4776086f0d58436` | Igual |
| `ymfm.h` | `18a3f94211c41c480af7c707b2212f12853caf21` | Copia local de `Xalcker/SF2Recomp` (`third_party/ymfm`), con el mismo blob que en `mame0289` |
| `ymfm_fm.h` | `d40409fddfd62bdd7232347de5a318bd75c97f92` | Igual |
| `ymfm_fm.ipp` | `675424839ce9cf3c589e550e7f638effbfe5483c` | Igual |

Ningún archivo de `ymfm` está en este repo.

## Comprobación

- `cmp_opl2.cpp` corre `ymfm` y el port con las mismas escrituras pseudoaleatorias (`opl2_secuencia.h`): 600 000 muestras con
  las semillas 1, 2 y 3, sin ninguna diferencia (2026-12-23). Cambiar una constante de la fase del ritmo, quitar el CSM o mover
  un operador del bombo se detecta (18 219, 139 360 y 153 206 muestras distintas).
- `test_opl2.py` repite la secuencia sin necesitar `ymfm` y compara el hash de la salida con el que dio `ymfm`.
- En `juegos/snowbros`, el WAV es igual al de MAME 0.289 muestra a muestra.

## Búsqueda de una alternativa MIT (2026-12-23)

`digital-sound-antiques/emu8950` es MIT; `aaronsgiles/ymfm` es BSD-3-Clause; `Nuked-OPL2-Lite` es LGPL-2.1 y `YM3812-LLE`
GPL-2.0 (no entran); `oplon` es MIT pero está escrito en Rust. Se elige `ymfm` para la síntesis por ser permisiva, ser la que usa
MAME para este chip (el audio se puede comparar muestra a muestra) y porque el repo ya lleva un port suyo a C (`nucleos/ym2151`).

Lo usa `juegos/snowbros`.
