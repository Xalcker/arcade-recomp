# arcade-recomp

Recompilaciones estáticas de arcades a partir de sets de MAME, con núcleos de CPU y chips compartidos y un solo launcher al que se agregan o quitan juegos.

**Estado (25 de diciembre de 2026):** en este repo viven doce juegos. [TMNT2](juegos/tmnt2/README.md), el primero que nació aquí, ya pasó sus compuertas (G0, G1, G3 y G6 hechas; G2, G4, G5 y G7 acotadas). [Sunset Riders](juegos/ssriders/README.md) venía de su propio repo y entró con su historial; con las mismas ROMs, sus volcados, su audio y sus capturas salen idénticos byte a byte a los de antes, y sus compuertas están en [`juegos/ssriders/ESTADO.md`](juegos/ssriders/ESTADO.md). [The Simpsons](juegos/simpsons/README.md) entró igual, el 22 de diciembre, y el 26 se rehízo sobre el chasis común, con su CPU Konami recompilada y los ciclos de MAME; sus compuertas, en [`juegos/simpsons/ESTADO.md`](juegos/simpsons/ESTADO.md). Todos compilan los núcleos de `nucleos/`, sin copias. Del plan: fases 0, 1 y 2 hechas, la fase 3 (núcleos) empezada y un borrador del flujo de alta de juegos (fase 6) con sus herramientas. El plan, el estado de cada fase y lo que falta están en [`docs/PLAN.md`](docs/PLAN.md). [Final Fight](juegos/ffight/README.md) es el primero dado de alta con ese flujo; sus compuertas, en [`juegos/ffight/ESTADO.md`](juegos/ffight/ESTADO.md). [Snow Bros](juegos/snowbros/README.md), de Toaplan sobre placa Kaneko, es el primero de otra familia de hardware dado de alta con el flujo; sus compuertas, en [`juegos/snowbros/ESTADO.md`](juegos/snowbros/ESTADO.md). [X-Men](juegos/xmen/README.md), de Konami (GX065, cuatro jugadores), usa los chips de vídeo de Konami del repo y sus núcleos del K054539 y el K054321; sus compuertas, en [`juegos/xmen/ESTADO.md`](juegos/xmen/ESTADO.md). [Pac-Man](juegos/puckman/README.md), de Namco, es el primero con un Z80 como CPU principal y con la pantalla de pie; sus compuertas, en [`juegos/puckman/ESTADO.md`](juegos/puckman/ESTADO.md). Sobre la misma placa CPS1 están [Street Fighter II](juegos/sf2/README.md), [Champion Edition](juegos/sf2ce/README.md), [Hyper Fighting](juegos/sf2hf/README.md) y [Street Fighter Alpha](juegos/sfzch/README.md) (ver [CPS1](#cps1-sf2-sf2ce-sf2hf-sfzch)).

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

[`nucleos/m68k/`](nucleos/m68k/PROCEDENCIA.md): el 68000 (intérprete, semántica de cada instrucción compartida con el código generado, desensamblador, ayudas del recompilador y la métrica común), copia de `shared/` de [retrorecomp](https://github.com/Xalcker/retrorecomp), la misma que ya usa Sunset Riders (MIT, mismo titular; sin código de MAME ni de Musashi). **Con una sola diferencia, anotada como parche:** `m68k_ops.h` lleva el guardia de `M68K_INL` (siete líneas) que necesita el código que genera el recompilador de Sunset; la prueba exige que, sin esas líneas, el archivo sea el de retrorecomp. Cada juego pone su `m68k_host.h` y su bus. Pruebas: 103 comprobaciones en C sin ROM de ningún juego, y con `SST_M68K` (la carpeta `testroms/680x0/68000/v1` que baja `make testroms` de retrorecomp) las 1 000 058 SingleStepTests: pasan todas en el intérprete y en el camino del código generado, y 782 189 (78,21 %) con la secuencia de accesos al bus, lo mismo que documenta retrorecomp. **Sunset** ([Sunset #9](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/9)) lo usa desde el 20 de diciembre de 2026: movió su copia idéntica a `src/nucleos/m68k/`, con el volcado y el audio de `ssrun` idénticos a los de antes.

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

**G1 de TMNT2 (CPU y ROM):** [`placas/konami-tmnt2/`](placas/konami-tmnt2/) (entonces en `juegos/tmnt2/src/`) trae la placa, su bus (ROM de 1 MB y RAM de 16 KB; lo demás, sin dispositivo hasta G2), el cargador de los 7 sets (tamaño, CRC-32 y SHA-1 de los 13 archivos de cada uno) y su comprobador (hoy, `tmnt2run --comprobar`). Como vive en este repo, usa `nucleos/m68k` y `nucleos/sha1` directamente, sin copiarlos. Con tus ROM, MAME y las SingleStepTests: los 7 sets coinciden, el 68000 arranca en 0x001000 con la pila en 0x104B00 y corre 200 000 instrucciones sin excepciones, su ROM es byte a byte la que ve MAME 0.289 y pasa 1 000 058 de 1 000 058 SingleStepTests con la cabecera de su placa.

```powershell
python -m unittest discover -s juegos/tmnt2/tests -p "test_*.py"
```

**G2 de TMNT2 (arranque):** el bus ahora lleva la E/S del mapa de MAME (entradas, monedas, EEPROM, watchdog, el registro de la IRQ del K052109, paleta, sprites y los chips sin lógica todavía), `kt2_placa.c` controla el cuadro (vblank, IRQ de nivel 4 y watchdog) y `tools/tmnt2run.c` corre el intérprete y escribe el volcado del oráculo (`--dump-frames`, `--dump-samples`, `--set`, `--frames`, `--nvram`). `mame/volcado_cuadros.lua` escribe el mismo volcado desde MAME 0.289, con la misma entrada de prueba. Con tus ROM y MAME, en los 7 sets: la paleta y la RAM sin las pilas ni los registros que guarda el manejador de la IRQ son **idénticas a MAME en todos los cuadros** (600 por set y 1500 en `tmnt2`), y también lo son las 64 primeras lecturas de la EEPROM y todo lo que el juego escribe en ella, en las monedas y en el K053260; los toques al watchdog salen con los mismos intervalos de ciclos. La diferencia que queda (en qué punto del bucle de espera atiende la IRQ el 68000) está explicada en [`juegos/tmnt2/ficha.md`](juegos/tmnt2/ficha.md) y no cambia el estado del juego; por ella G2 queda **acotada**, no «hecha» (ver [`juegos/tmnt2/ESTADO.md`](juegos/tmnt2/ESTADO.md)).

**G3 de TMNT2 (recompilación):** `tmnt2recomp` (un port del recompilador de Sunset; hoy, [el generador común del 68000](nucleos/m68k_gen/PROCEDENCIA.md)) lee el programa del 68000 de tu set y escribe C: una función por tramo de código, 34 077 instrucciones en 154 funciones del set padre. El código generado **no se versiona** y vale para un solo set; las pruebas lo generan en una carpeta temporal. `tmnt2run --mode interp|recomp|validate` corre el intérprete, el código recompilado o los dos a la vez, cuadro a cuadro. Con tus ROM: con otras semillas de entrada, el código recompilado ejecuta 0 instrucciones con el intérprete (hasta 20 000 cuadros), `validate` no encuentra ninguna diferencia (registros, memorias, chips y ciclos) y los volcados del oráculo del intérprete y del recompilado son **idénticos byte a byte**, también con la reinicialización forzada del watchdog; los dos aceptan la IRQ en el mismo ciclo y la misma instrucción. Las pruebas con el set real necesitan la ROM. Sin ROM, un programa del 68000 escrito a mano pasa por el generador y el intérprete.

**G4 de TMNT2 (vídeo):** `placas/konami-tmnt2/src/kt2_video.c` dibuja las tres capas del K052109, los sprites del K053245, la prioridad del K053251 y la paleta con sombras y atenuación (304 x 224), y `tmnt2_prot.c` es la protección 053990, que arma los sprites en la RAM de sprites. El dibujo parte del de Sunset Riders, que comparte los chips. `tmnt2run --png CARPETA --cada N` guarda imágenes y `mame/captura.lua` guarda las de MAME; `python tools/oraculo/oraculo.py imagenes REF OTRA --cada N` las compara píxel a píxel (sin Pillow). Con tus ROM y MAME 0.289: **idénticas píxel a píxel** las 60 capturas de la entrada de la ficha (con un fundido de verdad), las 40 de una entrada al azar en la partida, las 36 combinaciones forzadas de sombra, resaltado y atenuación y las de los 6 clones, y la RAM de sprites coincide byte a byte con la de MAME en 1500 cuadros. **La excepción:** con una captura por fotograma, 8 de los 300 primeros (la autoprueba del arranque, antes de la IRQ) difieren de MAME: el 68000 y el estado son los mismos, la causa no se encontró, y desde el fotograma 141 todo es idéntico (ver la ficha); por eso G4 queda **acotada**, no «hecha». Lo que dio capturas distintas al principio fue un desplazamiento de 8 píxeles (el área visible de TMNT2 empieza en la columna 8) y el muestreo de los sprites con zoom y volteo.

**G5 de TMNT2 (sonido):** `kt2_sonido.c` (hoy [`nucleos/konami_sonido`](nucleos/konami_sonido/PROCEDENCIA.md)) lleva el Z80 con su mapa, el YM2151 ([`nucleos/ym2151/`](nucleos/ym2151/PROCEDENCIA.md)), el K053260 con sus latches y el NMI que pide al Z80, y mezcla el audio como MAME (YM2151 a 1,0 y K053260 a 0,75 por lado, 55930 Hz). Es el modelo de Sunset Riders con lo que cambia en este arcade. `tmnt2run --wav ARCHIVO` guarda el audio, y el volcado del oráculo trae la RAM del Z80 (`zram`, la del instante del vblank) y lo que el Z80 escribe en los chips. Con tus ROM y MAME 0.289: en los 7 sets (600 cuadros cada uno) la RAM del Z80 y las escrituras a los chips son **idénticas, con el mismo cuadro**, y el audio sale a 1,002-1,003 veces el nivel de MAME con correlación 1,000; en la corrida larga de `tmnt2` (6000 cuadros) las 218 404 escrituras al YM2151 son las de MAME en orden y valor y las 265 210 del K053260 también salvo **una** que MAME hace de más, la RAM del Z80 difiere en 110 cuadros (un byte cada vez) y el audio sale a 1,015 veces el nivel de MAME con correlación del nivel por segundo de 0,997 y de la envolvente de 0,996 (Sunset: 1,016, 1,000 y 0,998). La causa de esas diferencias no se encontró (un corrimiento fijo del instante del corte no las arregla), así que G5 queda **acotada**, no «hecha» ([#29](https://github.com/Xalcker/arcade-recomp/pull/29); ver la ficha). `oraculo.py audio` pide numpy; el audio se comparó con `tools/inventario/audio_cmp.c` (solo C estándar).

**G6 de TMNT2 (partida):** `tmnt2run --avanzar --jugadores N` juega solo (camina a la derecha atacando) y con `MAME_ENTRADA=avanzar` MAME juega igual. Con tus ROM y MAME 0.289: **los 7 sets terminan el nivel 1**, con uno y con todos sus jugadores; en 6000 cuadros de cada set, y en 30 000 de `tmnt2` (nivel 1 con su jefe y principio del 2), la RAM de sprites, la paleta, la RAM sin las pilas y todo lo que el 68000 escribe son **idénticos** a MAME, sin reinicios del watchdog; el audio de 510 s sale a 1,009 veces el nivel de MAME con correlación 0,998. El código recompilado de los 7 sets, con las tablas del despachador y la traza de una partida, no deja **ninguna instrucción al intérprete** y coincide con él cuadro a cuadro. Jugar mucho rato destapó un fallo: a los 80 s el audio moría porque el Z80 se quedaba dormido esperando un NMI; está corregido (Sunset Riders tiene el mismo código). El juego solo lee su EEPROM: no hay récords que guardar.

**G7 de TMNT2 (cierre):** [`juegos/tmnt2/README.md`](juegos/tmnt2/README.md) explica cómo compilarlo y jugarlo. `tmnt2` lo abre en la ventana común (ver abajo); `kt2_estado.c` guarda y carga el estado completo de la placa (F5 y F8, o `tmnt2run --estado-guardar` y `--estado-cargar`), y con tus ROM cargar un estado da lo mismo que no haber cortado. **No está en un launcher:** se diseña en la fase 5.

**Desde el 25 de diciembre de 2026** los dos juegos llevan los tiempos del 68000 y el reparto de tiempo entre CPU de MAME, y las diferencias que se cuentan arriba (las pilas, el arranque, la RAM del Z80 y el audio) ya no están: la memoria, los sucesos, el sonido y la imagen son los de MAME 0.289 en todo lo que se compara. Lo que se midió, en el `ESTADO.md` de cada uno.

Las pruebas de los dos son las comunes de las compuertas ([`placas/comun/tests/compuertas.py`](placas/comun/tests/compuertas.py)) y lo que solo tiene cada uno. Las que usan ROM y MAME se activan con `TMNT2_ROMS` o `SSRIDERS_ROMS` (la carpeta del set padre, con los clones en subcarpetas), `MAME_EXE` y `SST_M68K`.

## La ventana común

[`frontal/`](frontal/README.md) es la ventana que comparten los juegos (SDL3: vídeo, audio, teclado y mandos, menú del juego, ranuras de estado, rebobinado y avance rápido); cada juego pone solo su `driver.c`. La usan los doce juegos: Simpsons, Sunset Riders, TMNT2, Final Fight, los tres Street Fighter II, Street Fighter Alpha, Snow Bros, X-Men, Pac-Man y Pengo. Cómo encaja todo está en el [estándar](docs/ESTANDAR.md).

## Pruebas en local

Mientras el repo sea privado, las pruebas se corren en tu máquina antes de fusionar un PR:

```powershell
python tools/pruebas.py
```

Corre las pruebas de Python de `tools/`, `nucleos/`, `frontal/`, `arcade/`, `placas/` y `juegos/`, compila cada juego con CMake y clang en `build/pruebas/` y pasa su `ctest`. Hacen falta Python 3, cmake, ninja y clang. Sin variables de entorno no usa ROMs; con `<ID>_ROMS` (`TMNT2_ROMS`, `SSRIDERS_ROMS`, `PUCKMAN_ROMS`...), `MAME_EXE` o `SST_M68K` activa además las pruebas que las usan. Con `CPS1_ROMS` activa las de los juegos de CPS1. Con `SDL3_DIR` (o SDL3 donde CMake lo encuentre) compila y prueba también la ventana común.

[`.github/workflows/ci.yml`](.github/workflows/ci.yml) se conserva, pero no corre mientras el repo sea privado. Si pasa a público, vuelve a correr en cada PR y en `main`, en Linux y Windows.

[`nucleos/er5911/`](nucleos/er5911/PROCEDENCIA.md): la EEPROM ER5911 de 8 bits, copia **sin cambios** de la que escribió Sunset Riders para su placa (MIT, mismo titular; comportamiento según MAME, código propio). Pruebas: 35 comprobaciones del protocolo (READ, WRITE, EWEN, EWDS, ERAL y el bloqueo tras el reinicio).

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

Los cuatro juegos comparten una sola placa, [`placas/cps1/`](placas/cps1/): el bus del 68000 sobre `nucleos/m68k`, el cargador y el comprobador de ROM. Cada juego aporta su tabla de sets (generada desde su ficha) y el perfil de cada set, en `src/<juego>_juego.c`: dónde está su E/S, qué CPS-B y qué mapeador lleva y las rarezas de los piratas. La placa no nombra a ningún set. Tienen hechas **G2** (arranque), **G3** (recompilación), **G4** (vídeo), **G5** (sonido) y **G6** (partida), y **G7** (cierre) acotada porque todavía no hay launcher: se juegan en la ventana común, con estado guardado (cada uno explica cómo en su README). El juego corre con el intérprete o con su código recompilado, su volcado por cuadro sale igual al de MAME 0.289, sus capturas son idénticas píxel a píxel y su audio, muestra a muestra, también en partidas de 10 minutos con uno y con dos jugadores. El cargador arma los 81 sets de las fichas como MAME, incluidos los hackeos y las copias piratas que acomodan la ROM a su manera. Dos están incompletos porque a MAME le faltan volcados (`sf2stt`, que no arranca, y `sf2amf`).

[Final Fight](juegos/ffight/README.md) (`juegos/ffight/`) usa la misma placa. El driver de la ventana, el estado guardado y las entradas que juegan de verdad (`--pelear` y `--avanzar`) están en `placas/cps1/`, comunes a todos sus juegos.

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
carpeta del set padre, igual en todos los juegos), `sf2run` puede correrlo y compararlo con el intérprete:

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
análisis (CMake toma las que haya en `build/sf2/trazas/`; `sf2ce` la necesita para no dejar nada al intérprete). El generador es
común: [`nucleos/m68k_gen/`](nucleos/m68k_gen/PROCEDENCIA.md).

El vídeo (CPS-A y CPS-B) está en `placas/cps1/src/cps1_video.c`, port de `cps1_v.cpp` de MAME (BSD-3-Clause, con su aviso, que también llevan los perfiles de cada juego). Con `--png` se guarda una captura cada `--cada` fotogramas (en una carpeta que ya exista), que se comparan con las de `placas/cps1/mame/captura.lua` usando `python tools/oraculo/oraculo.py imagenes`:

```powershell
build/sf2/sf2run RUTA/roms/sf2 --frames 3000 --png CARPETA --cada 100
```

El sonido (Z80, YM2151 y OKI MSM6295) está en `placas/cps1/src/cps1_sonido.c`. Con `--wav` se guarda el audio a 48 000 Hz, que sale igual, muestra a muestra, al que graba MAME con `-wavwrite`:

```powershell
build/sf2/sf2run RUTA/roms/sf2 --frames 3000 --wav audio.wav
```

Con `--pelear` juega de verdad (elige luchador y pelea, con `--jugadores 2` entra también el segundo) con la misma entrada que
`MAME_ENTRADA=pelear` en `placas/cps1/mame/`, para comparar partidas enteras:

```powershell
build/sf2/sf2run RUTA/roms/sf2 --pelear --seed 12 --frames 18000 --png CARPETA --cada 500
```

[`nucleos/okim6295/`](nucleos/okim6295/PROCEDENCIA.md): el OKI MSM6295 (cuatro voces ADPCM), port a C de MAME (BSD-3-Clause).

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

[`nucleos/konami_sonido/`](nucleos/konami_sonido/PROCEDENCIA.md): la placa de sonido de TMNT2, Sunset Riders y The Simpsons (Z80, YM2151 y K053260), con su mezcla.

[`placas/comun/`](placas/comun/README.md): el chasis de las placas con un 68000, un Z80 o una CPU Konami. El cargador de sets por regiones, el planificador (cuadros, IRQ y perro guardián), el volcado del oráculo, el estado guardado y el programa sin ventana (`<juego>run`; `--ayuda` dice sus opciones). Cada placa solo se describe. Lo usan todos los juegos. Pruebas:

```powershell
python -m unittest discover -s placas/comun/tests -p "test_*.py"
```

[`nucleos/crc32/`](nucleos/crc32/): el CRC-32 de MAME y de zip, para no repetirlo en cada juego.

[`nucleos/estado/`](nucleos/estado/): el envoltorio de los estados guardados (compresión y cabecera), para no repetirlo en cada placa.

[`nucleos/png/`](nucleos/png/): capturas PNG sin compresión y sin zlib, para comparar el vídeo con MAME.

## Decisiones

- **Un monorepo privado:** núcleos, launcher y juegos son carpetas del mismo repo. Sunset Riders entró el 21 de diciembre de 2026 (`juegos/ssriders/`, con su historial); el repo `sunsetriders-arcade-recomp` queda como estaba. Simpsons entró el 22 (`juegos/simpsons/`, con su historial); `simpsons-arcade-recomp` también queda como estaba.
- **Licencia MIT.** El código de terceros conserva su aviso: ymfm (BSD-3-Clause), el port del K053260 de MAME (BSD-3-Clause, ya en `nucleos/k053260/`) y Musashi (MIT).
- **MAME 0.289 es dependencia de desarrollo.** Vive fuera del repo y solo sirve como referencia de datos y comportamiento; no se copia su código.
- **K053260:** la copia de Sunset (port de `k053260.cpp` de MAME, BSD-3-Clause), decidido el 20 de diciembre de 2026 al compararla con el código de MAME 0.289. La de Simpsons se aparta en el pan, el ADPCM, apagar la tecla y el reinicio; está corregida en [Simpsons #12](https://github.com/Xalcker/simpsons-arcade-recomp/pull/12) y el audio contra MAME apenas cambia (ver `docs/INVENTARIO.md`).

## Reglas

- Nunca se versionan archivos de los juegos, código generado a partir de ellos ni su arte (`.gitignore` los excluye).
- Finales de línea LF, salvo `.bat`, `.cmd` y `.ps1` (CRLF).
- Los commits usan el email noreply de la cuenta de GitHub.
