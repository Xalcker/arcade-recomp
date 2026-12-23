# K053260 común: procedencia

Copia común del K053260 (KDSC de Konami, cuatro voces PCM y ADPCM) de arcade-recomp, hecha el 20 de diciembre de 2026. Es un **port a C de `k053260.cpp` de MAME 0.289** que ya existía en Sunset Riders; aquí solo cambia cómo se pasa la ROM de muestras.

## De dónde sale

| Archivo de aquí | Origen | Identificación en el origen |
|---|---|---|
| `k260.c` | `Xalcker/sunsetriders-arcade-recomp`, `src/machine/ss_k053260.c` | commit `72e62165d0d8fee3b0d56729604ce223b6eeac6b` (`main`), blob `769c92b8a99be68ac3ea1af17c65abb3d4043402` |
| `k260.h` | `Xalcker/sunsetriders-arcade-recomp`, `src/machine/ss_k053260.h` | el mismo commit, blob `862c77f2e86c34adf8f2d60d05c31de7206acd18` |

El origen de esos dos archivos es `src/devices/sound/k053260.cpp` de MAME (etiqueta `mame0289`, blob `55683cb21d99fcb4d738a28dd884d78bec298dca`, 14 321 bytes) y su `k053260.h` (blob `db76b4df239f870b5bd1f36182185a50bd10c947`, 2969 bytes), de `mamedev/mame`. Se compararon por lectura el 20 de diciembre de 2026 (ver `docs/INVENTARIO.md`, «K053260»): la copia de Sunset coincide con MAME en todo lo comparado y la de Simpsons no (por eso esta copia sale de la de Sunset).

## Licencia

**BSD-3-Clause**, de Ernesto Corvi y Alex W. Jackson (los titulares que anota el encabezado de `k053260.cpp`; MAME no anota el año). El aviso completo está en la cabecera de `k260.c` y de `k260.h` y **no se puede quitar** (`test_k260.py` lo comprueba). El resto de arcade-recomp es MIT; este es uno de los dos ports con aviso BSD-3-Clause (el otro es el YM2151, de ymfm). Es la excepción a «no copiar código de MAME» que el plan ya aceptó para el K053260 de Sunset.

## Qué cambia respecto del original de Sunset

1. **La ROM de muestras es un parámetro.** `k260_muestra(k, rom, rom_tam, salida)` y `k260_leer_rom(k, rom, rom_tam)` reciben su tamaño; el original usaba una constante de 1 MB (`K260_ROM_TAM`), que se quita.
2. **La dirección es de 21 bits** (`K260_DIR_MASCARA`, 2 MB), como el chip (`device_rom_interface<21>` en `k053260.h` de MAME). Una dirección fuera de la ROM se repite (dirección mod `rom_tam`) si `rom_tam` es potencia de 2, y vale 0 si no lo es. Es lo que hacían los juegos antes: Sunset (1 MB) repetía y Simpsons (0x140000) devolvía 0. **No se comprobó qué hace MAME fuera de la región** (no se leyó `device_rom_interface`).
3. Los nombres de archivo y la guarda del encabezado (`k260.c`, `k260.h`, `K260_H`).

La estructura `K260`, los registros y la mezcla son los de Sunset, sin tocar; con `rom_tam` en 1 MB, la copia común es idéntica a la de Sunset.

## Qué queda fuera

Los latches con la CPU principal y el temporizador del NMI (`SH1`, `SH2`, `TIM2`) siguen en cada juego: TMNT2 y Sunset los llevan en `placas/konami-tmnt2/src/kt2_sonido.c` y Simpsons dentro de su `k053260.c`. Decidir si pasan al núcleo común queda para cuando lo adopten los juegos.

## Quién lo usa

- **Sunset lo usa desde el 20 de diciembre de 2026** ([Sunset #7](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/7)): copió `k260.c` y `k260.h` sin cambios a `src/nucleos/k053260/` (con su propio `PROCEDENCIA.md`, que anota el commit `c933d404…` y los blobs de aquí), quitó `ss_k053260.*` y pasa `SS_KMUESTRAS_TAM` (1 MB) a `k260_muestra` y `k260_leer_rom`. La estructura `K260` es la misma, así que su estado guardado no cambia. Con sus ROM, el volcado por cuadro de `ssrun` (6000 entradas) y el audio de 105,70 s salen idénticos byte a byte a los de antes, y `ctest` pasa 12 de 12.
- **Desde el 21 de diciembre de 2026 Sunset vive en este repo** (`juegos/ssriders/`) y compila esta carpeta, sin copia. **TMNT2** (`juegos/tmnt2/`) la usa desde su G5. **The Simpsons** (`juegos/simpsons/`) entró el 22 de diciembre y también la compila, sin copia.
- **Simpsons lo usa desde el 20 de diciembre de 2026** ([Simpsons #14](https://github.com/Xalcker/simpsons-arcade-recomp/pull/14)): copió `k260.c` y `k260.h` sin cambios a `src/nucleos/k053260/` (con su `PROCEDENCIA.md`) y su `src/sound/k053260.c` pasó a ser un adaptador sobre el núcleo que conserva su API de siempre (`g_k053260`, `k053260_write`, `k053260_read`, `k053260_sample`, `k053260_reset`, `k053260_main_read` y `k053260_main_write`) y guarda lo que el núcleo deja a cada juego: los cuatro puertos con la CPU principal (`portdata`) y la ROM de muestras. El rearme del NMI sigue en su `simpsons.c`. Su estado guardado cambia de estructura (16 bytes más; firma `SIMPSST2`), y con él sus huellas de estado. Con sus ROM, el volcado por cuadro, el vídeo y el audio salen idénticos byte a byte a los de antes.

## Pruebas

```powershell
python -m unittest discover -s nucleos/k053260 -p "test_*.py"
```

- `test_k260.c` (45 comprobaciones, sin ROM de ningún juego): reinicio, posición inicial del ADPCM, apagar la tecla, pan, ADPCM, bucle, inversión, recorte y direcciones de la ROM. Se comprobó que detecta seis cambios deliberados del código.
- Equivalencia con las copias de los juegos: `python tools/inventario/k260_equivalencia.py --sunset RUTA --simpsons RUTA`. Con 300 escenarios por modo (unos 3,7 millones de muestras por juego, y además el estado de las voces y la lectura de la ROM por `0x2E`), la copia común es idéntica a la de Sunset (incluida la estructura entera) y a la de Simpsons posterior a [Simpsons #12](https://github.com/Xalcker/simpsons-arcade-recomp/pull/12). Con la de Simpsons anterior a #12 da diferencias, como debe. Para el adaptador de Simpsons, `python tools/inventario/k053260_adaptador.py --simpsons RUTA` compara toda su API de siempre (`write` y `read` de cualquier registro, los puertos, `sample` y `reset`) con su copia propia de antes, sacada de git: con 400 escenarios (28 026 operaciones, 470 585 muestras) no hay ninguna diferencia, y con la anterior a #12 da diferencias. `test_k260.py` corre esta comparación si defines `SUNSET_ROOT` y `SIMPSONS_ROOT`; si Sunset ya quitó su `ss_k053260.c` (porque adoptó el núcleo), el arnés lo saca del commit de origen con `git show`. Con `SUNSET_ROOT` en una rama de Sunset que ya lo use, `test_k260.py` comprueba además que su copia es idéntica byte a byte a la de aquí.
