# Inventario de núcleos (fase 2)

Mediciones del 14 de diciembre de 2026, sobre `main` de [`simpsons-arcade-recomp`](https://github.com/Xalcker/simpsons-arcade-recomp) (5937d0a) y de
[`sunsetriders-arcade-recomp`](https://github.com/Xalcker/sunsetriders-arcade-recomp) (72e6216), con MAME 0.289. Compara, para cada pieza que
los dos juegos comparten o podrían compartir, qué copias hay, en qué se diferencian y con qué licencia entra cada una. Los arneses que
sacaron las cifras están en [`tools/inventario/`](../tools/inventario/) y se corren con las rutas de los dos repos (ver «Cómo reproducirlo»).

## Resumen

| Pieza | Copias | Diferencia | Decisión que sale de aquí |
|---|---|---|---|
| Z80 | Simpsons (propia) y Sunset (núcleo común de `retrorecomp/shared`) | 1067 de 1786 clases de instrucción idénticas; el resto difiere en R, orden de escrituras, bits 3 y 5 de F, HALT, E/S por bloques y los ciclos de `LD (IX+d),n` y de las cadenas de prefijos | El común. Cambia en Simpsons los 3 T de `LD (IX+d),n`; hay que decidir qué pasa con su Z80 recompilado |
| 68000 | Solo Sunset (copia sin cambios de `retrorecomp/shared`) | No hay con qué comparar; sin validación amplia | Falta permiso para descargar las SingleStepTests |
| Konami 053248 | Solo Simpsons (propia) | — | Se queda en el juego hasta que haya un segundo juego con esa CPU |
| YM2151, síntesis | Simpsons y Sunset (ports de ymfm, BSD-3-Clause) | 22 líneas, sin efecto en el sonido | Una sola copia |
| YM2151, temporizadores y estado | Simpsons (por muestras, sin bit de ocupado) y Sunset (en ciclos del 68000, con ocupado) | Distinto modelo de tiempo | El de Sunset (ver «Sonido») |
| K053260 | Simpsons (propia) y Sunset (port de MAME) | **Causa identificada:** el pan y la posición inicial del ADPCM; con esos dos cambios son idénticas | Decidir cuál copia MAME (sin resolver) |
| EEPROM ER5911 | Simpsons y Sunset (dos reescrituras) | Decodifican distinto ERAL y WRAL, y solo Sunset tiene RDY y el tiempo de CS | Una sola, la de Sunset más el guardado de Simpsons |
| Cargador de sets | Simpsons (`romsets`, CRC-32) y Sunset (`ss_load`, CRC-32 y SHA-1) | Distinto alcance | Lo sustituye el descriptor de la fase 4 |
| Vídeo | Simpsons (por chip) y Sunset (un solo archivo) | Estructura distinta; el comportamiento no se comparó | Nada compartido por ahora |
| Estado guardado | Simpsons (`savestate`, `rewind`) y Sunset (`ss_estado`) | Los dos copian la estructura entera | Se decide con el descriptor |

## Dónde está cada copia

| Pieza | Simpsons | Sunset |
|---|---|---|
| Z80 | `src/cpu/z80.c` (340 líneas), `z80_ops.h` (288), `z80.h`, `zruntime.c` (232), `zgen.h`; recompilador `tools/recomp/zrecomp.cpp` (630) | `src/cpu/z80/z80.c` (201), `z80_ops.h` (670), `z80.h` (66), `src/machine/z80_host.h` |
| CPU principal | Konami 053248: `src/cpu/konami_cpu.h` (457), `konami_cpu.c`, `konami_isa.c` (446), `kruntime.c` (380); recompilador `tools/recomp/recomp.cpp` (1188) | 68000: `src/cpu/m68k/m68k.c` (400), `m68k_ops.h` (1115), `m68k_recomp.h`, `m68k_dis.c`, `metrica.h`; recompilador `tools/ssrecomp/ssrecomp.c` (855) |
| YM2151 | `src/sound/opm.c` (481), `opm_tablas.h` (163), `opm.h`, `ym2151.c` (78, temporizadores) | `src/machine/ss_opm.c` (465), `ss_opm_tablas.h` (163), `ss_opm.h`; temporizadores y ocupado dentro de `ss_sonido.c` (344) |
| K053260 | `src/sound/k053260.c` (173), `k053260.h` | `src/machine/ss_k053260.c` (173), `ss_k053260.h`; latches y NMI en `ss_sonido.c` |
| EEPROM | `src/machine/eeprom.c` (129), `eeprom.h` | `src/machine/eeprom_er5911.c` (161), `eeprom_er5911.h` |
| Cargador | `src/machine/romsets.c` (175), `romsets.def`, `romsets.h` | `src/machine/ss_load.c` (323), `src/common/sha1.c` |
| Vídeo | `src/video/k052109.c` (240), `k053247.c` (269, sprites y K053251), `video.c` (136) | `src/machine/ss_video.c` (467: K052109, K053244/K053245, K053251, paleta y sombras) |
| Estado guardado | `src/machine/savestate.c` (164), `rewind.c` (310) | `src/machine/ss_estado.c` (117) |
| Pruebas | `tools/cli/modtest.h`; no hay `ctest` | 12 pruebas de `ctest` (`tests/`), incluida `m68ktest` |

## Z80

**Núcleos.** Sunset lleva el núcleo común (`retrorecomp/shared`; la cabecera de `z80_host.h` dice que es una copia sin cambios, y la cabecera
de `z80.c` que se comprueba con las SingleStepTests del Z80): instrucciones y banderas no documentadas (X/Y, MEMPTR, Q, mitades de IX/IY, SLL),
IM 0/1/2, NMI, y la semántica de cada instrucción en `z80_ops.h` para el intérprete y para código generado. Simpsons lleva uno propio, «documentado
más las banderas X/Y comunes», con un recompilador de su programa de sonido (14 825 instrucciones recompiladas) y un modo de validación bloque a
bloque contra el intérprete.

**Medición.** `tools/inventario/z80_diff.py` hace pruebas de una instrucción: estado y memoria aleatorios a partir de una semilla, una instrucción
(llana, CB, ED, DD, FD, DDCB o FDCB) y se compara el estado final, las escrituras y los accesos a puertos. 400 000 pruebas, 1786 clases de instrucción:

- **Idénticas: 264 072 pruebas (66,0 %). Clases sin ninguna diferencia: 1067 de 1786.**
- **Solo R (490 clases):** las instrucciones con prefijo suben R en dos y Simpsons lo hace de otro modo (por ejemplo `ED 5F`, `LD A,R`, da un valor distinto).
- **Orden de las escrituras (63 clases):** `PUSH`, `CALL` y `RST` (y sus versiones con DD/FD) escriben la pila en el orden contrario al del núcleo común, que es el del chip.
- **Bits 3 y 5 de F (153 clases):** `BIT n,(HL)` y `BIT n,(IX+d)` (el núcleo común modela MEMPTR), `SCF` y `CCF`, y varias instrucciones con prefijo.
- **Ciclos (8 clases):** `LD (IX+d),n` y `LD (IY+d),n` cuestan 22 T en Simpsons y 19 en el núcleo común, y las cadenas de prefijos (`DD DD`, `DD FD`, `FD DD`, `FD FD`, `DD ED`, `FD ED`).
- **Semántica (18 clases):** `HALT` (Simpsons deja el PC en la instrucción y el común en la siguiente; con la interrupción acaban igual), `LD A,R`, las cadenas de prefijos y las ocho instrucciones de E/S por bloques (`INI`, `IND`, `OUTI`, `OUTD` y sus versiones con repetición) en banderas y registros.

**Qué ejecutan los juegos de verdad.** Con un contador de instrucciones en cada juego (Simpsons: 5000 fotogramas en el modo `--mode interp`, sin entradas; Sunset: 9000 cuadros de `ssrun --juego3 --seed 5`;
son parches de unas 20 líneas en una copia, no están en este repo; el volcado del contador de Sunset es periódico y sus cuentas pueden quedar algo cortas):

| | Simpsons | Sunset |
|---|---|---|
| Clases de instrucción distintas | 134 | 210 |
| Instrucciones ejecutadas | 27 600 969 | 117 209 409 |
| Con diferencia de «semántica» | `HALT` (5612, 0,02 %), que acaba igual | ninguna |
| Con diferencia de «ciclos» | `DD 36` (4528 veces, 3 T de más cada una: 13 584 T) | `DD 36` (7601 veces, pero el núcleo común lo cuenta bien) |
| Con diferencia solo en X/Y | 4 clases (0,03 %) | 12 clases (36,4 %, casi todo `BIT 1,(HL)`) |
| Con diferencia en el orden de escrituras | 6 clases (4,7 %) | 6 clases (1,4 %) |
| Con diferencia solo en R | 16 clases (0,14 %) | 27 clases (36,5 %) |

Ninguno de los dos juegos ejecuta `LD A,R`, las instrucciones de E/S por bloques ni las cadenas de prefijos, así que no ven esas diferencias.

**Conclusión.** Pasar el sonido de Simpsons al núcleo común cambia, en lo que ejecuta, un solo dato observable: los 3 T de más de `LD (IX+d),n` (que el núcleo común cuenta bien). El orden de las
escrituras de la pila no se nota mientras la pila no esté en memoria con efectos. **No está medido:** el efecto en el sonido de pasar el núcleo, ni la velocidad del Z80 sin su recompilador (Sunset
corre solo interpretado).

**La medición anterior no se sostiene como estaba.** El plan decía «20 semillas × 200 000 instrucciones: iguales, salvo R». Esta, por instrucción y con todas las clases, ve más cosas; las de arriba son
las que se ejecutan o no se ejecutan en los juegos. El arnés viejo no está (estaba en una carpeta temporal): este lo sustituye.

## Sonido: el modelo de tiempo

Aparte de las piezas, **el Z80 de Simpsons no sigue a MAME desde el arranque y el de Sunset sí**. Con las mismas opciones y 3600 cuadros de Simpsons (volcado con las escrituras del Z80 a los chips):

- MAME hace 259 605 escrituras del Z80 a los chips y el recompilador 249 140. En el YM2151 son 248 448 contra 238 314 y 225 128 caen en otra posición; en el K053260 la primera diferencia es el evento 670, del cuadro 0
  (MAME escribe el registro `0F` donde el recompilador escribe el `02`).
- En Sunset, tras los cambios de tiempo ya fusionados, el orden de las 167 430 escrituras al YM2151 y de las 111 993 al K053260 coincide con MAME (28 y 21 caen en otro cuadro).

No se aisló la causa en Simpsons. Candidatos medidos o leídos: no modela el bit de ocupado del YM2151 (Sunset sí), cuenta los temporizadores en muestras (cada una son 64 ciclos del chip) en vez de
en ciclos y con el primer periodo del temporizador B sin el ajuste de `total_clocks`, avanza el Z80 por líneas de vídeo, la cuenta de ciclos de `LD (IX+d),n`, y cómo modela el NMI del K053260 (esto último no se comparó). Ninguno se probó por separado.
El modelo de Sunset (`ss_sonido.c`: el Z80 y los chips al ciclo del 68000, con todo eso) es el candidato a módulo común de sonido.

## YM2151

**Síntesis.** `opm.c` y `ss_opm.c` son el mismo port de ymfm (Aaron Giles, BSD-3-Clause): 22 líneas de diferencia, todas portabilidad (guardas de inclusión, cabecera, y `__builtin_clz` con su sustituto
para MSVC en la copia de Simpsons). Las tablas (`opm_tablas.h` y `ss_opm_tablas.h`) solo se diferencian en la guarda. El plan anota que el port coincide bit a bit con ymfm en 300 000 muestras y 3 semillas; esa comparación necesita las fuentes de ymfm, que no están
en este equipo, y no se repitió.

**Temporizadores y estado** (`ym2151.c` contra `ss_sonido.c`): ver «Sonido». Aquí solo la lista: en Simpsons los temporizadores cuentan muestras y se mueven al generarlas; el periodo del B es `(256 − NB) × 16` muestras sin el ajuste del primer
periodo; no hay bit de ocupado. En Sunset, los dos se cuentan en ciclos del 68000 con la parte fraccionaria arrastrada, el primer periodo del B lleva `(total_clocks + 1) & 15` y el bit 7 del estado es el ocupado durante 64 ciclos del chip.

## K053260

Las dos copias miden lo mismo (173 líneas), pero no son la misma: la de Simpsons es «implementación propia según el modelo de MAME» y la de Sunset un port a C de `k053260.cpp` (BSD-3-Clause, con el aviso puesto en
[Sunset #6](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/6)). **Antes se decía «divergen con las mismas escrituras y la causa no está identificada». Ya está identificada.**
`tools/inventario/k053260_variantes.py` escribe registros al azar en las dos y compara cada muestra; después acerca la de Simpsons a la de Sunset de una diferencia en una:

| Cambio en la copia de Simpsons | PCM (200 escenarios) | ADPCM | Todo |
|---|---|---|---|
| Ninguno | 60 escenarios distintos, diferencia máxima 265 | 49 distintos, máxima **54 790** | 58, máxima 59 437 |
| Pan y mezcla como Sunset | **0 distintos** | 15 distintos, máxima 55 021 | 22, máxima 59 670 |
| + ADPCM empieza en la posición 1 | 0 | **0** | **0** |
| + apagar la tecla pone a cero posición y salida | sin efecto en la salida | — | — |

Son dos diferencias:

1. **El pan.** Simpsons usa una tabla de 7 bits (`127, 116/52, 104/73, 90/90...`) y un desplazamiento de 6; Sunset, multiplicadores de 16 bits (`65536, 59870/26656, 53684/37950, 46341/46341...`) precalculados con el volumen y un desplazamiento de 15.
   Es una diferencia de redondeo de menos del 1 % de la amplitud (en el audio de Simpsons, 13 de RMS sobre 2250).
2. **La posición inicial del ADPCM.** Simpsons empieza en la posición 0 y Sunset en la 1 («el preincremento es intencionado»). Cambia qué nibble suena primero y todo el resto de la muestra: en el audio de Simpsons la diferencia es
   de RMS 873 sobre 2260 (el 39 %), con picos de 25 860.

Otras diferencias que no cambian la salida de las pruebas, o no se miden en ellas: apagar una tecla (Sunset pone a cero posición y salida, Simpsons solo detiene la voz; solo se nota leyendo la ROM por el registro `0x2E`), el reinicio (Sunset conserva el
modo y las teclas, como MAME; Simpsons lo borra todo), el modo (Sunset guarda el byte, Simpsons sus tres bits bajos), la envoltura de direcciones (Sunset a 1 MB; Simpsons a 2 MB con comprobación contra el tamaño de la ROM) y dónde viven los latches con el 68000.

**Cuál copia a MAME: sin resolver.** Simpsons **sí usa ADPCM** (el registro `0x2A` recibe `80` 220 veces, y `60`, `E0`, `20` y `A0` en 3600 cuadros de MAME) y Sunset no (siempre `00`): la copia de Sunset nunca se ejerció con ADPCM en su propio juego, y la de Simpsons
nunca se comparó con el audio de MAME. Comparar el nivel por segundo del audio de MAME con el de Simpsons no discrimina (la correlación es 0,922 con las tres variantes), y el RMS total del recompilador (2250) es 1,7 veces el de MAME (1304), sin explicar.
Para decidir hace falta una de dos cosas, las dos con permiso: leer `k053260.cpp` de MAME (la posición inicial del ADPCM y la tabla de pan) o instalar numpy y scipy para el análisis espectral de `oraculo.py audio`.

## EEPROM ER5911

Mismo chip de 128 × 8 y dos reescrituras. Simpsons (`eeprom.c`): máquina de estados con el bit `dirty` para guardar el archivo y la opción `eeprom_dummy_bit`. Sunset (`eeprom_er5911.c`): sigue la máquina de estados de MAME
(`eepromser.cpp`, BSD-3-Clause, «escrita de nuevo, no copiada»), con RDY, el ciclo de la subida de CS y contadores de uso. **Decodifican distinto los comandos de la operación `00`:** con los dos bits altos de la dirección en `10`, Simpsons hace
WRAL y Sunset ERAL; en `01`, Simpsons borra todo y Sunset lo declara inexistente en el ER5911. Según el modelo de MAME que sigue Sunset, ERAL va en `10` y no hay WRAL, así que la copia de Simpsons parece tener ERAL y WRAL cruzados (no se comprobó con las fuentes de MAME); no se sabe si el juego emite alguno
de los dos. La imagen de fábrica de Simpsons sí coincide con la que guarda MAME (SHA-256 `9806790b…`, ver `SIMPSONS-DIVERGENCIA.md`); la de Sunset se calcula de la ROM (`ss_eeprom_de_fabrica`) y aquí no se comparó. No se probaron con un arnés.
Candidata a pieza común: la de Sunset más el guardado de Simpsons.

## Cargador de sets

`romsets.c` de Simpsons es genérico: lista de sets en `romsets.def` (nombre, padre, jugadores, CRC-32 por archivo), búsqueda en la carpeta del set, la raíz y las de los demás, y nombres alternativos con el mismo CRC; lo usan el juego, el
lanzador y el recompilador. `ss_load.c` de Sunset está escrito para `ssriders` y sus 13 sets: comprueba tamaño, CRC-32 y SHA-1 de MAME y entrelaza los cuatro archivos del 68000. Lo que sale de aquí es la forma del descriptor de la fase 4: la
lista de sets de Simpsons como base y el SHA-1 de Sunset como comprobación; `tools/alta/ficha_desde_mame.py` ya saca esos datos de `mame -listxml`.

## Vídeo

No hay código común todavía. Simpsons separa los chips en archivos con globales (`g_k052109`, `g_k053247`, `g_k053251`) y compone en búferes de plumas con pantalla ancha opcional; Sunset lo tiene todo en `ss_video.c`, con un objeto `SsVideo`, dos fotos del estado por cuadro
(scroll al empezar el cuadro, el resto al empezar el vblank) y las sombras y el atenuado de la placa. Los chips comunes son el K052109 (tres capas de 8 × 8) y el K053251 (prioridad y bases de color); los de sprites son K053246/K053247 en Simpsons y K053244/K053245 en Sunset (en MAME, el mismo dispositivo con otro
conexionado). Los dos se escribieron mirando MAME y ninguno copia código. **No se comparó el comportamiento de las dos copias.** El plan ya advertía que el trabajo grande fue el vídeo y no las CPU.

## Estado guardado

Los dos guardan la estructura entera de la máquina (sin las ROMs) con tamaño y versión, y rechazan un archivo de otra compilación. Simpsons además tiene rebobinado (`rewind.c`) y distingue el set; Sunset trae el CRC-32 del programa. **La nota del plan
«guardado de estado y rebobinado, que hoy solo existen en Simpsons» es inexacta:** Sunset tiene guardado y carga (`ss_estado.c`, con su prueba `estado` y `estado_roms`); el rebobinado sí es solo de Simpsons.

## 68000 y CPU Konami

El 68000 está en un solo juego, Sunset, con la copia del núcleo común (`m68k_ops.h` es «la única fuente de verdad» para el intérprete y para el código generado). `m68ktest.c` lo prueba contra las SingleStepTests del 68000, que no están en este equipo y que
`make testroms` descarga: **la validación amplia sigue pendiente de tu permiso.** El plan midió el 68000 de retrorecomp contra Musashi (mismo estado final en un bucle y una mezcla de registros; Musashi unas 2,7 veces más rápido en el intérprete).
El Konami 053248 solo lo tiene Simpsons: se queda con él.

## Licencias y procedencia

| Pieza | Origen | Licencia |
|---|---|---|
| Núcleos comunes (Z80 y 68000 de Sunset) | `retrorecomp/shared` | MIT. Sunset trae una copia «sin cambios»; no hay un clon de `retrorecomp` en este equipo con que compararla |
| YM2151 (`opm.c`, `ss_opm.c` y sus tablas) | Port de ymfm (Aaron Giles) | BSD-3-Clause, con su aviso completo en los cuatro archivos desde Sunset #6 |
| K053260 de Sunset | Port de `k053260.cpp` de MAME | BSD-3-Clause según su encabezado (Ernesto Corvi, Alex W. Jackson); **no se comprobó contra el archivo de MAME**. Excepción a «no copiar código de MAME» |
| K053260 de Simpsons | Propia, «según el modelo de MAME» | MIT con [Simpsons #10](https://github.com/Xalcker/simpsons-arcade-recomp/pull/10) |
| Z80 de Simpsons, Konami 053248, EEPROM, vídeo, cargador y estado guardado | Propias | MIT (Simpsons #10; Sunset ya la tenía) |
| EEPROM, vídeo y sonido de Sunset | Propias, siguiendo el comportamiento de MAME | MIT |

MAME en conjunto es GPL-2.0 y cada archivo indica su licencia; solo los dos ports de arriba traen código con licencia BSD-3-Clause.

## Siguiente: la fase 3

Orden que sale de las mediciones (cada paso con los dos juegos compilando y sus pruebas en verde):

1. **Z80 común en Simpsons.** El cambio de comportamiento observable es el de los 3 T de `LD (IX+d),n`. Primero hay que decidir qué hacer con el recompilador del Z80 de Simpsons (`zrecomp.cpp`, `zruntime.c`, la validación bloque a bloque) al pasar al
   núcleo común, que en Sunset solo corre interpretado; no se midió cuánto cuesta ir solo interpretado.
2. **Sonido común:** una sola copia de la síntesis del YM2151, y los temporizadores, el ocupado y el reparto de tiempo del Z80 de `ss_sonido.c` para los dos. Aquí se espera que el Z80 de Simpsons se acerque a MAME.
3. **K053260 común**, después de decidir qué copia sigue a MAME (ADPCM y pan).
4. **EEPROM común.**
5. **68000:** nada que unificar mientras sea un solo juego; falta la validación amplia.
6. Cargador, vídeo y estado guardado esperan al descriptor de la fase 4.

## Lo que queda sin medir

- El Z80 de Simpsons sin su recompilador (velocidad) y el efecto de pasar al núcleo común en el audio.
- Qué copia del K053260 sigue a MAME (ADPCM, pan): necesita leer `k053260.cpp` o comparar audio con numpy y scipy.
- La validación amplia del 68000 (SingleStepTests) y una copia de `retrorecomp/shared` con que comparar la de Sunset.
- La diferencia de 1,7 veces en el RMS del audio de Simpsons contra MAME y la causa de que su Z80 no siga a MAME desde el arranque.
- El comportamiento del vídeo (K052109, K053251, sprites) entre las dos copias, la EEPROM con un arnés y la síntesis del YM2151 contra ymfm.
- Las copias de los núcleos que llevan `GENRecomp`, `NEORecomp` y los otros recompiladores públicos (en `noche/`), más antiguas que el núcleo común.

## Cómo reproducirlo

Con `clang` en el PATH y las rutas de los dos repos (nada se modifica en ellos; todo se compila en una carpeta temporal):

```powershell
python tools/inventario/z80_diff.py --simpsons C:\ruta\simpsons --sunset C:\ruta\sunsetriders-arcade-recomp
python tools/inventario/k053260_variantes.py --simpsons C:\ruta\simpsons --sunset C:\ruta\sunsetriders-arcade-recomp
python -m unittest discover -s tools/inventario -p "test_*.py"
```

`z80_diff.py` acepta `--semillas`, `--pruebas`, `--json` y `--ejemplos`; `k053260_variantes.py`, `--escenarios`. Las cifras de arriba son con 4 semillas de 100 000 pruebas y 200 escenarios.
Los contadores de instrucciones de cada juego (tabla de «Qué ejecutan los juegos de verdad») son un parche de unas 20 líneas sobre una copia: en Simpsons, un contador en `z80_exec` (modo `--mode interp`); en Sunset, uno antes
de `z80_step` en `z80_un_paso` de `ss_sonido.c`.
