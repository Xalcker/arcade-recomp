# Sunset Riders (Konami, arcade 1991): recompilación estática

Recompilador estático del arcade *Sunset Riders* (set `ssriders` de MAME y sus clones) a C99 portable.

> **Estado: F3 (recompilación) cumplida, F4 (vídeo) idéntico a MAME en las capturas comparadas y F5 (sonido) generado y comparado con MAME por nivel y espectro.** Hay núcleo del 68000, bus, carga de la ROM, E/S, EEPROM, watchdog, IRQ de nivel 4, la simulación de la protección y el Z80 de sonido, con pruebas. El juego arranca, corre en el intérprete y responde a las monedas (su contador de créditos sube). `ssrecomp` genera el C del 68000 desde tu set durante el build, y en las pruebas medidas el juego corre sin interpretar instrucciones de la ROM. Hay vídeo (F4): `ssrun --png` guarda imágenes del título, la selección de personaje y el comienzo del nivel 1. Se juega en Windows con `ssplay` (F7). Hay 13 sets (F6): `ssrun <carpeta> --set ssridersuda --juego3 --jugadores 4`. Hay sonido (F5): `ssrun --wav` guarda el audio de la partida de prueba. Detalles en [docs/PLAN.md](docs/PLAN.md).

## Lo que no incluye

Este repo no trae ROMs, código generado a partir del juego ni arte del juego. Para compilarlo necesitas tus propias ROMs (set `ssriders` de MAME o un clon compatible).

## Cómo poner las ROMs

Necesitas los archivos de MAME 0.289 del set `ssriders` (o de cualquiera de sus 12 hermanos). Pon los archivos comunes (`064e01.2f`, `064e06.1d`, `064e07.3l`, `064e09.7l`, `064e11.12k`, `064e12.16k`, `064eab04.10e`, `064eab05.10g`, `064eac02.8e`, `064eac03.8g` y `ssriders_eac.nv`) en la carpeta `ssriders/` de este repo (o la que indiques con `-DSS_ROMS=`), y los de cada otro set en `ssriders/<set>/`, tal como los trae MAME (por ejemplo `ssriders/ssridersuda/064uda02.8e`). `ssriderseaa` lleva también su `064eaa01.2f`. Se comprueban el tamaño, el CRC-32 y el SHA-1 de MAME de cada archivo y se rechaza el que no coincida. Las carpetas de ROMs y los archivos de datos están en `.gitignore`.

## Jugar (Windows)

```powershell
.\build\ssplay.exe .\ssriders --set ssridersuda
```

Abre una ventana (`--escala N` la agranda), con audio y teclado. Para el set `ssriders` corre el código recompilado; los demás sets (y `--interprete`) usan el intérprete. Teclas: jugador 1 flechas, Z X C y 1 (inicio); jugador 2 I J K L, N M «,» y 2; jugador 3 teclado numérico (8 4 5 6, 0, «.», «+» y «*»); monedas 5 6 7 8; F5 guarda el estado, F7 lo carga, F3 reinicia la placa, P pausa, M silencia, Esc sale. La EEPROM (récords y opciones) y los estados guardados van a `ssplay_datos\<set>.nv` y `<set>.sav`; el estado solo sirve con la misma versión del programa y el mismo set.

## Compilar y probar

```powershell
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=clang
cmake --build build
ctest --test-dir build
```

Para comprobar tu set (CRC-32 y SHA-1 de los cuatro archivos del programa), y correr cuadros del arcade con su IRQ y su watchdog (600 cuadros por defecto, unos 10 s de juego):

```powershell
.\build\sscheck.exe "C:\ruta\a\tu\set\ssriders" 600
```

El código del 68000 se genera en el build desde la carpeta `ssriders/` del repo (o la que pongas en `SS_ROMS`). Para correr el juego con el código generado y ver cuántas instrucciones quedan en el intérprete:

```powershell
.\build\ssrun.exe "C:\ruta\a\tu\set\ssriders" --recomp --frames 1800
.\build\ssrun.exe "C:\ruta\a\tu\set\ssriders" --diff --frames 300
```

Las SingleStepTests del 68000 (`m68ktest`) necesitan los archivos de prueba de GENRecomp (`make testroms`); cómo se usan está al inicio de `tests/cpu/m68ktest.c`. El 68000 es el núcleo común de [arcade-recomp](https://github.com/Xalcker/arcade-recomp) (`nucleos/m68k/`), copiado a `src/nucleos/m68k/` con su procedencia anotada en `PROCEDENCIA.md`.

## Comparar con MAME

`tools/mame/` tiene lo necesario para comparar el dibujo con el MAME oficial (probado con 0.289), usando tu mismo set. `captura.lua` reproduce la entrada de prueba de `ssrun` y guarda una captura cada 250 cuadros; `comparar.py` las compara píxel a píxel con las de `ssrun --png` (necesita Pillow, por ejemplo con `uv run --with pillow python`); `volcado.lua` vuelca la RAM, la de sprites y la paleta en un cuadro para compararlas con las del emulador. `volcado_cuadros.lua` y `ssrun --dump-frames ARCHIVO [--dump-samples N]` escriben el formato v1 del oráculo (se define en `docs/ORACULO.md` del repo `arcade-recomp`): por cada entrada del 68000 a la IRQ de nivel 4, las sumas Adler-32 de la RAM, la de sprites, la paleta y la RAM del Z80 (y, en MAME y si se pide, los binarios), y las escrituras al sonido con su cuadro (del 68000 al latch del K053260 y del Z80 al YM2151, al K053260 y al rearme del NMI). El «cuadro» del volcado cuenta esas entradas a la IRQ, no los fotogramas de vídeo; la entrada de prueba sí avanza por fotograma de vídeo. La entrada de prueba de `ssrun` usa solo los seis bits que tiene el puerto P1 de MAME (cuatro direcciones y dos botones) y lo suelta todo al empezar cada cuadro, igual que los scripts; con más bits, o con un botón que se queda pulsado, la RAM de entradas del juego se separa de la de MAME. Con la opción de MAME `-wavwrite` se graba el audio. Las variables de entorno de `volcado_cuadros.lua` están descritas al inicio del script. El comparador único (`oraculo.py comparar`, solo Python 3) dice el primer cuadro y la primera región que difieren: `python ..\arcade-recomp\tools\oraculo\oraculo.py comparar volcado_mame.txt volcado_ssrun.txt`. `variantes.lua` fuerza en MAME las 36 combinaciones de atenuado y sombra que genera `ssrun --variantes` (el juego no las produce en la partida de prueba); se compara igual, con `comparar.py ... 10 1510 36`. `ssrun --juego` hace que el jugador 1 avance, dispare y salte tras arrancar la partida. Para el audio: `ssrun ... --wav a.wav` y, en MAME, `captura.lua` con `-wavwrite ref.wav` (sin `-sound none`, porque con ese modo el WAV sale vacío); `oraculo.py audio ref.wav a.wav` (con `uv run --with numpy --with scipy python ..\arcade-recomp\tools\oraculo\oraculo.py audio ref.wav a.wav`) compara nivel, correlación por tramos y espectro. Las escrituras del Z80 a los chips van en el mismo volcado y se comparan evento por evento. `tools/ymfm_cmp/cmp_opm.cpp` compara el YM2151 con ymfm muestra a muestra si tienes sus fuentes.

```powershell
cd carpeta\de\mame
.\mame.exe ssriders -rompath "C:\ruta\al\repo" -autoboot_script C:\ruta\al\repo\tools\mame\captura.lua -snapshot_directory ..\snap -window -nothrottle -sound none -skip_gameinfo -seconds_to_run 100
.\build\ssrun.exe "C:\ruta\a\tu\set\ssriders" --frames 3000 --png build\png --cada 250
uv run --with pillow python tools\mame\comparar.py ..\mame-ref\snap\ssriders build\png build\cmp
```

## Plan

El plan por fases, con los criterios de terminado, está en [docs/PLAN.md](docs/PLAN.md).

## Licencia

MIT. Ver [LICENSE](LICENSE). La licencia cubre el código de este repo, no el juego.

Dos archivos son ports de código de MAME 0.289 con licencia BSD-3-Clause y llevan su aviso completo: el YM2151 (`src/machine/ss_opm.c` y `ss_opm_tablas.h`, de ymfm, Aaron Giles) y el K053260 (`src/nucleos/k053260/k260.c` y `.h`, de `k053260.cpp`, Ernesto Corvi y Alex W. Jackson; es el núcleo común de [arcade-recomp](https://github.com/Xalcker/arcade-recomp), copiado sin cambios, con su procedencia en `src/nucleos/k053260/PROCEDENCIA.md`). MAME en conjunto es GPL-2.0 y cada archivo indica su licencia en su encabezado. Para el resto del código, la regla del proyecto es usar MAME solo como referencia de datos y comportamiento.
