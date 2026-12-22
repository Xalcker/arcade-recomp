# Plan: núcleos compartidos y multi-launcher de arcades

Fases y riesgos del autor. Las mediciones y referencias son del 13 de diciembre de 2026; el estado de las fases está al 20 de diciembre de 2026 (ver «Estado»).

## Estado de partida

| Proyecto | Repo | Licencia | CPU y chips |
|---|---|---|---|
| The Simpsons | `simpsons-arcade-recomp` (privado) | Sin LICENSE | CPU principal Konami 053248 (6809, recompilador propio), Z80, YM2151, K053260, K052109, K053246/K053247, K053251 |
| Sunset Riders | `sunsetriders-arcade-recomp` (privado) | MIT | 68000, Z80, YM2151, K053260, protección en 0x1C0800 |
| retrorecomp | público | MIT | Núcleos comunes en `shared/`: 68000 y Z80 |
| SF2Recomp | público | GPL-2.0 | Runtime propio; Musashi (MIT) y ymfm (BSD-3) solo para validar |

Simpsons ya usa el YM2151 de ymfm: [PR #8](https://github.com/Xalcker/simpsons-arcade-recomp/pull/8), fusionado el 13 de diciembre de 2026.

## Referencias actuales de Simpsons

Fijadas de nuevo el 20 de diciembre de 2026 con `main` de Simpsons en `8403af3` (incluye #11, #12 y #13), las ROM del set `simpsons` (14 archivos, CRC comprobados), el build `-DSIMPSONS_SETS=simpsons` y MAME 0.289. Con las ROM se pudieron calcular las que antes decían «falta averiguar». **Con el Z80 común** ([Simpsons #15](https://github.com/Xalcker/simpsons-arcade-recomp/pull/15)) cambian el volcado, el audio y las huellas de estado: las líneas «**Z80 común**» de abajo son las vigentes y el resto, las de antes de él.

- **Volcado por cuadro** (3600 entradas, sin `--dump-chips`; es el v1 de [`ORACULO.md`](ORACULO.md), y el SHA-256 de `oraculo.py huella` no depende de la cabecera):
  - Recompilador (`simpsons-cli --mode recomp --frames 8000 --dump-frames ARCHIVO --dump-samples 3600`): `0a7942a09a7d0afbe23a43a7aa676bc53141782917ec477db48a99700d067c53`. **Con el Z80 común** ([Simpsons #15](https://github.com/Xalcker/simpsons-arcade-recomp/pull/15)): `5e3370d6627cb4d7f9eefca968b8f02b772317f5e8cb540c91fdc0312b62f2c4`; en el formato anterior con CRLF (`legado --crlf`, 3737 líneas), `62a0d60ad6dfcc8ce8972908b6d56678c4074c8bc574191a93a5c8dcb576b4a1`. Contra MAME (`e22a6df5…`, sin cambios) queda igual de lejos: primera divergencia en el cuadro 1 (`ram` y `zram`), `ram_sin_pila` distinta en los mismos 34 de 3600 cuadros, y el mismo primer evento distinto de las escrituras del Z80 a los chips (el 23 321 del YM2151 y el 670 del K053260), con 238 324 escrituras al YM2151 y 10 815 al K053260 (antes 238 314 y 10 826) contra las 248 448 y 11 157 de MAME.
  - MAME (`tools/mame_frames.lua` con `SIMPSONS_FRAMES=3600`): `e22a6df5759c2713f55e0c958ce848c066d4f99cd83757a97562c251508ab2cd`.
  - En el formato anterior, con `oraculo.py legado --crlf` (3737 líneas): recompilador `db0c5eb899c0b177732622f751562c32159c5ae1fb5457ed664378c14f756785`, que **sustituye a `6b70328e…`** (de antes de #11); MAME `6d736d971f5cb23d9fb19a75e653211c4cd1eaa2fd9397c3a420f90c66c81606`, igual que el documentado antes.
  - El volcado del recompilador es idéntico byte a byte con #11 y con #12 y #13: estos dos solo cambian el audio y el K053260.
  - Contra MAME (`oraculo.py comparar`): primera divergencia en el cuadro 1 (`ram` y `zram`, distintas en los 3600 cuadros); `ram_sin_pila` distinta en 34 de 3600 cuadros, desde el 6; un evento de `R 1fc4` y dos de `W 1fc6-1fc7` caen un cuadro antes en el recompilador (el 11 y no el 12). Los fotogramas de vídeo son 4209 en el recompilador y 4208 en MAME.
- **Huellas de estado final** (el estado guardado mide 323 080 bytes desde el PR #8):
  - Antes del PR #8 (320 244 bytes): interp `a5c6f1ca032ae81e`, recomp `17bc313210f66ab3` (600 cuadros); validate `d27a1db9ee609802` (3000 cuadros).
  - Tras el PR #8, antes de #11 (medido el 20 de diciembre sobre `17a0744`): recomp `6c24ea35587e7b5f` (600 cuadros) y validate `c9d7ccc38d92a034` (3000 cuadros). El `7d17257f09b33ad4` que se anotó antes para validate no se reproduce con `--mode validate --frames 3000`; el `c9d7ccc3…` es el valor de ese estado, y no se sabe con qué se calculó el otro.
  - Tras [Simpsons #11](https://github.com/Xalcker/simpsons-arcade-recomp/pull/11) (ciclos y fase del vblank): interp `87b9c02dc0240bd4`, recomp `01948bdf60adf469` (600 cuadros); validate `17227404e46cec44` (3000 cuadros). Reproducido el 20 de diciembre sobre `5937d0a`.
  - Con #12 y #13 (`8403af3`): interp `87b9c02dc0240bd4` y recomp `01948bdf60adf469` (600 cuadros) **no cambian** (a los 600 cuadros el estado es el mismo con #11 y con #12 y #13); validate `2ec89ad1b95f0eda` (3000 cuadros) sí cambia.
  - **Ahora**, con el K053260 común ([Simpsons #14](https://github.com/Xalcker/simpsons-arcade-recomp/pull/14)): el estado guardado pasa a 323 096 bytes (16 más, y la firma de `SIMPSST1` a `SIMPSST2`), y con él cambian las tres huellas: interp **`d8fbd2b8dba7c6e8`** y recomp **`4bb3784fe69217c5`** (600 cuadros); validate **`92467b59dd3f73e2`** (3000 cuadros). Cambia el estado guardado (la estructura del K053260), no el juego: el volcado por cuadro, el vídeo y el audio salen idénticos (ver abajo).
  - **Z80 común** ([Simpsons #15](https://github.com/Xalcker/simpsons-arcade-recomp/pull/15)): el estado guardado pasa a 323 112 bytes (la firma, a `SIMPSST3`), y con él cambian las tres huellas: interp **`128677cd8f29564e`**, recomp **`f357f29c5801e867`** (600 cuadros) y validate **`b8163b288cd0b027`** (3000 cuadros). Esta vez sí cambia el comportamiento del Z80 (ver `nucleos/z80/PROCEDENCIA.md` de Simpsons), así que el volcado por cuadro y el audio también cambian, y la cadena de vídeo, no (abajo).
- **`--hash-frames`** (`--mode recomp --frames 3600 --hash-frames --hash-every 1200`), cadenas de 3600 cuadros: vídeo `e98ff0e20143cb4a` (no cambia con #12 y #13); audio `3bda1a5578164427` y estado `ced59ce9a4622394` (con #11: `79659f3253234486` y `00ca8e8a5523f3a8`); total `a6228b00a0e65061` (con #11: `7270585fd78658f0`). La huella del estado final a los 3600 cuadros, `0398b43ea92b8c38`, no cambia con #12 y #13: cambian las cadenas, no el último cuadro. **Con el K053260 común** ([Simpsons #14](https://github.com/Xalcker/simpsons-arcade-recomp/pull/14)): la cadena de vídeo (`e98ff0e20143cb4a`) y la de audio (`3bda1a5578164427`) **no cambian**; la de estado pasa a `6530e3c6b2019c77` y el total a `d94316429891236a`; la huella del estado final a los 3600 cuadros pasa a `75c63f071b3e6068`. **Z80 común:** la cadena de vídeo (`e98ff0e20143cb4a`) **sigue igual**, es decir, las 3600 imágenes son idénticas; audio `9e57cced1355f5a1`, estado `78a7bf68f4006360`, total `2c31e5e9c9381b63`; la huella del estado final a los 3600 cuadros, `d7f656ea725417bb`.
- Interp y recomp siguen dando huellas distintas: [issue #3](https://github.com/Xalcker/simpsons-arcade-recomp/issues/3). Explicado en [`SIMPSONS-DIVERGENCIA.md`](SIMPSONS-DIVERGENCIA.md): la IRQ se acepta por instrucción en el intérprete y por bloque en el recompilado.

## Referencias actuales de Sunset

El 21 de diciembre de 2026 Sunset entró al repo (`juegos/ssriders/`) y sus scripts de MAME pasaron de `tools/mame/` a `juegos/ssriders/mame/`. Se compiló el `main` de entonces (`e3d0c8d`) antes de moverlo y el código movido después: los volcados del intérprete y del recompilado, los dos WAV y las capturas salen **idénticos byte a byte** (46 archivos), y las dos huellas de abajo se reprodujeron. Las pruebas en C que corre `ctest` ahora son 11: la del YM2151 vive en `nucleos/ym2151`.

Fijadas el 20 de diciembre de 2026 con `main` de Sunset en `72e6216`, las ROM del set `ssriders` (11 archivos, tamaño y CRC comprobados contra `mame -listxml`), compilado con `cmake -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release` y MAME 0.289.

- **Pruebas:** `ctest` 12 de 12, incluidas las que usan las ROM (`recomp_diff`, `video_roms`, `sets_roms` y `estado_roms`). El código recompilado corre sin interpretar ninguna instrucción de la ROM (100,0 % nativo en 9000 cuadros).
- **Volcado por cuadro** (6000 entradas, 6256 fotogramas en los dos; `oraculo.py huella`): MAME `1c3ddcc2f44f8cbd59449aaa001a5eeab0d522fbc8b794feb45b7455d35f0397` (`tools/mame/volcado_cuadros.lua` con `MAME_IRQS=6000`); `ssrun --recomp --frames 9000 --dump-frames ARCHIVO --dump-samples 6000`: `ebf76d1c3a40d10ebfec73d0c1e09f88499af0fd7c3c39817d04dfd33d6b8e77`.
- **Contra MAME** (`oraculo.py comparar`), igual que lo anotado antes: `spr`, `pal` y `ram_alta_sin_pila` iguales en los 6000 cuadros; `ram_baja_sin_pila` distinta en 2 (desde el 840); `zram` en 138 (2,3 %, desde el cuadro 2); `ram` (con las pilas) en 5109. Las escrituras del Z80 al YM2151 (167 430) y al K053260 (111 993) y las del 68000 al latch (180) tienen el mismo orden; 28 y 21 de las del Z80 caen en otro cuadro.
- **Audio** (`-wavwrite` contra `ssrun --wav`, comparados con `tools/inventario/audio_cmp.c`): RMS 1,016 veces el de MAME, nivel por segundo con correlación 1,000, envolvente de 10 ms 0,998, bandas de 0,0 a +0,7 dB.

## Decisiones (fase 0)

Tomadas el 13 de diciembre de 2026:

1. **Repo:** un monorepo privado (`Xalcker/arcade-recomp`, ya en GitHub como repo privado). Núcleos, launcher y juegos son carpetas del mismo repo. Simpsons y Sunset siguen en sus repos hasta la fase 3. *El 21 de diciembre de 2026 Sunset entró al monorepo con su historial (`git subtree`); Simpsons sigue en el suyo.*
2. **Nombre:** `arcade-recomp`.
3. **Licencia:** MIT. Nada de lo medido necesita código de SF2Recomp, así que no hace falta GPL. El código de terceros conserva su aviso (ymfm BSD-3-Clause, el port del K053260 de MAME BSD-3-Clause, Musashi MIT).
4. **MAME:** dependencia de desarrollo, versión 0.289 fija, con los scripts en el repo y MAME fuera del repo. No se copia su código.

5. **Versión del K053260** que entra en el núcleo: la de Sunset. Decidida el 20 de diciembre de 2026 leyendo `k053260.cpp` de MAME 0.289 (ver [`INVENTARIO.md`](INVENTARIO.md)): coincide en todo lo comparado, y la de Simpsons se aparta en el pan, la posición inicial del ADPCM, apagar la tecla y el reinicio. Falta parametrizar el tamaño de la ROM.

## Medición de núcleos

| Núcleo | Candidato | Licencia | Resultado | Estado |
|---|---|---|---|---|
| Z80 | `retrorecomp/shared` (igual que Sunset) | MIT | Medición del 13 de diciembre (20 semillas × 200 000 instrucciones): iguales salvo R. Medición del 14 de diciembre, por instrucción y con todas las clases ([`INVENTARIO.md`](INVENTARIO.md)): 1067 de 1786 clases idénticas; el resto difiere en R, orden de escrituras, X/Y, HALT, E/S por bloques y los ciclos de `LD (IX+d),n`. En lo que ejecutan los juegos, solo importan esos ciclos. Medición del 19 de diciembre con las SingleStepTests del Z80 (1 604 000 pruebas, el chip como referencia): **el núcleo común pasa el 99,81 %** (solo falla el orden de las escrituras de `EX (SP),HL`, y el estado final es correcto) y **el de Simpsons, el 69,31 %** | Listo; queda decidir qué hacer con el Z80 recompilado de Simpsons |
| 68000 | retrorecomp (`shared/`, la copia de Sunset) o Musashi (referencia) | MIT | Bucle y mezcla de registros: mismo estado final. Musashi ≈ 2,7× más rápido en intérprete. **SingleStepTests (19 de diciembre): 1 000 058 de 1 000 058 en el intérprete y en el camino del código generado**; con la secuencia de accesos al bus, 78,21 % (lo documenta retrorecomp) | Listo; **ya está en [`nucleos/m68k/`](../nucleos/m68k/PROCEDENCIA.md)** (20 de diciembre de 2026): idéntico a `shared/` salvo el guardia de 7 líneas de `M68K_INL` en `m68k_ops.h`, anotado como parche; **Sunset ya lo usa** ([Sunset #9](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/9)) |
| YM2151 | Port de ymfm (`opm.c`) | BSD-3-Clause | Bit a bit igual a ymfm en 300 000 muestras y 3 semillas | Listo; integrado en Simpsons (PR #8); **ya está en [`nucleos/ym2151/`](../nucleos/ym2151/PROCEDENCIA.md)** (copia con procedencia del de Sunset, 20 de diciembre de 2026; lo usa TMNT2 desde G5) |
| K053260 | La copia de Sunset (port de `k053260.cpp` de MAME) | BSD-3-Clause (Ernesto Corvi, Alex W. Jackson), comprobada contra el encabezado de MAME 0.289 | Simpsons y Sunset divergen con las mismas escrituras. **Causa identificada** (14 de diciembre, [`INVENTARIO.md`](INVENTARIO.md)): el pan (tabla de 7 bits contra multiplicadores de 16) y la posición inicial del ADPCM; con esos dos cambios las dos copias son idénticas. **Decidido el 20 de diciembre** leyendo el código de MAME: la de Sunset coincide y la de Simpsons falla en esos dos puntos, en apagar la tecla y en el reinicio | Decidido. La copia de Simpsons está corregida en [Simpsons #12](https://github.com/Xalcker/simpsons-arcade-recomp/pull/12) (el audio de 71 s contra MAME no cambia de nivel: la corrección desplaza las voces ADPCM una muestra); falta el tamaño de ROM como parámetro |

El 68000 es de Sunset, no de Simpsons: la CPU principal de Simpsons es el Konami 053248.

## Fases

| Fase | Qué hace | Terminado cuando |
|---|---|---|
| 0. Decisiones | Nombre, repo, licencia y si MAME es dependencia de desarrollo | Decididas por ti |
| 1. Oráculo | Cerrar o acotar [#1](https://github.com/Xalcker/simpsons-arcade-recomp/issues/1)–[#3](https://github.com/Xalcker/simpsons-arcade-recomp/issues/3) y unificar el formato de volcado en Simpsons y Sunset | Mismo formato en ambos; divergencia de Simpsons explicada. **Hecha** (13 de diciembre de 2026): formato en [`ORACULO.md`](ORACULO.md), comparador en `tools/oraculo/`, explicación en [`SIMPSONS-DIVERGENCIA.md`](SIMPSONS-DIVERGENCIA.md). Fusionada el 13 de diciembre de 2026 en `arcade-recomp`, Simpsons y Sunset. De los issues #1–#3 de Simpsons, el #2 está cerrado (Simpsons #11) y el #1 y el #3 están explicados y siguen abiertos en GitHub |
| 2. Inventario | Comparar las copias de Z80, 68000, YM2151 y K053260 | Tabla de diferencias y licencias. **Hecha** (14 de diciembre de 2026; SingleStepTests del Z80 y del 68000 y comparación con `retrorecomp/shared` el 19 de diciembre; K053260 decidido el 20 de diciembre): [`INVENTARIO.md`](INVENTARIO.md) y los arneses de `tools/inventario/` |
| 3. Núcleos | Z80 primero, luego 68000 y luego chips | Ambos juegos compilan con el núcleo compartido y pasan sus pruebas. **Empezada** (20 de diciembre de 2026): el K053260 común ya está en [`nucleos/k053260/`](../nucleos/k053260/PROCEDENCIA.md), idéntico a las copias de los dos juegos en las pruebas de equivalencia. **Sunset ya lo usa** ([Sunset #7](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/7): copia sin cambios en su repo, con el volcado y el audio idénticos a los de antes) y **Simpsons también** ([Simpsons #14](https://github.com/Xalcker/simpsons-arcade-recomp/pull/14): un adaptador sobre el núcleo que conserva su API; el volcado por cuadro, el vídeo y el audio salen idénticos, y el estado guardado cambia). Con eso, para el K053260 se cumple el criterio de la fase: los dos juegos compilan con el núcleo compartido y pasan sus pruebas. **El Z80 común** ya está en [`nucleos/z80/`](../nucleos/z80/PROCEDENCIA.md) (copia sin cambios de `retrorecomp/shared`, la misma que usa Sunset; 1 601 000 de las 1 604 000 SingleStepTests, y solo falla el orden de las escrituras de `EX (SP),HL`). **Los dos juegos ya lo usan** (20 de diciembre de 2026): Sunset movió su copia idéntica a `src/nucleos/z80/` ([Sunset #8](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/8)), y Simpsons lo adoptó quitando su Z80 propio y el recompilador de Z80, así que el Z80 corre interpretado en los dos ([Simpsons #15](https://github.com/Xalcker/simpsons-arcade-recomp/pull/15); sin coste medible en velocidad). Con eso, para el K053260 y el Z80 se cumple el criterio de la fase: los dos juegos compilan con el núcleo compartido y pasan sus pruebas. **El 68000 común** ya está en [`nucleos/m68k/`](../nucleos/m68k/PROCEDENCIA.md) (20 de diciembre de 2026): los siete archivos del 68000 de Sunset (idénticos a `retrorecomp/shared`, salvo el guardia de `M68K_INL` de `m68k_ops.h`, anotado como parche) y el arnés de las SingleStepTests; 1 000 058 de 1 000 058 en el intérprete y en el camino del código generado, y 103 comprobaciones propias sin ROM. **Sunset ya lo usa** ([Sunset #9](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/9)): movió su copia, idéntica, de `src/cpu/m68k/` a `src/nucleos/m68k/`, con `ctest` en 12 de 12 y el volcado por cuadro y el audio de `ssrun` idénticos byte a byte a los de antes; Simpsons no usa el 68000. Faltan los demás chips |
| 4. Descriptor | Pasar el mapa de memoria de C a descriptor | Los mismos hashes antes y después del cambio |
| 5. Launcher único | Un solo launcher con registro de paquetes | Simpsons y Sunset se abren desde el mismo launcher |
| 6. Agentes | Pipeline de alta, probado con TMNT como tercer juego | TMNT llega a «aceptado» sin cambios manuales en el recompilador. Borrador hecho (14 de diciembre de 2026): el flujo está en [`ALTA-JUEGO.md`](ALTA-JUEGO.md) y las herramientas en `tools/alta/`. **Probado en G0 con TMNT2** (20 de diciembre de 2026): [`juegos/tmnt2/`](../juegos/tmnt2/ficha.md) tiene la ficha del padre y de los 6 clones, con las 91 ROM comprobadas contra MAME 0.289. **G1 hecha** (mismo día, [#25](https://github.com/Xalcker/arcade-recomp/pull/25)): el cargador de los 7 sets, la placa y el bus del 68000 de TMNT2 en `juegos/tmnt2/src/`, sobre `nucleos/m68k` y `nucleos/sha1` sin copiarlos; la ROM del 68000 es, byte a byte, la que ve MAME en los 7 sets y la CPU pasa 1 000 058 de 1 000 058 SingleStepTests con la cabecera de su placa. **G2 acotada** (mismo día, [#26](https://github.com/Xalcker/arcade-recomp/pull/26)): el intérprete arranca los 7 sets (E/S, monedas, EEPROM —`nucleos/er5911`—, watchdog e IRQ de nivel 4) y su volcado del oráculo es idéntico al de MAME en la paleta y en la RAM sin el contexto de la IRQ, en todos los cuadros comparados (600 por set y 1500 en `tmnt2`), igual que lo que el juego escribe a la EEPROM, las monedas y el K053260 y los intervalos entre toques al watchdog; la diferencia que queda es el punto del bucle de espera en que atiende la IRQ el 68000 (explicada en la ficha); **G3 hecha** (mismo día, [#27](https://github.com/Xalcker/arcade-recomp/pull/27)): `juegos/tmnt2/tools/tmnt2recomp.c` (port de `ssrecomp`) genera 34 077 instrucciones en 154 funciones del set padre; con otras semillas de entrada el código recompilado ejecuta 0 instrucciones con el intérprete (hasta 20 000 cuadros), `tmnt2run --mode validate` no ve diferencias y el volcado del oráculo es idéntico byte a byte al del intérprete, con la misma regla para aceptar la IRQ; el código generado no se versiona y vale para un solo set; **G4 acotada** (mismo día, [#28](https://github.com/Xalcker/arcade-recomp/pull/28)): el vídeo de TMNT2 (`tmnt2_video.c`, un port del de Sunset Riders) y la protección 053990 (`tmnt2_prot.c`) dan capturas de MAME idénticas píxel a píxel (60 de la entrada de la ficha, 40 de una entrada al azar en la partida, 36 combinaciones forzadas de sombra y atenuación y las de los 6 clones) y la RAM de sprites coincide con la de MAME en 1500 cuadros; la excepción es la autoprueba del arranque (8 de los 300 primeros fotogramas, causa sin encontrar); `oraculo.py imagenes` compara capturas sin Pillow; **G5 acotada** (mismo día, [#29](https://github.com/Xalcker/arcade-recomp/pull/29)): el sonido de TMNT2 (`tmnt2_sonido.c`, el modelo de Sunset Riders con lo de este arcade, sobre el nuevo `nucleos/ym2151`, el Z80 y el K053260 comunes) da, en los 7 sets (600 cuadros cada uno), la RAM del Z80 y las escrituras del Z80 a los chips idénticas a MAME con el mismo cuadro y el audio a 1,002-1,003 veces el nivel de MAME con correlación 1,000; en 6000 cuadros de `tmnt2`, las escrituras al YM2151 (218 404) son las de MAME en orden y valor y las del K053260 (265 210) también salvo una que MAME hace de más, la RAM del Z80 difiere en 110 cuadros (un byte cada vez) y el audio sale a 1,015 con correlación 0,997 (causa sin encontrar); **G6 hecha** (21 de diciembre de 2026, [#30](https://github.com/Xalcker/arcade-recomp/pull/30)): con `tmnt2run --avanzar` (la misma entrada en MAME) los 7 sets terminan el nivel 1 con uno y con todos sus jugadores, la RAM de sprites, la paleta, la RAM sin contexto y lo que el 68000 escribe son idénticos a MAME en 6000 cuadros por set y en 30 000 de `tmnt2`, no hay reinicios del watchdog y el audio de la partida larga sale a 1,009 veces el de MAME; el recompilado de los 7 sets corre la partida con 0 instrucciones interpretadas (las tablas del despachador más la traza de una partida); apareció y se corrigió que el Z80 se quedaba dormido a los 80 s; **G7 acotada** (21 de diciembre de 2026, [#31](https://github.com/Xalcker/arcade-recomp/pull/31)): ventana para jugar en Windows (`tmnt2play`), guardado de estado (cargar da lo mismo que seguir), CI verde en Linux y Windows y [README del juego](../juegos/tmnt2/README.md); la entrada en el launcher queda para la fase 5 |
| 7. Baja | Quitar un juego sin tocar los núcleos | Quitar un paquete no rompe los demás |

## Estado (20 de diciembre de 2026)

*Actualización del 21 de diciembre de 2026: Sunset entró al repo (`juegos/ssriders/`, con su historial y sin copias de los núcleos). Lo que este apartado dice de «los dos juegos siguen en sus repos» ya vale solo para Simpsons.*

Hoy el monorepo tiene documentos, herramientas y tres núcleos: el K053260 común (`nucleos/k053260/`, copia con procedencia del port de Sunset), el Z80 común (`nucleos/z80/`, copia con procedencia de `retrorecomp/shared`) y el 68000 común (`nucleos/m68k/`, copia con procedencia de `retrorecomp/shared` con un parche anotado); ningún otro código de Simpsons ni de Sunset ha entrado. Es lo previsto: los dos juegos siguen en sus repos; Sunset y Simpsons ya usan el K053260 común (una copia en `src/nucleos/k053260/` de cada repo), y los dos usan también el Z80 común (una copia en `src/nucleos/z80/` de cada repo); Sunset usa también el 68000 común (una copia en `src/nucleos/m68k/` de su repo). Además hay un cuarto módulo pequeño, el SHA-1 (`nucleos/sha1/`, copia sin cambios de `retrorecomp/shared`), y el primer juego que vive en este repo: TMNT2 (`juegos/tmnt2/`, compuertas G0, G1, G3 y G6 hechas y G2, G4, G5 y G7 acotadas), que usa `nucleos/` directamente. A los núcleos se suma la EEPROM ER5911 (`nucleos/er5911/`, copia sin cambios de la de Sunset) y, desde G5 de TMNT2 (20 de diciembre de 2026), el YM2151 (`nucleos/ym2151/`, copia con procedencia del port de ymfm de Sunset, que por ahora solo usa TMNT2).

### Hecho

- **Fases 0 y 1.** Formato v1 del oráculo, comparador único (`tools/oraculo/`, 29 pruebas) y explicación de la divergencia de Simpsons. Todo fusionado en los tres repos y sin PR abiertos.
- **Sunset más cerca de MAME** (PR #1 a #5 de `sunsetriders-arcade-recomp`): dos regiones de RAM sin las pilas, entrada de prueba de `ssrun` con los mismos seis bits de P1 que MAME, vblank en múltiplos del periodo y sin deriva, timers del YM2151 sin truncar y la RAM del Z80 tomada en el instante del vblank (regla en [`ORACULO.md`](ORACULO.md)). En 6000 cuadros contra MAME: `spr`, `pal` y `ram_alta_sin_pila` iguales, `ram_baja_sin_pila` distinta en 2 cuadros, `zram` en 138 (2,3 %), y las escrituras del Z80 al YM2151 y al K053260 coinciden en orden (28 y 21 eventos caen en otro cuadro). Los 12 `ctest` pasan.
- **Fase 2, inventario** ([`INVENTARIO.md`](INVENTARIO.md), `tools/inventario/`, 30 pruebas): Z80, 68000, YM2151, K053260, EEPROM, cargador, vídeo y estado guardado de los dos juegos, con licencias. Hallazgos principales: el Z80 de Simpsons difiere del común sobre todo en detalles que los juegos no ejecutan, y con las SingleStepTests el común es el que tiene razón (99,81 % contra 69,31 %); el 68000 de Sunset pasa el 100 % de las SingleStepTests; las copias de Z80 y 68000 de Sunset son idénticas a `retrorecomp/shared` salvo un guardia en `m68k_ops.h`; la síntesis del YM2151 es idéntica; la causa de que las dos copias del K053260 diverjan es el pan y la posición inicial del ADPCM, y la de Sunset es la que coincide con `k053260.cpp` de MAME; y el Z80 de Simpsons no sigue a MAME desde el arranque mientras el de Sunset sí.
- **Flujo de alta v0** ([`ALTA-JUEGO.md`](ALTA-JUEGO.md), el skill `alta-juego` y `tools/alta/`, 35 pruebas): ficha desde `mame -listxml`, validador de la carpeta de un juego y compuertas G0 a G7. Probado con las fichas reales de Simpsons y Sunset en una carpeta temporal, no con un juego nuevo.

### Falta, en orden

1. **Pendientes que bloqueaban copiar código** (resueltos y fusionados el 14 de diciembre de 2026):
   - Simpsons no tenía `LICENSE`: [Simpsons #10](https://github.com/Xalcker/simpsons-arcade-recomp/pull/10) le dio MIT.
   - Avisos BSD-3-Clause completos en `ss_opm.c`, `ss_k053260.c` y `ss_k053260.h` de Sunset: [Sunset #6](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/6). El K053260 (port de `k053260.cpp` de MAME) se acepta con su aviso en vez de rehacerlo, igual que ymfm; es reversible y es una excepción a «no copiar código de MAME». Los titulares salían del encabezado que ya traía el archivo; el 20 de diciembre de 2026 se compararon con `k053260.cpp` de MAME 0.289 y coinciden (`license:BSD-3-Clause`, Ernesto Corvi y Alex W. Jackson), así que no hay que rehacerlo.
   - Issues de Simpsons: el #2 (con Simpsons #11), el #4 (estado inicial verificado) y el #5 (lo cubre el formato v1) están cerrados; el #1 y el #3 siguen abiertos porque dependen de la decisión del punto 2; el #7 (probar en una máquina limpia) no está hecho.
2. **Referencias de Simpsons** (ver [`SIMPSONS-DIVERGENCIA.md`](SIMPSONS-DIVERGENCIA.md)): [Simpsons #11](https://github.com/Xalcker/simpsons-arcade-recomp/pull/11) (fusionado) aplicó el ciclo extra del `TST` extendido y la fase del vblank; contra MAME, las IRQ caen a 57 ciclos como máximo en 3600 IRQ y las huellas cambian (ver «Referencias actuales de Simpsons», ya fijadas de nuevo el 20 de diciembre). Queda la decisión del issue #3: si el código recompilado acepta la IRQ por instrucción, como MAME y el intérprete, o por bloque; si cambia, las huellas se vuelven a fijar.
3. **Fase 2, inventario:** hecha ([`INVENTARIO.md`](INVENTARIO.md); los arneses ya están en `tools/inventario/`). La validación amplia del 68000 y del Z80 y la comparación con `retrorecomp/shared` se hicieron el 19 de diciembre sin descargar nada (las SingleStepTests y `retrorecomp` ya estaban en el clon local). El K053260 se decidió el 20 de diciembre leyendo `k053260.cpp` y `k053260.h` de MAME 0.289 (etiqueta `mame0289` de `mamedev/mame`, solo lectura, fuera del repo): la copia de Sunset coincide con MAME. Con las ROM de Simpsons ya en el equipo (20 de diciembre) se corrigió su copia ([Simpsons #12](https://github.com/Xalcker/simpsons-arcade-recomp/pull/12)) y se midió el audio de 71 s contra MAME: la corrección no cambia el nivel, y la diferencia de 1,7 veces contra MAME era la mezcla de los dos chips (una ganancia casi uniforme, de 4,2 a 4,9 dB en todas las bandas): leyendo `simpsons.cpp` de MAME (con permiso, solo lectura) se vio que el YM2151 va a 0,5 con solo su salida izquierda conectada y el K053260 a 0,5, y con esas rutas el nivel pasa a 1,03 veces el de MAME ([Simpsons #13](https://github.com/Xalcker/simpsons-arcade-recomp/pull/13)). La mezcla de Sunset (YM2151 a 1,0 y K053260 a 0,70 por lado) coincide con `ssriders_state::ssriders` de `tmnt2.cpp` (Sunset Riders no tiene archivo propio en MAME 0.289), así que no cambia, y con las ROM de Sunset el audio de 105,70 s sale a 1,016 veces el RMS de MAME, con correlación por segundo de 1,000. La mezcla de TMNT (la familia de `tmnt2_state`, que deriva de `ssriders_state`, el tercer juego de la fase 6) es la de `tmnt2_state::tmnt2`: YM2151 a 1,0 y K053260 a 0,75 por lado, igual que Sunset salvo el 0,75 contra 0,70; su configuración también difiere de la de Sunset en el área visible de la pantalla y en un ciclo de espera del Z80 que MAME no emula. Las rutas de mezcla son datos de cada juego y pasan al descriptor. Las huellas de estado y de audio de Simpsons (`--hash-frames`) se fijaron de nuevo el mismo día (ver «Referencias actuales de Simpsons»); los volcados de cuadros del oráculo no cambian con esos dos PR.
4. **Fase 3, cómo entra cada juego:** `nucleos/` existe desde el 20 de diciembre de 2026, con el K053260 común: se trajo como **copia con procedencia** (un archivo `PROCEDENCIA.md` con el commit y los blobs de origen, la licencia y los cambios; una prueba que comprueba que el aviso BSD-3-Clause sigue completo y que el origen existe), por ser dos archivos de C que no se van a seguir editando en Sunset. `juegos/` sigue sin existir. Para los juegos falta decidir si entran con su historial (por ejemplo con `git subtree`) o copiados sin él. El Z80 es el segundo núcleo (20 de diciembre de 2026): se trajo igual, como **copia sin cambios con procedencia**, porque es el mismo que usa Sunset, idéntico a `retrorecomp/shared` (que tiene el origen y la licencia MIT del mismo titular), y pasa el 99,81 % de las SingleStepTests; la procedencia se comprueba por el blob de git de cada archivo (`test_z80.py`). **Lo que se decidió con el recompilador de Z80** (el punto abierto de la fase): los dos juegos corren el Z80 solo interpretado. Simpsons perdió su recompilador de Z80 (`zrecomp.cpp`, `zruntime.c`, sus modos de descubrimiento y de validación del Z80 y las entradas `Z:` de la cobertura) sin coste medible (4208 fotogramas en 9,9 s contra 9,8 s: el Z80 son 23,3 millones de instrucciones, y lo que pesa es la CPU principal), y quedan fuera el recompilador y el desensamblador de Z80 de retrorecomp. **El 68000** es el tercer núcleo (20 de diciembre de 2026) y entra igual, como copia con procedencia de `shared/` (siete archivos más el arnés de las SingleStepTests), **con una diferencia con el Z80:** `m68k_ops.h` lleva el guardia de `M68K_INL` que Sunset añadió para el código de `ssrecomp`, y retrorecomp no lo tiene. Se mantiene como **parche anotado** en `PROCEDENCIA.md` y comprobado (`test_m68k.py` quita esas siete líneas y exige el blob de retrorecomp), porque subirlo a retrorecomp es un PR aparte, que no se hizo. `git subtree` queda descartado para los núcleos mientras la copia con procedencia baste, y un comprobador de procedencia general (que recorra todo `nucleos/` contra su origen) sigue sin existir: hoy cada núcleo comprueba la suya.
5. **Fases 4 a 7:** descriptor, launcher único (Windows y macOS), alta probada con un juego de hardware distinto y baja. Sin empezar.

## Riesgos

- Compartir el núcleo de CPU ahorra solo una parte. Hasta ahora, el trabajo grande de Simpsons y Sunset ha sido vídeo, protecciones y tablas de saltos.
- MAME solo sirve como dato y referencia. No se copia su código, como ya quedó en el plan de Sunset.
- Versiones fijadas: cada juego debe apuntar a un commit o tag de la librería. Si no, un cambio en la librería puede romper juegos que ya funcionan.

## Hallazgos de la revisión (13 de diciembre de 2026)

Salen de leer el código de los tres proyectos. No cambian las fases, pero sí lo que hay que decidir y comprobar en cada una.

### 1. Compartir por repos separados tiene costo medido (fase 0)

El `docs/PLAN-ORDEN.md` de retrorecomp midió lo que costó compartir `shared/` por submódulo entre cinco repos:

- 99 fusiones en 6 días movieron el submódulo, y el 84 % traía código en el mismo PR.
- 26 cambios lógicos tocaron 2 o más repos, con 4,4 PR de media cada uno.
- 36 PR (38 %) necesitaron un commit extra para volver a fijar el submódulo.

Por eso pasaron a monorepo. Tu riesgo de «versiones fijadas» es real. La decisión de la fase 0 es monorepo o repos separados con tag fijo, y la segunda opción choca con la convención `<juego>-<plataforma>-recomp`. Matiz: en retrorecomp `shared/` cambiaba mucho; unos núcleos estables (Z80, 68000, ymfm) cambiarían menos.

### 2. El launcher actual no sirve de base tal cual (fase 5)

- `src/app/launcher_win32.c` (1051 líneas) es una ventana Win32 de un solo juego. Su `Config` lleva las acciones, los mods y el `game_set` de Simpsons. La ventana solo se construye en Windows: el único backend de plataforma es `platform_win32.c`.
- Sunset no tiene launcher.
- Alternas entre Windows y macOS, así que el launcher único debe correr en ambos.
- Retrorecomp ya tiene uno: `retrorecomp_gui.py` (GUI web local, solo biblioteca estándar de Python) con `shared/sistemas.json` como registro. Detecta el sistema por la cabecera de la ROM, y los arcades no la tienen. Habría que detectar por nombre y CRC del set de MAME, como ya hace `romsets.def` en Simpsons.
- Un descriptor por juego necesitaría: id, sets de MAME con nombre y CRC (padre y clones), CPU y chips, receta de compilación, y opciones (jugadores, mods).
- Para quien solo quiere jugar: LLVM-MinGW ocupa unos 943 MB descomprimido. Debe instalarse una sola vez y compartirse entre juegos.
- La baja (fase 7) exige que cada paquete deje sus salidas en una carpeta propia, sin archivos versionados ni ROMs.

### 3. Los oráculos de la fase 1 son incompatibles

*Resuelto en la fase 1: ambos juegos emiten el formato v1 de [`ORACULO.md`](ORACULO.md) y los compara `tools/oraculo/oraculo.py`. La tabla describe el estado anterior.*

| | Simpsons | Sunset |
|---|---|---|
| Script de MAME | `tools/mame_frames.lua` | `tools/mame/volcado_cuadros.lua` |
| Qué es un cuadro | Cada entrada a la IRQ de la CPU principal | El cuadro de MAME en curso |
| Hash | FNV-1a de 32 bits de la RAM de trabajo y la del Z80 | Suma Fletcher de 32 bits de RAM, sprites, paleta y Z80 |
| Salida | Líneas `H`, `W` e `I` | `resumen.csv` y `sonido.log` |
| Comparador | `tools/comparar_cuadros.ps1` | `comparar.py` y `comparar_audio.py` |

- Solo Sunset compara audio: `comparar_audio.py` remuestrea a 48 kHz y compara nivel, correlación y espectro. Serviría para cerrar el hueco de audio del PR #8.
- En `Documents\mame-ref` hay un `ref3000.wav` (48 kHz estéreo, unos 50 s, del 12 de diciembre). Es de **Sunset Riders**: contra la grabación actual del recompilador, `oraculo.py audio` da correlación mediana 0,963 y relación de niveles 1,013, las cifras del plan de Sunset.

### 4. El inventario de la fase 2 está incompleto

La fase solo nombra Z80, 68000, YM2151 y K053260. Hay que agregar lo que ambos juegos comparten:

- K052109 (tiles) y K053251 (prioridad).
- Sprites: K053246/K053247 en Simpsons, K053244/K053245 en Sunset (en MAME es el mismo dispositivo).
- EEPROM ER5911 (`eeprom.c` en Simpsons, `eeprom_er5911.c` en Sunset).
- Cargador y verificador de sets (CRC32 en Simpsons; Sunset trae `sha1.c` en `src/common`).
- Guardado de estado y rebobinado. *Corrección del 14 de diciembre: el guardado también existe en Sunset (`ss_estado.c`); el rebobinado es solo de Simpsons.*

En Simpsons cada chip de vídeo tiene su archivo; en Sunset no hay archivos por chip de vídeo. Tus propios riesgos dicen que el trabajo grande fue vídeo y protecciones, así que esta parte pesa más que las CPU.

### 5. TMNT como tercer juego es una prueba débil (fase 6)

En MAME, `tmnt2_state` deriva de `ssriders_state`, así que TMNT es de la misma familia que Sunset (protección 053990, ROM de 1 MB). «Sin cambios manuales en el recompilador» sería fácil de cumplir. Un juego de hardware distinto probaría mejor que el pipeline es general.

### Contradicciones y pendientes abiertos

- La cabecera de `ss_k053260.h` de Sunset dice que es un port de `k053260.cpp` de MAME, y el plan de Sunset prohíbe copiar código de MAME. Se aceptó como excepción con su aviso BSD-3-Clause, y el 20 de diciembre se comprobó que el aviso coincide con el encabezado de MAME.
- `ss_opm.c` de Sunset no tiene el aviso completo de BSD-3-Clause (la copia de Simpsons, `opm.c`, sí).
- El plan de Sunset dice que MAME no está instalado; ya está en `Documents\mame-ref` (0.289).
- El riesgo del YM2151 del plan de Sunset («probar su precisión») quedó resuelto con el PR #8.
- Las huellas de referencia de Simpsons se fijaron de nuevo el 20 de diciembre de 2026 (ver «Referencias actuales de Simpsons»); se vuelven a fijar si cambia la aceptación de la IRQ (issue #3) o el audio.
- Prueba en máquina limpia sin terminar: [issue #7](https://github.com/Xalcker/simpsons-arcade-recomp/issues/7).

### Estado de las recomendaciones de la revisión

- **Repos, licencia y MAME:** aceptadas el 13 de diciembre de 2026 (ver «Decisiones»).
- **K053260:** decidida el 20 de diciembre de 2026: la copia de Sunset, que coincide con `k053260.cpp` de MAME 0.289.
- **Launcher:** propuesta sin decidir. Basarlo en la GUI web de retrorecomp con un descriptor por juego, en vez de ampliar el Win32 de Simpsons. Se decide en la fase 5. TMNT2 cerró su G7 (21 de diciembre de 2026) con una ventana propia (`tmnt2play`, solo Windows) y sin launcher.

## Pendientes fuera del plan

- Los arneses de medición estaban en `scratchpad\bench`, que se borró. Los del Z80 y del K053260 se rehicieron y están en `tools/inventario/`; los del YM2151 contra ymfm (necesita las fuentes de ymfm) y del 68000 contra Musashi no se han recuperado.
- Simpsons no tiene LICENSE. Hay que darle la misma que al monorepo (MIT) antes de copiar su código.
- Simpsons no modela el bit de ocupado del YM2151; Sunset sí.
- Sunset: el residuo de `zram` (138 de 6000 cuadros) tiene una hipótesis sin probar (la hora de cada escritura del Z80 se toma al empezar la instrucción y MAME usa el ciclo exacto del bus), y corregirlo exige tiempos de bus dentro de la instrucción en el núcleo del Z80. El bit de vblank del puerto de la EEPROM dura 24 líneas y en MAME 40. El audio de Sunset no se ha vuelto a comparar con `oraculo.py audio` tras los cambios de tiempo, y no se probaron los 13 sets con `--juego`.
- Simpsons: no se ha comprobado si la regla de la RAM del Z80 en el vblank (ver `ORACULO.md`) también aplica a su `zram`, que tiene diferencias periódicas sin explicar.
- El audio de Simpsons con el YM2151 nuevo no está comparado con MAME.
