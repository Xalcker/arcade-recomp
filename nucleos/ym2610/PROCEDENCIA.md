# YM2610: procedencia

El YM2610 (OPNB de Yamaha): cuatro canales de FM con cuatro operadores, el SSG (tres tonos, ruido y envolvente), seis canales de
ADPCM-A, uno de ADPCM-B, dos temporizadores y la línea IRQ. Es el chip de sonido de Neo Geo. Escrito el 28 de diciembre de 2026
para la placa Neo Geo.

## De dónde sale

Es un **port a C de ymfm** (Aaron Giles), el núcleo que usa MAME 0.289 para este chip (`ymopn.cpp` envuelve a `ymfm::ym2610`, con la
fidelidad `OPN_FIDELITY_MED` que fija `ymfm_mame.h`).

| Archivo de aquí | Qué lleva | Origen |
|---|---|---|
| `ym2610.c` | registros, temporizadores, indicadores, bit de ocupado, ADPCM-A y ADPCM-B | `ymfm_opn.cpp`, `ymfm_adpcm.cpp` y `ymfm_fm.ipp` |
| `ym2610_fm.c` | la síntesis FM | `opn_registers_base<true>` (`ymfm_opn.cpp`) y `ymfm_fm.ipp` |
| `ym2610_ssg.c` | el SSG y su promedio de 9 muestras a 2 | `ymfm_ssg.cpp` y `ssg_resampler` (`ymfm_opn.cpp`) |

- `ymfm_adpcm`, `ymfm_opn` y `ymfm_ssg` son los de `3rdparty/ymfm/src` en la etiqueta `mame0289` de `mamedev/mame`.
- `ymfm.h`, `ymfm_fm.h` y `ymfm_fm.ipp` son los de la copia de ymfm que lleva `Xalcker/SF2Recomp` en `third_party/ymfm`.
- Las tablas de seno, potencia, incrementos y desafinado son las de [`nucleos/ym2151`](../ym2151/PROCEDENCIA.md) (`opm_tablas.h`), sin tocar.

## Licencia

**BSD-3-Clause**, de Aaron Giles (`Copyright (c) 2021, Aaron Giles. All rights reserved.`). El aviso completo está en `ym2610.c`,
`ym2610_fm.c` y `ym2610_ssg.c` y no se puede quitar (`test_ym2610.py` lo comprueba). El resto de arcade-recomp es MIT.

## Qué cambia respecto del original

1. Solo el YM2610: la FM con los canales que tiene (`0x36`); no la variante 2610B.
2. El tiempo va en ciclos del chip, 144 por muestra, y lo lleva quien lo usa: no hay interfaz con temporizadores ni avisos. La placa pide
   el siguiente vencimiento (`ym2610_siguiente`) y lo vence.
3. Cada muestra son tres salidas: la FM con los ADPCM, izquierda y derecha, y el SSG ya promediado y mezclado en una.
4. Las muestras de los ADPCM son dos arreglos que da la placa; una lectura fuera de ellos es 0. El chip no escribe fuera.
5. El estado entero cabe en la estructura `Ym2610`; las ROM son punteros que no se guardan.

El port de la FM repite parte de la lógica de operadores de `nucleos/ym2151` en vez de compartirla, para no tocar el generador con el
que ya están comparados los juegos que lo usan.

## Quién lo usa

- La placa Neo Geo (`placas/neogeo`).

## Pruebas

```powershell
uv run python -m unittest discover -s nucleos/ym2610 -p "test_*.py"
```

- `test_ym2610.c`: un millón de muestras con escrituras pseudoaleatorias de todos los registros (`secuencia.h`), dos semillas. El hash
  FNV-1a de lo que sale, de los tres puertos y de la IRQ (`5f92b7c0`) es el que da ymfm con la misma entrada, así que la prueba fija la
  salida sin necesitar sus fuentes. También comprueba que una copia del chip hecha a media carrera sigue igual.
- `cmp_ym2610.cpp` compara con ymfm muestra a muestra. El 28 de diciembre de 2026: 4 millones de muestras en 4 semillas, sin ninguna
  diferencia. Para repetirlo dentro de la prueba, define `YMFM_DIR` con las carpetas de las fuentes de ymfm (`ymfm.h`, `ymfm_fm.h`,
  `ymfm_fm.ipp`, `ymfm_opn`, `ymfm_adpcm` y `ymfm_ssg`), separadas como en `PATH`.
- Contra MAME: la comparación del audio de cada juego de Neo Geo.
