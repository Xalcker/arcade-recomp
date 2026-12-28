# arcade-recomp

Recompilaciones estáticas de arcades a partir de sets de MAME, con núcleos de CPU y chips compartidos y un solo launcher al que se agregan o quitan juegos.

> **Aquí no viene ningún juego.** El repo no trae ROM, gráficos, sonido ni código de los juegos, y no dice dónde conseguirlos. Cada quien pone las ROM que tenga derecho a usar, y el código recompilado se genera en su propio equipo. El proyecto no tiene relación con los dueños de los juegos ni con MAME ([más abajo](#rom-marcas-y-dueños-de-los-juegos)).

**Estado (28 de diciembre de 2026):** en este repo viven cuarenta y seis juegos. [TMNT2](juegos/tmnt2/README.md), el primero que nació aquí, ya pasó sus compuertas. [Sunset Riders](juegos/ssriders/README.md) venía de su propio repo y entró con su historial; sus compuertas están en [`juegos/ssriders/ESTADO.md`](juegos/ssriders/ESTADO.md). [The Simpsons](juegos/simpsons/README.md) entró igual, el 22 de diciembre, y el 26 se rehízo sobre el chasis común, con su CPU Konami recompilada y los ciclos de MAME; sus compuertas, en [`juegos/simpsons/ESTADO.md`](juegos/simpsons/ESTADO.md). Todos compilan los núcleos de `nucleos/`, sin copias. Del plan: fases 0, 1 y 2 hechas, la fase 3 (núcleos) empezada y un borrador del flujo de alta de juegos (fase 6) con sus herramientas. El plan, el estado de cada fase y lo que falta están en [`docs/PLAN.md`](docs/PLAN.md). [Final Fight](juegos/ffight/README.md) es el primero dado de alta con ese flujo; sus compuertas, en [`juegos/ffight/ESTADO.md`](juegos/ffight/ESTADO.md). [Snow Bros](juegos/snowbros/README.md), de Toaplan sobre placa Kaneko, es el primero de otra familia de hardware dado de alta con el flujo; sus compuertas, en [`juegos/snowbros/ESTADO.md`](juegos/snowbros/ESTADO.md). [X-Men](juegos/xmen/README.md), de Konami (GX065, cuatro jugadores), usa los chips de vídeo de Konami del repo y sus núcleos del K054539 y el K054321; sus compuertas, en [`juegos/xmen/ESTADO.md`](juegos/xmen/ESTADO.md). [Pac-Man](juegos/puckman/README.md), de Namco, es el primero con un Z80 como CPU principal y con la pantalla de pie; sus compuertas, en [`juegos/puckman/ESTADO.md`](juegos/puckman/ESTADO.md). [Double Dragon](juegos/ddragon/README.md), de Technos, es el primero con un 6809 como CPU principal (un HD6309) y con tres CPU que se esperan una a otra; sus compuertas, en [`juegos/ddragon/ESTADO.md`](juegos/ddragon/ESTADO.md). [Double Dragon II](juegos/ddragon2/README.md) usa esa misma placa con dos Z80 y un MSM6295; sus compuertas, en [`juegos/ddragon2/ESTADO.md`](juegos/ddragon2/ESTADO.md). Sobre la misma placa CPS1 están [Street Fighter II](juegos/sf2/README.md), [Champion Edition](juegos/sf2ce/README.md), [Hyper Fighting](juegos/sf2hf/README.md) y [Street Fighter Alpha](juegos/sfzch/README.md) (ver [CPS1](#cps1-sf2-sf2ce-sf2hf-sfzch)), y [Mega Man: The Power Battle](juegos/megaman/README.md), [Mega Twins](juegos/mtwins/README.md), [Nemo](juegos/nemo/README.md) y [U.N. Squadron](juegos/unsquad/README.md), los primeros que [`tools/alta/auto.py`](docs/ALTA-JUEGO.md#un-juego-de-cps1-o-de-la-placa-de-pac-man-solo) dio de alta sin intervención, y otros diecinueve que entraron después con ese mismo comando, cinco de ellos con sonido QSound ([la lista](#cps1-sf2-sf2ce-sf2hf-sfzch)). Sobre la placa de Pac-Man están [Ponpoko](juegos/ponpoko/README.md) y ocho más que entraron solos ([la lista](#la-placa-de-pac-man)).

## Jugar

[`arcade/`](arcade/README.md) es el programa que se abre: lista los juegos, busca tus ROM, recompila el que elijas y lo lanza. Con CMake, Ninja, clang y SDL 3 instalados:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S arcade -B build/arcade -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
```

```powershell
cmake --build build/arcade
```

```powershell
.\build\arcade\arcade.exe
```

## Oráculo (fase 1)

Todo recompilador se compara con MAME cuadro a cuadro con el mismo formato de volcado y el mismo comparador:

- [`docs/ORACULO.md`](docs/ORACULO.md): formato v1 (qué es un cuadro, qué se anota y cómo se compara).
- [`tools/oraculo/oraculo.py`](tools/oraculo/oraculo.py): `comparar`, `validar`, `huella`, `importar`, `legado` y `audio`. Solo biblioteca estándar (el audio pide numpy). Pruebas: `python -m unittest discover -s tools/oraculo -p "test_*.py"`.
- [`docs/SIMPSONS-DIVERGENCIA.md`](docs/SIMPSONS-DIVERGENCIA.md): por qué el Simpsons anterior no coincidía con MAME (el de ahora sí).

```powershell
python tools/oraculo/oraculo.py comparar mame.txt recomp.txt
```

## Inventario de núcleos (fase 2)

[`docs/INVENTARIO.md`](docs/INVENTARIO.md) compara, pieza por pieza, las copias de Simpsons y Sunset Riders (Z80, 68000, YM2151, K053260, EEPROM, cargador, vídeo, estado guardado) y su licencia, y las
contrasta con las SingleStepTests y con `retrorecomp/shared`. Los arneses de [`tools/inventario/`](tools/inventario/) sacan las cifras de los dos repos sin modificarlos (hace falta `clang`):

```powershell
python tools/inventario/z80_diff.py --simpsons C:\ruta\simpsons --sunset C:\ruta\sunsetriders-arcade-recomp
python tools/inventario/k053260_variantes.py --simpsons C:\ruta\simpsons --sunset C:\ruta\sunsetriders-arcade-recomp
python tools/inventario/z80_sst.py --sst C:\ruta\retrorecomp\neo\testroms\z80\v1 --simpsons C:\ruta\simpsons --sunset C:\ruta\sunsetriders-arcade-recomp
python tools/inventario/m68k_sst.py --sst C:\ruta\retrorecomp\neo\testroms\680x0\68000\v1 --nucleo nucleos/m68k
clang -O2 -o audio_cmp tools/inventario/audio_cmp.c
audio_cmp C:\ruta\mame_audio.wav C:\ruta\a.wav C:\ruta\b.wav
```

Las SingleStepTests las baja `make testroms` de retrorecomp (unos 450 MB); este repo no las versiona. `audio_cmp` compara el audio de MAME con el de dos compilaciones (solo biblioteca estándar de C; las ROM y los WAV no se versionan).

## Núcleos comunes (fase 3)

[`nucleos/k053260/`](nucleos/k053260/PROCEDENCIA.md): el K053260 (cuatro voces PCM y ADPCM de Konami), copia del port a C de `k053260.cpp` de MAME 0.289 que ya tenía Sunset Riders, con la ROM de muestras como parámetro. Lleva el aviso BSD-3-Clause de MAME en sus dos archivos (el resto del repo es MIT) y su procedencia anotada. Pruebas, sin ROM de ningún juego:

```powershell
python -m unittest discover -s nucleos/k053260 -p "test_*.py"
```

Con `SUNSET_ROOT` y `SIMPSONS_ROOT` apuntando a los repos de los juegos, esas pruebas comprueban además que el núcleo da lo mismo que la copia de cada uno (`tools/inventario/k260_equivalencia.py`), que cada juego lleva una copia idéntica del núcleo y que el adaptador de Simpsons hace lo mismo que su copia propia de antes (`tools/inventario/k053260_adaptador.py`).

[`nucleos/ym2151/`](nucleos/ym2151/PROCEDENCIA.md): el YM2151 (OPM, síntesis FM de 8 canales con 4 operadores), copia del port a C de ymfm (el núcleo de MAME 0.289) que ya tenía Sunset Riders, con el respaldo de MSVC de la copia de Simpsons. `opm.c` es el generador de sonido y `opm_temporizadores.c`, los temporizadores A y B, el estado y el ocupado; los usan todos los juegos que llevan el chip. Lleva el aviso BSD-3-Clause de ymfm (Aaron Giles) y su procedencia anotada. Sin ROM de ningún juego, una prueba fija su salida (300 000 muestras con escrituras al azar, el hash que da ymfm):

```powershell
python -m unittest discover -s nucleos/ym2151 -p "test_*.py"
```

[`nucleos/z80/`](nucleos/z80/PROCEDENCIA.md): el Z80 (intérprete completo y semántica de cada instrucción, con las banderas no documentadas, IM 0/1/2 y NMI), copia **sin cambios** de `shared/` de [retrorecomp](https://github.com/Xalcker/retrorecomp), el mismo que ya usa Sunset Riders (MIT, mismo titular; sin código de MAME). Cada juego pone su `z80_host.h` y su bus. **Sunset** ([Sunset #8](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/8)) y **Simpsons** ([Simpsons #15](https://github.com/Xalcker/simpsons-arcade-recomp/pull/15)) lo usan desde el 20 de diciembre de 2026, los dos con el Z80 solo interpretado: Simpsons quitó su Z80 propio y su recompilador de Z80, sin coste medible. Pruebas: 32 comprobaciones en C sin ROM de ningún juego, y con `SST_Z80` (la carpeta `testroms/z80/v1` que baja `make testroms` de retrorecomp) las 1 604 000 SingleStepTests: pasan 1 601 000, y las 3000 que no son el orden de las escrituras de `EX (SP),HL`, un defecto conocido de retrorecomp.

```powershell
python -m unittest discover -s nucleos/z80 -p "test_*.py"
```

[`nucleos/m68k/`](nucleos/m68k/PROCEDENCIA.md): el 68000 (intérprete, semántica de cada instrucción compartida con el código generado, desensamblador, ayudas del recompilador y la métrica común), copia de `shared/` de [retrorecomp](https://github.com/Xalcker/retrorecomp), la misma que ya usa Sunset Riders (MIT, mismo titular; sin código de MAME ni de Musashi). **Con una sola diferencia, anotada como parche:** `m68k_ops.h` lleva el guardia de `M68K_INL` (siete líneas) que necesita el código que genera el recompilador de Sunset; la prueba exige que, sin esas líneas, el archivo sea el de retrorecomp. Cada juego pone su `m68k_host.h` y su bus. Pruebas: 103 comprobaciones en C sin ROM de ningún juego, y con `SST_M68K` (la carpeta `testroms/680x0/68000/v1` que baja `make testroms` de retrorecomp) las 1 000 058 SingleStepTests: pasan todas en el intérprete y en el camino del código generado, y 968 733 (96,87 %) con la secuencia de accesos al bus, lo mismo que documenta retrorecomp. **Sunset** ([Sunset #9](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/9)) lo usa desde el 20 de diciembre de 2026: movió su copia idéntica a `src/nucleos/m68k/`, con el volcado y el audio de `ssrun` idénticos a los de antes.

```powershell
python -m unittest discover -s nucleos/m68k -p "test_*.py"
```

## Alta de un juego nuevo

Un juego se describe, como en MAME, y lo que comparten todos no se vuelve a escribir. Entra siempre con el mismo flujo: una ficha,
compuertas de G0 a G7 y evidencia contra MAME en cada una.

- [`docs/ALTA-JUEGO.md`](docs/ALTA-JUEGO.md): qué camino le toca (una placa que ya está o una propia), reglas y compuertas. El skill `alta-juego` (en `.claude/skills/`) lo sigue paso a paso. Lo que costó encontrar en los juegos anteriores está en [`docs/LECCIONES.md`](docs/LECCIONES.md), y cómo se muda un juego o una placa, en [`docs/MUDAR-JUEGO.md`](docs/MUDAR-JUEGO.md).
- [`tools/alta/nuevo_juego.py`](tools/alta/nuevo_juego.py): dice qué placa le toca y qué chips faltan (`--informe`), y crea la carpeta con su ficha y un esqueleto que ya compila. [`tools/alta/validar_juego.py`](tools/alta/validar_juego.py): comprueba que la carpeta cumple el documento. Solo biblioteca estándar. Pruebas: `python -m unittest discover -s tools/alta -p "test_*.py"`.

```powershell
python tools/alta/nuevo_juego.py ssriders --informe --mame C:\ruta\a\mame.exe
```

```powershell
python tools/alta/validar_juego.py juegos/ssriders --roms D:\roms\ssriders --mame C:\ruta\a\mame.exe
```

La carpeta `juegos/` existe desde el 20 de diciembre de 2026 con la ficha de TMNT2 ([`juegos/tmnt2/`](juegos/tmnt2/ficha.md)): su G0 (el padre y los 6 clones, con las 91 ROM comprobadas contra MAME) es la primera prueba del flujo con un juego nuevo. TMNT2 es de la misma familia que Sunset, así que prueba poco; el estado de cada compuerta está en [`juegos/tmnt2/ESTADO.md`](juegos/tmnt2/ESTADO.md).

TMNT2 y Sunset Riders son de la misma placa (`konami/tmnt2.cpp` en MAME): desde el 23 de diciembre de 2026 comparten una sola,
[`placas/konami-tmnt2/`](placas/konami-tmnt2/), y en `juegos/tmnt2/` y `juegos/ssriders/` queda lo propio de cada uno (sus sets, su protección, sus
formatos de archivo y sus programas).

Qué se midió en cada compuerta está en el `ESTADO.md` de cada uno, y cómo es el hardware, en su `ficha.md`. Contra MAME 0.289, las memorias, los
ciclos, la imagen y el audio salen iguales en todo lo comparado.

Las pruebas de los dos son las comunes de las compuertas ([`placas/comun/tests/compuertas.py`](placas/comun/tests/compuertas.py)) y lo que solo tiene cada uno. Las que usan ROM y MAME se activan con `TMNT2_ROMS` o `SSRIDERS_ROMS` (la carpeta del set padre, con los clones en subcarpetas), `MAME_EXE` y `SST_M68K`.

## La ventana común

[`frontal/`](frontal/README.md) es la ventana que comparten los juegos (SDL3: vídeo, audio, teclado y mandos, menú del juego, ranuras de estado, rebobinado y avance rápido); cada juego pone solo su `driver.c`. La usan los cuarenta y seis juegos: Simpsons, Sunset Riders, TMNT2, los veintiocho de [CPS1](#cps1-sf2-sf2ce-sf2hf-sfzch), Snow Bros, X-Men, los diez de [la placa de Pac-Man](#la-placa-de-pac-man), Pengo y los dos Double Dragon. Cómo encaja todo está en el [estándar](docs/ESTANDAR.md).

## Pruebas en local

Las pruebas se corren en tu máquina antes de fusionar un PR. Las que comparan con MAME solo pueden correr ahí, porque piden las ROM:

```powershell
uv run python tools/pruebas.py
```

(Con [`uv`](https://docs.astral.sh/uv/) no hace falta tener Python en el PATH: donde estos documentos dicen `python`, sirve `uv run python`.)

Corre las pruebas cortas (`tools/`, `nucleos/`, `frontal/`, `arcade/` y `placas/comun`) y, de los juegos, solo los que pide lo que cambió desde `origin/main` (los que cambiaron y, por lo que comparten varios, uno de cada placa): sus pruebas, su compilación con CMake y clang en `build/pruebas/` y su `ctest`. Qué elige está en [«Qué se prueba»](docs/ALTA-JUEGO.md#de-corrido-cuándo-se-fusiona-y-cuándo-se-para). Los demás quedan pendientes de comparar con MAME: `--pendientes` dice cuáles son y `--pendientes --minutos 60` los compara mientras quepan en ese tiempo. Con `--todo` corre la batería entera, con todos los juegos, que tarda horas. Hacen falta Python 3, cmake, ninja y clang. Sin variables de entorno no usa ROMs; con `<ID>_ROMS` (`TMNT2_ROMS`, `SSRIDERS_ROMS`, `PUCKMAN_ROMS`...), `MAME_EXE` o `SST_M68K` activa además las pruebas que las usan. Con `CPS1_ROMS` activa las de los juegos de CPS1. Con `SDL3_DIR` (o SDL3 donde CMake lo encuentre) compila y prueba también la ventana común.

[`.github/workflows/ci.yml`](.github/workflows/ci.yml) corre esa batería entera en GitHub, en Linux y Windows, sin ROM ni MAME: las pruebas que no las piden y la compilación de todos los juegos. No dice si un juego dejó de ser igual a MAME; eso se compara en local. Corre en cada PR y en `main` si el repo es público; en uno privado gasta minutos de la cuenta, así que ahí solo corre si se lanza a mano:

```powershell
gh workflow run ci.yml --ref MI-RAMA
```

Un commit con `[skip ci]` en el mensaje lo apaga: no lo pongas.

[`nucleos/er5911/`](nucleos/er5911/PROCEDENCIA.md): la EEPROM ER5911 de 8 bits, la que escribió Sunset Riders para su placa (MIT, mismo titular; comportamiento según MAME, código propio), y la 93C46 de 8 bits, que habla el mismo protocolo con otros comandos. Pruebas: 66 comprobaciones del protocolo (READ, WRITE, EWEN, EWDS, ERAL y el bloqueo tras el reinicio, y en la 93C46, ERASE, WRAL y lo que tarda en grabar).

```powershell
python -m unittest discover -s nucleos/er5911 -p "test_*.py"
```

[`nucleos/k052109/`](nucleos/k052109/PROCEDENCIA.md), [`nucleos/k053247/`](nucleos/k053247/PROCEDENCIA.md) y [`nucleos/k053251/`](nucleos/k053251/PROCEDENCIA.md): los chips de video de Konami (tiles, sprites con zoom y prioridad), escritos aquí y compartidos entre juegos. El K052109 y el K053251 los usan Simpsons, la placa konami-tmnt2 (TMNT2 y Sunset Riders) y X-Men; el K053246/7, Simpsons y X-Men. Cada juego pone su función de tiles o de sprites y su mezcla. Pruebas, sin ROM:

```powershell
python -m unittest discover -s nucleos/k052109 -p "test_*.py"
```

[`nucleos/k054539/`](nucleos/k054539/PROCEDENCIA.md) y [`nucleos/k054321/`](nucleos/k054321/PROCEDENCIA.md): el chip de sonido PCM de 8 canales de Konami y el enlace que pone el volumen y los latches entre el 68000 y el Z80, portados de MAME (BSD-3-Clause, con su aviso). Los usa X-Men. Pruebas, sin ROM:

```powershell
python -m unittest discover -s nucleos/k054539 -p "test_*.py"
```

```powershell
python -m unittest discover -s nucleos/k054321 -p "test_*.py"
```

[`nucleos/sha1/`](nucleos/sha1/PROCEDENCIA.md): el SHA-1 que comprueba las ROM, copia **sin cambios** de `shared/` de [retrorecomp](https://github.com/Xalcker/retrorecomp) (MIT, mismo titular), idéntica a la que lleva Sunset. Pruebas: los vectores del estándar y 305 entradas contra `hashlib`.

```powershell
python -m unittest discover -s nucleos/sha1 -p "test_*.py"
```

## CPS1 (sf2, sf2ce, sf2hf, sfzch)

Los cuatro juegos comparten una sola placa, [`placas/cps1/`](placas/cps1/): el bus del 68000 sobre `nucleos/m68k`, el cargador y el comprobador de ROM. Cada juego aporta su tabla de sets (generada desde su ficha) y el perfil de cada set, en `src/<juego>_juego.c`: dónde está su E/S, qué CPS-B y qué mapeador lleva y las rarezas de los piratas. La placa no nombra a ningún set. Tienen hechas **G2** (arranque), **G3** (recompilación), **G4** (vídeo), **G5** (sonido), **G6** (partida) y **G7** (cierre): se juegan en la ventana común, con estado guardado (cada uno explica cómo en su README). El juego corre con el intérprete o con su código recompilado, su volcado por cuadro sale igual al de MAME 0.289, sus capturas son idénticas píxel a píxel y su audio, muestra a muestra, también en partidas de 10 minutos con uno y con dos jugadores. El cargador arma los 81 sets de las fichas como MAME, incluidos los hackeos y las copias piratas que acomodan la ROM a su manera. Dos están incompletos porque a MAME le faltan volcados (`sf2stt`, que no arranca, y `sf2amf`).

[Final Fight](juegos/ffight/README.md) (`juegos/ffight/`) usa la misma placa. El driver de la ventana, el estado guardado y las entradas que juegan de verdad (`--pelear` y `--avanzar`) están en `placas/cps1/`, comunes a todos sus juegos.

[Mega Man: The Power Battle](juegos/megaman/README.md), [Mega Twins](juegos/mtwins/README.md), [Nemo](juegos/nemo/README.md) y [U.N. Squadron](juegos/unsquad/README.md) también la usan. Los dio de alta `tools/alta/auto.py`: midió en MAME su E/S, su CPS-B y su mapeador, y comparó con MAME el arranque, el vídeo, el sonido y la partida de todos sus sets. Falta que alguien los juegue en la ventana.

Con el mismo comando entraron después otros catorce, y tampoco los ha jugado nadie en la ventana:

| Juego | Jugadores | De particular |
|---|---|---|
| [1941: Counter Attack](juegos/1941/README.md) | 2 | Pantalla de pie |
| [Captain Commando](juegos/captcomm/README.md) | 4 (de fábrica, 2: se cambia en el menú, en Interruptores) | |
| [Carrier Air Wing](juegos/cawing/README.md) | 2 | |
| [Dynasty Wars](juegos/dynwar/README.md) | 2 | |
| [Ghouls'n Ghosts](juegos/ghouls/README.md) | 2 | |
| [Knights of the Round](juegos/knights/README.md) | 3 | |
| [The King of Dragons](juegos/kod/README.md) | 3 | |
| [Mercs](juegos/mercs/README.md) | 3 | Pantalla de pie |
| [Magic Sword](juegos/msword/README.md) | 2 | |
| [Pnickies](juegos/pnickj/README.md) | 2 | |
| [Pokonyan! Balloon](juegos/pokonyan/README.md) | 2 | |
| [Strider](juegos/strider/README.md) | 2 | Las dos capas de estrellas de la placa |
| [Varth](juegos/varth/README.md) | 2 | Pantalla de pie |
| [Willow](juegos/willow/README.md) | 2 | |

Y los cinco que Capcom hizo con otra placa de sonido, la del QSound: un Z80 con el programa cifrado (Kabuki), sonido estéreo y una EEPROM que
guarda los ajustes. Necesitan además la ROM de ese chip, `qsound.zip`:

| Juego | Jugadores |
|---|---|
| [Warriors of Fate](juegos/wof/README.md) | 3 |
| [Cadillacs and Dinosaurs](juegos/dino/README.md) | 3 |
| [The Punisher](juegos/punisher/README.md) | 2 |
| [Saturday Night Slam Masters](juegos/slammast/README.md) | 4 |
| [Muscle Bomber Duo](juegos/mbombrd/README.md) | 4 |

```powershell
cmake -S juegos/sf2 -B build/sf2 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
```

```powershell
cmake --build build/sf2
```

```powershell
build/sf2/sf2check RUTA/roms/sf2 --todos
```

```powershell
build/sf2/sf2run RUTA/roms/sf2 --dump-frames volcado.txt --dump-samples 600
```

El código recompilado sale de tus ROM durante el build y queda en la carpeta del build (no se versiona). Con `ARCADE_ROMS` (la
carpeta del set padre o la que tiene los `.zip`, igual en todos los juegos), `sf2run` puede correrlo y compararlo con el intérprete:

```powershell
cmake -S juegos/sf2 -B build/sf2 -DARCADE_ROMS=RUTA/roms/sf2
```

```powershell
cmake --build build/sf2
```

```powershell
build/sf2/sf2run RUTA/roms/sf2 --mode validate --frames 3600 --seed 2
```

`--mode recomp` corre solo el código recompilado; `--mode interp --trace ARCHIVO` escribe una traza que `sf2recomp` suma al
análisis (CMake toma las que haya en `build/sf2/trazas/`; `sf2ce` y `slammast` la necesitan para no dejar nada al intérprete). El generador es
común: [`nucleos/m68k_gen/`](nucleos/m68k_gen/PROCEDENCIA.md).

El vídeo (CPS-A y CPS-B) está en `placas/cps1/src/cps1_video.c`, port de `cps1_v.cpp` de MAME (BSD-3-Clause, con su aviso, que también llevan los perfiles de cada juego). Con `--png` se guarda una captura cada `--cada` fotogramas (en una carpeta que ya exista), que se comparan con las de `placas/cps1/mame/captura.lua` usando `python tools/oraculo/oraculo.py imagenes`:

```powershell
build/sf2/sf2run RUTA/roms/sf2 --frames 3000 --png CARPETA --cada 100
```

El sonido (Z80, YM2151 y OKI MSM6295) está en `placas/cps1/src/cps1_sonido.c`, y el de las placas con QSound (Z80 cifrado, QSound y las dos RAM que comparte con el 68000), en `cps1_qsound.c`: la placa usa uno u otro según las ROM que traiga el set. Con `--wav` se guarda el audio a 48 000 Hz, que sale igual, muestra a muestra, al que graba MAME con `-wavwrite`:

```powershell
build/sf2/sf2run RUTA/roms/sf2 --frames 3000 --wav audio.wav
```

Con `--pelear` juega de verdad (elige luchador y pelea, con `--jugadores 2` entra también el segundo) con la misma entrada que
`MAME_ENTRADA=pelear` en `placas/cps1/mame/`, para comparar partidas enteras:

```powershell
build/sf2/sf2run RUTA/roms/sf2 --pelear --seed 12 --frames 18000 --png CARPETA --cada 500
```

[`nucleos/okim6295/`](nucleos/okim6295/PROCEDENCIA.md): el OKI MSM6295 (cuatro voces ADPCM), port a C de MAME (BSD-3-Clause).

[`nucleos/qsound/`](nucleos/qsound/PROCEDENCIA.md): el QSound de Capcom (DL-1425: 16 voces PCM y 3 ADPCM en estéreo, con eco), port a C de MAME (BSD-3-Clause). Necesita la ROM del chip, `dl-1425.bin`, que en MAME va aparte, en `qsound.zip`.

[`nucleos/kabuki/`](nucleos/kabuki/PROCEDENCIA.md): el descifrado del Z80 con programa cifrado de Capcom, port a C de MAME (BSD-3-Clause).

[`nucleos/msm5205/`](nucleos/msm5205/PROCEDENCIA.md): el OKI MSM5205 (una voz ADPCM a la que la placa le pone cada nibble), escrito aquí. La cuenta del ADPCM, que comparte con el MSM6295, está en [`nucleos/oki_adpcm/`](nucleos/oki_adpcm/PROCEDENCIA.md), port a C de MAME (BSD-3-Clause).

[`nucleos/namco_wsg/`](nucleos/namco_wsg/PROCEDENCIA.md): el generador de sonido de Namco (tres voces de tabla de onda) de Pac-Man, escrito aquí.

[`nucleos/pacman_video/`](nucleos/pacman_video/PROCEDENCIA.md): el circuito de vídeo de Pac-Man, que también lleva Pengo, escrito aquí.

[`nucleos/remuestreo/`](nucleos/remuestreo/PROCEDENCIA.md): el remuestreador con el que MAME mezcla los chips, port a C (BSD-3-Clause).

[`nucleos/m68k_irq/`](nucleos/m68k_irq/PROCEDENCIA.md): en qué momento el 68000 decide si atiende una interrupción, instrucción por instrucción, como MAME (datos de su microcódigo, BSD-3-Clause). Lo usa CPS1; el núcleo `m68k` no cambia.

[`nucleos/m68k_placa/`](nucleos/m68k_placa/PROCEDENCIA.md): lo que rodea al 68000 en una placa y que cada una escribía aparte: los vectores, los tiempos de las interrupciones de MAME y el paso entre el código recompilado y el intérprete. Pruebas:

```powershell
python -m unittest discover -s nucleos/m68k_placa
```

[`nucleos/bus/`](nucleos/bus/PROCEDENCIA.md): el mapa de memoria del 68000 de cada placa como una tabla, con una fila por zona. De ella salen las lecturas y escrituras del bus y las direcciones que el recompilador da por buenas. Pruebas:

```powershell
python -m unittest discover -s nucleos/bus
```

[`nucleos/bus_z80/`](nucleos/bus_z80/PROCEDENCIA.md), [`nucleos/z80_placa/`](nucleos/z80_placa/PROCEDENCIA.md) y [`nucleos/z80_gen/`](nucleos/z80_gen/PROCEDENCIA.md): lo mismo para un Z80 que lleva el juego. Su mapa como tabla, el bucle que lo corre y su recompilador, que comparte con el del 68000 lo de [`nucleos/gen/`](nucleos/gen/PROCEDENCIA.md). Pruebas:

```powershell
python -m unittest discover -s nucleos/bus_z80
```

```powershell
python -m unittest discover -s nucleos/z80_gen
```

[`nucleos/konami/`](nucleos/konami/PROCEDENCIA.md), [`nucleos/konami_placa/`](nucleos/konami_placa/PROCEDENCIA.md) y [`nucleos/konami_gen/`](nucleos/konami_gen/PROCEDENCIA.md): la CPU Konami (la de The Simpsons, con los ciclos medidos en MAME uno por uno), el bucle que la corre y su recompilador. Pruebas:

```powershell
python -m unittest discover -s nucleos/konami -p "test_*.py"
```

```powershell
python -m unittest discover -s nucleos/konami_gen -p "test_*.py"
```

[`nucleos/m6809/`](nucleos/m6809/PROCEDENCIA.md), [`nucleos/m6809_placa/`](nucleos/m6809_placa/PROCEDENCIA.md) y [`nucleos/m6809_gen/`](nucleos/m6809_gen/PROCEDENCIA.md): lo mismo para el 6809 (MC6809 y HD6309 en modo emulación). Lo que comparten las dos CPU está en [`nucleos/familia6809/`](nucleos/familia6809/PROCEDENCIA.md). Pruebas:

```powershell
python -m unittest discover -s nucleos/m6809 -p "test_*.py"
```

```powershell
python -m unittest discover -s nucleos/m6809_gen -p "test_*.py"
```

[`nucleos/hd6301/`](nucleos/hd6301/PROCEDENCIA.md): la CPU del Hitachi HD6301 (la segunda de Double Dragon), con los ciclos medidos en MAME. Pruebas:

```powershell
python -m unittest discover -s nucleos/hd6301 -p "test_*.py"
```

[`nucleos/konami_sonido/`](nucleos/konami_sonido/PROCEDENCIA.md): la placa de sonido de TMNT2, Sunset Riders y The Simpsons (Z80, YM2151 y K053260), con su mezcla.

[`placas/comun/`](placas/comun/README.md): el chasis de las placas con un 68000, un Z80, una CPU Konami o un 6809. El cargador de sets por regiones, el planificador (cuadros, IRQ y perro guardián), el volcado del oráculo, el estado guardado y el programa sin ventana (`<juego>run`; `--ayuda` dice sus opciones). Cada placa solo se describe. Lo usan todos los juegos. Pruebas:

```powershell
python -m unittest discover -s placas/comun/tests -p "test_*.py"
```

`placas/technos-ddragon/`: la placa de Technos de Double Dragon y Double Dragon II: su CPU principal, su mapa, su vídeo, el YM2151 con la mezcla, y el reparto del tiempo entre sus tres CPU. Cada juego pone la segunda CPU, la del sonido con sus voces, y sus sets.

[`nucleos/crc32/`](nucleos/crc32/): el CRC-32 de MAME y de zip, para no repetirlo en cada juego.

[`nucleos/zip/`](nucleos/zip/PROCEDENCIA.md): lee las ROM de los `.zip` de MAME (merged, split y non-merged), sin zlib. Lo usan el cargador de los juegos y `arcade`.

[`nucleos/estado/`](nucleos/estado/): el envoltorio de los estados guardados (compresión y cabecera), para no repetirlo en cada placa.

[`nucleos/png/`](nucleos/png/): capturas PNG sin compresión y sin zlib, para comparar el vídeo con MAME.

## La placa de Pac-Man

`placas/namco-pacman/`: la placa de Pac-Man, con un Z80 y el generador de sonido de Namco. Cada juego pone su tabla de sets y el perfil de cada set (`src/<id>_juego.c`): sus interruptores de fábrica, sus mandos, qué cables de sus ROM van cruzados y lo que cambie su placa. Ese archivo lo escribe `tools/medir_juego.py` midiendo en MAME, y `tools/alta/auto.py` da de alta el juego entero.

[Pac-Man](juegos/puckman/README.md) y [Ponpoko](juegos/ponpoko/README.md) se dieron de alta a mano, y tienen grabada una partida que pasa de nivel. Los demás los dio de alta `tools/alta/auto.py`: son iguales a MAME en el arranque, el vídeo, el sonido y la partida de todos sus sets, pero nadie los ha jugado en la ventana. Cuáles no caben y por qué está en [`docs/FAMILIAS.md`](docs/FAMILIAS.md#lo-que-dio-el-piloto-de-la-placa-de-pac-man).

| Juego | Sets | Jugadores | De particular |
|---|---|---|---|
| [Birdiy](juegos/birdiy/README.md) | 1 | 2, por turnos | Los sprites girados y el sonido siempre encendido |
| [Eyes](juegos/eyes/README.md) | 5 | 2, por turnos | |
| [Jump Shot](juegos/jumpshot/README.md) | 2 | 2 a la vez | |
| [Lizard Wizard](juegos/lizwiz/README.md) | 1 | 2, por turnos | |
| [Mr. TNT](juegos/mrtnt/README.md) | 2 | 2, por turnos | |
| [Naughty Mouse](juegos/nmouse/README.md) | 2 | 2, por turnos | |
| [Pac-Man Plus](juegos/pacplus/README.md) | 1 | 2, por turnos | |
| [Woodpecker](juegos/woodpeck/README.md) | 2 | 2, por turnos | |

## Decisiones

- **Un monorepo:** núcleos, launcher y juegos son carpetas del mismo repo. Sunset Riders entró el 21 de diciembre de 2026 (`juegos/ssriders/`, con su historial); el repo `sunsetriders-arcade-recomp` queda como estaba. Simpsons entró el 22 (`juegos/simpsons/`, con su historial); `simpsons-arcade-recomp` también queda como estaba. Los dos son privados: los enlaces a sus PR e issues, aquí y en `docs/` y `nucleos/`, solo le abren al autor.
- **Licencia MIT.** El código de terceros conserva la suya: ver [Licencia y código de terceros](#licencia-y-código-de-terceros).
- **MAME 0.289 es dependencia de desarrollo.** Vive fuera del repo y sirve como referencia de datos y comportamiento. De su código solo entran ports de archivos BSD-3-Clause, con su aviso; nada con licencia GPL.
- **K053260:** la copia de Sunset (port de `k053260.cpp` de MAME, BSD-3-Clause), decidido el 20 de diciembre de 2026 al compararla con el código de MAME 0.289. La de Simpsons se aparta en el pan, el ADPCM, apagar la tecla y el reinicio; está corregida en [Simpsons #12](https://github.com/Xalcker/simpsons-arcade-recomp/pull/12) y el audio contra MAME apenas cambia (ver `docs/INVENTARIO.md`).

## Reglas

- Nunca se versionan archivos de los juegos, código generado a partir de ellos ni su arte (`.gitignore` los excluye).
- Finales de línea LF, salvo `.bat`, `.cmd` y `.ps1` (CRLF).
- Los commits usan el email noreply de la cuenta de GitHub.

## ROM, marcas y dueños de los juegos

- **Las ROM no vienen y aquí no se piden ni se comparten.** Usa solo las que tengas derecho a usar, por ejemplo las que saques de una placa tuya, según las leyes de tu país. No pongas ROM ni enlaces para bajarlas en los issues ni en los PR.
- **Lo que sí hay sobre cada juego** son datos para reconocer sus archivos y describir su placa: nombres, tamaños, CRC-32 y SHA-1, relojes, mapas de memoria e interruptores.
- **El código recompilado sale de tus ROM** y lleva dentro el programa del juego. Se queda en tu carpeta `build/`: no lo subas ni lo repartas, tampoco dentro de un ejecutable ya compilado.
- **Los nombres de los juegos, de las empresas y de los chips** son marcas de sus dueños (Capcom, Konami, Namco, Sega, Taito, Technos, Toaplan y otros) y se usan solo para decir de qué placa se trata. Este proyecto no está hecho, avalado ni patrocinado por ellos.
- **Tampoco es parte de MAME** ni lo avala su equipo. MAME es una marca registrada de Gregory Ember; aquí se nombra porque sus sets son la entrada y sus salidas, la referencia de las pruebas.

## Licencia y código de terceros

El código de este repo es [MIT](LICENSE). Estas partes son ports a C de otros proyectos, o datos sacados de ellos, y conservan su licencia **BSD-3-Clause**; el aviso completo está en cada archivo o en el `PROCEDENCIA.md` de su carpeta, y no se puede quitar:

| Parte | De dónde sale | Titulares |
|---|---|---|
| [`nucleos/ym2151/`](nucleos/ym2151/PROCEDENCIA.md), [`nucleos/ym2610/`](nucleos/ym2610/PROCEDENCIA.md) y [`nucleos/ym3812/`](nucleos/ym3812/PROCEDENCIA.md) | [ymfm](https://github.com/aaronsgiles/ymfm) | Aaron Giles |
| [`nucleos/upd4990a/`](nucleos/upd4990a/PROCEDENCIA.md) | MAME, `upd1990a.cpp` | Curt Coder, hap |
| `placas/neogeo/src/neogeo_video.c` | MAME, `neogeo_spr.cpp` y `neogeo_v.cpp` | Bryan McPhail, Ernesto Corvi, Andrew Prime, Zsolt Vasvari |
| [`nucleos/k053260/`](nucleos/k053260/PROCEDENCIA.md) | MAME, `k053260.cpp` | Ernesto Corvi, Alex W. Jackson |
| [`nucleos/k054539/`](nucleos/k054539/PROCEDENCIA.md) y [`nucleos/k054321/`](nucleos/k054321/PROCEDENCIA.md) | MAME, `k054539.cpp` y `k054321.cpp` | Olivier Galibert |
| [`nucleos/okim6295/`](nucleos/okim6295/PROCEDENCIA.md) | MAME, `okim6295.cpp` | Mirko Buffoni, Aaron Giles |
| [`nucleos/oki_adpcm/`](nucleos/oki_adpcm/PROCEDENCIA.md) | MAME, `okiadpcm.cpp` | Andrew Gardner, Aaron Giles |
| [`nucleos/qsound/`](nucleos/qsound/PROCEDENCIA.md) | MAME, `qsoundhle.cpp` | superctr, Valley Bell |
| [`nucleos/kabuki/`](nucleos/kabuki/PROCEDENCIA.md) | MAME, `kabuki.cpp` | Nicola Salmoria |
| [`nucleos/remuestreo/`](nucleos/remuestreo/PROCEDENCIA.md) | MAME, `resampler.cpp` | Olivier Galibert |
| [`nucleos/m68k_irq/`](nucleos/m68k_irq/PROCEDENCIA.md) (los datos) | MAME, el microcódigo del 68000 | Olivier Galibert |
| `placas/cps1/src/cps1_video.c` y `juegos/<id>/src/<id>_juego.c` de `ffight`, `sf2`, `sf2ce`, `sf2hf` y `sfzch` | MAME, `cps1_v.cpp` | Paul Leaman |

La ventana usa [SDL 3](https://github.com/libsdl-org/SDL) (licencia zlib), que no viene en el repo.
