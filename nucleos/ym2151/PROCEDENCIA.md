# YM2151 común: procedencia

Copia común del YM2151 (OPM, síntesis FM de 8 canales con 4 operadores) de arcade-recomp, hecha el 20 de diciembre de 2026 al empezar G5 de TMNT2. Es un **port a C de ymfm** (Aaron Giles), el núcleo que usa MAME 0.289 para este chip, que ya existía en Sunset Riders y, casi igual, en Simpsons. El generador de sonido (`opm.c`) es el que viene de ahí; los temporizadores A y B, los indicadores de estado y el bit de ocupado se escribieron aquí (`opm_temporizadores.c`, abajo).

## De dónde sale

| Archivo de aquí | Origen en `Xalcker/sunsetriders-arcade-recomp` | Blob de git del origen |
|---|---|---|
| `opm.c` | `src/machine/ss_opm.c` | `7e5c4b9137e3911952208680aed220cfb27b33fc` |
| `opm.h` | `src/machine/ss_opm.h` | `0e3d1c363560f03ffb192c9b480fd4074288f98f` |
| `opm_tablas.h` | `src/machine/ss_opm_tablas.h` | `6e2498438c24df5ba2adf4e1c738442b3197913d` |
| `test_opm.c` | `tests/machine/test_opm.c` | `e32017ce7e57683f197257d75050a7c741f62952` |
| `cmp_opm.cpp` | `tools/ymfm_cmp/cmp_opm.cpp` | `3798e336cc625d6c66dd8c0f1089934dec9ff852` |

- **Versión del origen:** `main` de Sunset en `86f05bd1082aa87d767168cbbb7f5b0130e11c7d` (el último commit que tocó estos archivos es `2f0be4ad0c1e7b698e0cfe1d3dd4c93845952733`, del 13 de diciembre de 2026, «Avisos BSD-3 completos en el YM2151 y el K053260»).
- **Origen del origen:** ymfm (`ymfm_opm.cpp` y `ymfm_fm.ipp`), Aaron Giles, BSD-3-Clause, en `3rdparty/ymfm` del árbol de MAME 0.289. **No se leyó ymfm** para esta copia: se confía en lo que anota Sunset (el port sale bit a bit igual a ymfm en 300 000 muestras y 3 semillas, con `cmp_opm.cpp` y las fuentes de ymfm). Esa comparación necesita las fuentes de ymfm, que no están en este equipo, y no se repitió aquí (ver `docs/INVENTARIO.md`, «YM2151»).
- **Simpsons** lleva `src/sound/opm.c` (el mismo port, con 22 líneas de diferencia, todas de portabilidad) y las mismas tablas; esta copia incorpora de ahí el respaldo de MSVC para `__builtin_clz`.

## Licencia

**BSD-3-Clause**, de Aaron Giles (`Copyright (c) 2021, Aaron Giles. All rights reserved.`). El aviso completo está en la cabecera de `opm.c` y de `opm_tablas.h` y **no se puede quitar** (`test_opm.py` lo comprueba). El resto de arcade-recomp es MIT; este es uno de los dos ports con aviso BSD-3-Clause (el otro es el K053260, de MAME).

## Qué cambia respecto del original de Sunset

1. Los nombres de archivo y las guardas del encabezado (`opm.c`, `opm.h`, `opm_tablas.h`; `OPM_H`, `OPM_TABLAS_H`) y los comentarios que nombraban los archivos de Sunset.
2. **Respaldo de MSVC para `__builtin_clz`**: `ceros_izq()` usa `_BitScanReverse` con MSVC y `__builtin_clz` con clang y gcc. Es el mismo que ya llevaba la copia de Simpsons. Con clang o gcc el código que se genera es el mismo que el de Sunset.
3. Nada más: la estructura `Opm`, las funciones (`opm_iniciar`, `opm_reiniciar`, `opm_escribir`, `opm_modo`, `opm_csm`, `opm_muestra`) y toda la aritmética son las de Sunset, sin tocar.

## Los temporizadores

`opm_temporizadores.c` lleva los temporizadores A y B, los indicadores de estado (bits 0 y 1) y el bit de ocupado (bit 7). Es la lógica de ymfm (Aaron Giles, BSD-3-Clause), la que usa MAME 0.289, escrita en C para G5 de Street Fighter II, el 22 de diciembre de 2026 (`Xalcker/SF2Recomp` la tomaba del propio ymfm en C++); lleva el mismo aviso. La prueban `test_opm_temporizadores.c` y, con las ROM, la comparación de cada juego contra MAME.

Desde el 25 de diciembre de 2026 los usan todos los juegos que llevan el chip. Lo que cambia de una placa a otra se lo dice ella:

| Placa | Unidad de tiempo (`ciclo`) | Muestras al cargar el B |
|---|---|---|
| CPS1 | ciclos del chip, que son los de su Z80 (1) | las generadas |
| X-Men | ciclos del chip, la mitad de los de su Z80 (1) | las generadas |
| TMNT2 y Sunset Riders | 1/3 579 545 de ciclo del 68000 (16 000 000), sin redondear | las generadas |
| Simpsons | la misma unidad, con la CPU Konami en vez del 68000: los dos usan [`nucleos/konami_sonido`](../konami_sonido/PROCEDENCIA.md) | las generadas |
| Double Dragon | attosegundos, los del reparto del tiempo de MAME (279 365 114 839), desde la última mezcla (`opm_temp_mover`) | las generadas |

## Quién lo usa

- **TMNT2** ([`nucleos/konami_sonido`](../konami_sonido/PROCEDENCIA.md)), desde G5.
- **Street Fighter II, Champion Edition, Hyper Fighting, Street Fighter Zero del CPS Changer y Final Fight** (`placas/cps1/src/cps1_sonido.c`), desde sus G5.
- **X-Men** (`juegos/xmen/src/xmen_sonido.c`).
- **Double Dragon** (`juegos/ddragon/src/ddragon_sonido.c`), donde los temporizadores piden la FIRQ de su CPU.
- **Sunset Riders** (el mismo; antes, su `ss_sonido.c`), desde el 21 de diciembre de 2026, cuando entró al repo: su `ss_opm.c` se borró. La única diferencia eran los nombres y el respaldo de MSVC, y con sus ROM el audio de `ssrun` sale idéntico byte a byte al de antes.
- **The Simpsons** (`juegos/simpsons/`), desde el 22 de diciembre de 2026, cuando entró al repo: su `src/sound/opm.c` (idéntico a este) se borró. Desde el 26, por `nucleos/konami_sonido`.

## Pruebas

```powershell
python -m unittest discover -s nucleos/ym2151 -p "test_*.py"
```

- `test_opm.c`: 300 000 muestras con escrituras pseudoaleatorias de registros (teclas, LFO, ruido, envolventes, algoritmos, detune, modulación). El hash FNV-1a de las muestras (`baf8c3c1`) y la cuenta de muestras con sonido (214 283) son los que da ymfm con la misma entrada, según `cmp_opm.cpp`; así la prueba fija la salida sin necesitar las fuentes de ymfm. Con clang da lo mismo que con la copia de Sunset.
- `cmp_opm.cpp` compara este código con ymfm muestra a muestra. Necesita las fuentes de ymfm (no están aquí, y no se descargaron); las instrucciones están en su cabecera.
