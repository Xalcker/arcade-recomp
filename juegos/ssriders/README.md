# Sunset Riders (Konami, arcade 1991): recompilación estática

Recompilador estático del arcade *Sunset Riders* (set `ssriders` de MAME y sus clones) a C99 portable.

> **Estado: F3 (recompilación) cumplida, F4 (vídeo) idéntico a MAME en las capturas comparadas y F5 (sonido) generado y comparado con MAME por nivel y espectro.** Hay núcleo del 68000, bus, carga de la ROM, E/S, EEPROM, watchdog, IRQ de nivel 4, la simulación de la protección y el Z80 de sonido, con pruebas. El juego arranca, corre en el intérprete y responde a las monedas (su contador de créditos sube). `ssridersrecomp` genera el C del 68000 desde tu set durante el build, y en las pruebas medidas el juego corre sin interpretar instrucciones de la ROM. Hay vídeo (F4): `ssridersrun --png` guarda imágenes del título, la selección de personaje y el comienzo del nivel 1. Se juega con `ssriders`, en la ventana común a todos los juegos (F7). Hay 13 sets (F6): `ssridersrun <carpeta> --set ssridersuda --juego3 --jugadores 4`. Hay sonido (F5): `ssridersrun --wav` guarda el audio de la partida de prueba. Las compuertas del monorepo están en [ESTADO.md](ESTADO.md), la ficha en [ficha.md](ficha.md) y la historia por fases en [docs/PLAN.md](docs/PLAN.md).

Este juego tenía su propio repo (`sunsetriders-arcade-recomp`) y entró al monorepo el 21 de diciembre de 2026, con su historial. Los núcleos (68000, Z80, YM2151, K053260, EEPROM y SHA-1) son los de [`nucleos/`](../../nucleos); aquí queda solo lo de la placa. Todos los comandos de este documento se corren desde la raíz del monorepo.

## Lo que no incluye

El repo no trae ROMs, código generado a partir del juego ni arte del juego. Para correrlo necesitas tus propias ROMs (set `ssriders` de MAME o un clon compatible).

## Cómo poner las ROMs

Necesitas los archivos de MAME 0.289 del set `ssriders` (o de cualquiera de sus 12 hermanos). Los archivos comunes (`064e01.2f`, `064e06.1d`, `064e07.3l`, `064e09.7l`, `064e11.12k`, `064e12.16k`, `064eab04.10e`, `064eab05.10g`, `064eac02.8e`, `064eac03.8g` y `ssriders_eac.nv`) van en una carpeta `ssriders`, y los de cada otro set en `ssriders/<set>/`, tal como los trae MAME (por ejemplo `ssriders/ssridersuda/064uda02.8e`). `ssriderseaa` lleva también su `064eaa01.2f`. Se comprueban el tamaño, el CRC-32 y el SHA-1 de MAME de cada archivo y se rechaza el que no coincida.

La carpeta puede estar donde quieras. Si la pones dentro del monorepo, usa `roms/ssriders/`, que está en `.gitignore`.

## Compilar y probar

Hacen falta CMake 3.20 o más reciente, Ninja y clang (LLVM) y, para jugar, SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)):

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/ssriders -B build/ssriders -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=C:\ruta\roms\ssriders
```

```powershell
cmake --build build/ssriders
```

```powershell
ctest --test-dir build/ssriders
```

Con `ARCADE_ROMS`, el build genera el C del 68000 desde tu set y arma `ssridersrun` y `ssriders` con ese código. Sin `ARCADE_ROMS` compila los dos igual, solo con el intérprete, y corre las pruebas que no necesitan ROM. Sin SDL3 no se arma `ssriders`.

El código se genera de un solo set, `ssriders` por omisión; para preparar un clon agrega `-DARCADE_SET=ssridersuda` (cada set en su carpeta de build). `ssridersrun --mode recomp` y `--mode validate` solo valen para ese set. `ssridersrun --ayuda` dice todas las opciones.

Las pruebas en Python (la tabla del cargador contra `ficha.md`) son:

```powershell
python -m unittest discover -s juegos/ssriders/tests -p "test_*.py"
```

Para comprobar tu set (CRC-32 y SHA-1 de los cuatro archivos del programa) y correr cuadros del arcade con su IRQ y su watchdog (600 cuadros por defecto, unos 10 s de juego):

```powershell
.\build\ssriders\sscheck.exe C:\ruta\roms\ssriders 600
```

Para correr el juego con el código generado, ver cuántas instrucciones quedan en el intérprete y compararlo con él:

```powershell
.\build\ssriders\ssridersrun.exe C:\ruta\roms\ssriders --mode recomp --frames 1800
```

```powershell
.\build\ssriders\ssridersrun.exe C:\ruta\roms\ssriders --mode validate --frames 300
```

Las SingleStepTests del 68000 se corren contra el núcleo común con la cabecera de esta placa (la carpeta de pruebas es la de `680x0/68000/v1`):

```powershell
python tools/inventario/m68k_sst.py --sst C:\ruta\680x0\68000\v1 --nucleo nucleos/m68k --host placas/konami-tmnt2/src --incluir juegos/ssriders/src --incluir nucleos/er5911 --incluir nucleos/z80 --incluir nucleos/k053260 --incluir nucleos/ym2151
```

## Jugar

Lo más cómodo es [`arcade`](../../arcade/README.md), que lo prepara y lo abre: `arcade ssriders`. Si lo compilaste a mano:

```powershell
.\build\ssriders\ssriders.exe C:\ruta\roms\ssriders
```

`ssriders` usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en [`frontal/README.md`](../../frontal/README.md). Para el set que se preparó al compilar corre el código recompilado; los demás (`--set NOMBRE`) y `--interprete` usan el intérprete. La EEPROM (récords y opciones) y el estado guardado van a `arcade_datos/ssriders/`; el estado solo sirve con la misma versión del programa y el mismo set.

No todos los sets tienen lo mismo (medido en MAME 0.289):

| Sets | Jugadores | Start |
|---|---|---|
| `ssriders`, `ssriderseaa`, `ssridersuac`, `ssridersuab`, `ssridersjad`, `ssridersjac` | 4 | No: se mete moneda y se arranca con un botón |
| `ssridersuda`, `ssridersadd` | 4 | Sí |
| `ssridersebd`, `ssridersebc`, `ssridersubc`, `ssridersabd`, `ssridersjbd` | 2 | Sí |

Todos usan dos botones. Lo que el set no tiene no hace nada.

## Comparar con MAME

`mame/` tiene lo necesario para comparar con el MAME oficial (probado con 0.289), usando tu mismo set. `entrada.lua` es la entrada de prueba de `ssridersrun`, que usan los demás guiones (`MAME_ENTRADA=juego` y `juego2` son las de `--juego` y `--juego2`). `captura.lua` guarda una captura cada 250 cuadros. `volcado.lua` vuelca la RAM, la de sprites y la paleta en un cuadro. `volcado_cuadros.lua` y `ssridersrun --dump-frames ARCHIVO [--dump-samples N]` escriben el formato v1 del oráculo ([docs/ORACULO.md](../../docs/ORACULO.md)): por cada entrada del 68000 a la IRQ de nivel 4, las sumas Adler-32 de la RAM, la de sprites, la paleta y la RAM del Z80 (y, en MAME y si se pide, los binarios), y las escrituras al sonido con su cuadro (del 68000 al latch del K053260 y del Z80 al YM2151, al K053260 y al rearme del NMI). El «cuadro» del volcado cuenta esas entradas a la IRQ, no los fotogramas de vídeo; la entrada de prueba sí avanza por fotograma de vídeo. La entrada de prueba de `ssridersrun` usa solo los seis bits que tiene el puerto P1 de MAME (cuatro direcciones y dos botones) y lo suelta todo al empezar cada cuadro, igual que los scripts; con más bits, o con un botón que se queda pulsado, la RAM de entradas del juego se separa de la de MAME. Las variables de entorno están descritas al inicio de los guiones comunes, en `placas/comun/mame/`.

El comparador es el común del monorepo:

```powershell
python tools/oraculo/oraculo.py comparar volcado_mame.txt volcado_ssrun.txt
```

Las imágenes se comparan con `oraculo.py imagenes` (o con `mame/comparar.py`, que necesita Pillow). `variantes.lua` fuerza en MAME las 36 combinaciones de atenuado y sombra que genera `ssridersrun --variantes` (el juego no las produce en la partida de prueba); se compara igual, con `comparar.py ... 10 1510 36`. `ssridersrun --juego` hace que el jugador 1 avance, dispare y salte tras arrancar la partida. Para el audio: `ssridersrun ... --wav a.wav` y, en MAME, `captura.lua` con `-wavwrite ref.wav` (sin `-sound none`, porque con ese modo el WAV sale vacío); `oraculo.py audio ref.wav a.wav` (pide numpy y scipy) o, sin ellos, `tools/inventario/audio_cmp.c`. El YM2151 se compara con ymfm muestra a muestra con `nucleos/ym2151/pruebas/`.

```powershell
C:\ruta\mame\mame.exe ssriders -rompath C:\ruta\roms -autoboot_script juegos\ssriders\mame\captura.lua -snapshot_directory build\mame-snap -window -nothrottle -sound none -skip_gameinfo -seconds_to_run 100
```

```powershell
.\build\ssriders\ssridersrun.exe C:\ruta\roms\ssriders --frames 3000 --png build\ssriders-png --cada 250
```

```powershell
python tools/oraculo/oraculo.py imagenes build\mame-snap\ssriders build\ssriders-png --cada 250
```

## Plan

La historia por fases, con los criterios de terminado, está en [docs/PLAN.md](docs/PLAN.md). Es del repo anterior: las rutas que menciona son las de entonces.

## Licencia

MIT, la del monorepo ([LICENSE](../../LICENSE)). La licencia cubre el código, no el juego.

Dos de los núcleos que usa son ports de código de MAME 0.289 con licencia BSD-3-Clause y llevan su aviso completo: el YM2151 ([`nucleos/ym2151`](../../nucleos/ym2151/PROCEDENCIA.md), de ymfm, Aaron Giles) y el K053260 ([`nucleos/k053260`](../../nucleos/k053260/PROCEDENCIA.md), de `k053260.cpp`, Ernesto Corvi y Alex W. Jackson). MAME en conjunto es GPL-2.0 y cada archivo indica su licencia en su encabezado. Para el resto del código, la regla del proyecto es usar MAME solo como referencia de datos y comportamiento.
