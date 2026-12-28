# Inventario de núcleos (fase 2)

Mediciones del 14 de diciembre de 2026, sobre `main` de [`simpsons-arcade-recomp`](https://github.com/Xalcker/simpsons-arcade-recomp) (5937d0a) y de
[`sunsetriders-arcade-recomp`](https://github.com/Xalcker/sunsetriders-arcade-recomp) (72e6216), con MAME 0.289. Compara, para cada pieza que
los dos juegos comparten o podrían compartir, qué copias hay, en qué se diferencian y con qué licencia entra cada una. Los arneses que
sacaron las cifras están en [`tools/inventario/`](../tools/inventario/) y se corren con las rutas de los dos repos (ver «Cómo reproducirlo»). Esos dos
repos son privados: sus enlaces solo le abren al autor.

El 19 de diciembre de 2026 se añadieron las SingleStepTests del Z80 y del 68000 y la comparación con `retrorecomp/shared` (secciones «SingleStepTests del Z80», «Núcleo común (`retrorecomp/shared`)»
y «68000 y CPU Konami»). Usan las pruebas que ya tenía el clon local de `retrorecomp` (`neo/testroms`, los commits que fija su `shared/testroms.py`) y su `origin/main` (5ba5ae2, 19 de octubre de 2026), sin descargar nada.

El 20 de diciembre de 2026 se resolvió el K053260 leyendo `k053260.cpp` y `k053260.h` de MAME 0.289 (sección «K053260»): la copia de Sunset coincide con MAME en todo lo comprobado y la de Simpsons no. Con las ROM de Simpsons ya en el equipo se corrigió su copia y se midió el audio contra MAME
(«Audio de Simpsons contra MAME»): la corrección desplaza las voces ADPCM una muestra y no cambia el nivel. El 1,7 de diferencia era la mezcla de los dos chips: con las rutas de `simpsons.cpp` de MAME, que se leyó con permiso, pasa a 1,03 («Mezcla de los dos chips de Simpsons»).

## Resumen

| Pieza | Copias | Diferencia | Decisión que sale de aquí |
|---|---|---|---|
| Z80 | Simpsons (propia) y Sunset (núcleo común de `retrorecomp/shared`, idéntico byte a byte) | 1067 de 1786 clases de instrucción idénticas; el resto difiere en R, orden de escrituras, bits 3 y 5 de F, HALT, E/S por bloques y los ciclos de `LD (IX+d),n` y de las cadenas de prefijos. **Con las SingleStepTests (1 604 000 pruebas): el común pasa 99,81 % (todo menos el orden de las escrituras de `EX (SP),HL`); el de Simpsons, 69,31 %** | El común. Cambia en Simpsons los 3 T de `LD (IX+d),n`; hay que decidir qué pasa con su Z80 recompilado |
| 68000 | Solo Sunset (copia de `retrorecomp/shared`, idéntica salvo un guardia de 7 líneas en `m68k_ops.h`) | **SingleStepTests: 1 000 058 pruebas, 100 % en el intérprete y en el camino del código generado**; con la secuencia de accesos al bus, 96,87 % desde el 26 de diciembre (antes, 78,21 %), lo mismo que dice retrorecomp | **Ya está en [`nucleos/m68k/`](../nucleos/m68k/PROCEDENCIA.md)** (20 de diciembre de 2026), con el guardia de `M68K_INL` como parche anotado; **Sunset ya lo usa** ([Sunset #9](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/9)) |
| Konami 053248 | Solo Simpsons (propia) | — | Se queda en el juego hasta que haya un segundo juego con esa CPU |
| YM2151, síntesis | Simpsons y Sunset (ports de ymfm, BSD-3-Clause) | 22 líneas, sin efecto en el sonido | Una sola copia |
| YM2151, temporizadores y estado | Simpsons (por muestras, sin bit de ocupado) y Sunset (en ciclos del 68000, con ocupado) | Distinto modelo de tiempo | El de Sunset (ver «Sonido») |
| K053260 | Simpsons (propia) y Sunset (port de MAME) | El pan y la posición inicial del ADPCM (con esos dos cambios son idénticas); además, apagar la tecla y el reinicio. **Contra el código de MAME 0.289, la de Sunset coincide y la de Simpsons falla en esos cuatro puntos** (corregidos tres en [Simpsons #12](https://github.com/Xalcker/simpsons-arcade-recomp/pull/12); el audio de 71 s contra MAME no cambia de nivel) | La de Sunset, con el tamaño de la ROM como parámetro |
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

> **Actualización del 20 de diciembre de 2026:** Simpsons ya no tiene Z80 propio ni recompilador de Z80: usa el núcleo común, como Sunset ([«Z80 común en Simpsons»](#z80-común-en-simpsons-20-de-diciembre-de-2026), en «Sonido: el modelo de tiempo»). Lo de abajo describe y mide el Z80 que tenía Simpsons antes, que `z80_diff.py` y `z80_sst.py` siguen sacando de git (commit `d1d271e5…`).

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

### SingleStepTests del Z80

Hasta aquí las dos copias solo se comparaban entre sí, y eso no dice cuál tiene razón. `tools/inventario/z80_sst.py` corre en cada núcleo los 1604 archivos de
[SingleStepTests/z80](https://github.com/SingleStepTests/z80) (v1, 1000 pruebas por archivo, 1 604 000 en total): cada una da los registros, la RAM y los puertos antes y después de **una** instrucción y sus
ciclos T, tomados del chip. Se compara todo: registros (con WZ, Q, P y EI donde el núcleo los modela, que es solo el común), bits 3 y 5 de F, R, RAM, accesos a puertos, la cuenta de ciclos T y el orden de las escrituras.

| | Núcleo común (el de Sunset) | Núcleo de Simpsons |
|---|---|---|
| Pruebas que pasan | **1 601 000 (99,81 %)** | **1 111 785 (69,31 %)** |
| Sin contar R | 1 601 000 | 1 429 148 (89,10 %) |
| Sin contar R ni los bits 3 y 5 de F | 1 601 000 | 1 536 455 (95,79 %) |
| Instrucciones (archivos) sin ningún fallo | 1601 de 1604 | 1064 de 1604 |

**Núcleo común.** Lo único que falla es el orden de las escrituras de `EX (SP),HL` (`E3`, `DD E3` y `FD E3`: 3000 pruebas): escribe SP y luego SP+1, y el chip escribe primero SP+1. El estado final es correcto, y por eso
el `z80test` del propio retrorecomp, que no compara el orden, pasa las 1 604 000 (se corrió también como comprobación cruzada del arnés). Solo se nota si la pila está en memoria con efectos; ninguno de los dos juegos ejecuta ese
opcode. `PUSH`, `CALL` y `RST` sí salen en el orden del chip.

**Núcleo de Simpsons**, por causa (pruebas que fallan; una puede caer en varias):

| Causa | Archivos | Pruebas | Qué pasa |
|---|---|---|---|
| R | 335 | 335 000 | Las instrucciones con prefijo CB (256 archivos) y ED (79) suman 1 a R; el chip suma 2. DD, FD, DDCB y FDCB y las llanas están bien. |
| Bits 3 y 5 de F | 151 | 107 444 | `BIT n,(HL)` (8 archivos), `BIT n,(IX+d)` y `BIT n,(IY+d)` (128), `SCF` y `CCF` con y sin prefijo (6), `LDIR`, `LDDR`, `CPIR` y `CPDR` (4), `INIR`, `OTIR`, `INDR` y `OTDR` (4) y `LD A,R` (1). El núcleo de Simpsons no modela MEMPTR. |
| Orden de las escrituras | 66 | 54 040 | `PUSH`, `CALL` (con sus 8 condiciones), `RST` y `EX (SP),HL`, con DD y FD: escribe de abajo arriba y el chip escribe primero el byte alto. |
| Banderas documentadas | 9 | 7525 | `LD A,R` (20 pruebas) y las ocho instrucciones de E/S por bloques (entre el 93 y el 95 % de sus pruebas). |
| Registros | 4 | 4000 | `HALT` (`76`, `DD 76`, `FD 76`: el PC queda en el `HALT`; el chip lo deja en la instrucción siguiente) y `LD A,R` (R distinto). |
| Ciclos | 2 | 2000 | `DD 36` y `FD 36` (`LD (IX+d),n`): 22 T contra 19. |

Es lo mismo que veía la comparación entre las dos copias, ahora con el chip como referencia: **donde difieren, la razón la tiene el núcleo común.** Pesadas por lo que ejecuta cada juego (los contadores de arriba cruzados con los archivos que fallan):

| Instrucciones ejecutadas en clases en que falla el núcleo de Simpsons | Simpsons (27 600 969) | Sunset (117 209 409) |
|---|---|---|
| Alguna causa | 1 353 314 (4,90 %) | 44 938 763 (38,34 %) |
| Orden de las escrituras | 1 300 699 (4,71 %): casi todo `CALL`, 1 286 207 | 1 601 490 (1,37 %) |
| R | 39 355 (0,14 %) | 42 826 218 (36,54 %): casi todo `BIT 1,(HL)`, 41 084 291 |
| Bits 3 y 5 de F | 7623 (0,03 %) | 42 715 277 (36,44 %) |
| `HALT` (registros) | 5612 (0,02 %) | — |
| Ciclos (`DD 36`) | 4528 (0,02 %) | 7601 (0,01 %) |
| En el núcleo común | **0** clases con fallo | **0** clases con fallo |

(Los dos juegos ejecutan 134 y 210 clases de instrucción; el núcleo común pasa todas sus pruebas de esas clases.) Estas cifras coinciden con las de la comparación entre copias, que es una segunda comprobación del contador.

**Conclusión.** Pasar el sonido de Simpsons al núcleo común cambia, en lo que ejecuta, un solo dato observable: los 3 T de más de `LD (IX+d),n` (que el núcleo común cuenta bien). El orden de las
escrituras de la pila no se nota mientras la pila no esté en memoria con efectos, y R solo si el programa lo lee (`LD A,R`, que no ejecuta). **No está medido:** el efecto en el sonido de pasar el núcleo, ni la velocidad del Z80 sin su recompilador (Sunset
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

### Z80 común en Simpsons (20 de diciembre de 2026)

Con el Z80 común en Simpsons ([Simpsons #15](https://github.com/Xalcker/simpsons-arcade-recomp/pull/15)) se pudo comprobar uno de los candidatos de arriba, el de la cuenta de ciclos y la semántica del propio Z80. Mismas ROM, mismas opciones (`--mode recomp`, 3600 entradas a la IRQ, con `--dump-chips`) y MAME 0.289 con `tools/mame_frames.lua` (`SIMPSONS_CHIPS=1`):

| | Z80 propio (`main` `d1d271e`) | Z80 común |
|---|---|---|
| Tiempo de 4208 fotogramas (`--mode recomp`, sin volcado) | 9,8 s | **9,9 s** (23,3 millones de instrucciones del Z80, interpretadas) |
| Primer evento que difiere de MAME (`oraculo.py comparar`) | YM2151, el 23 321, cuadro 0 | **el mismo** |
| Primer evento distinto en el K053260 | el 670, cuadro 0 (MAME escribe `0F` donde el recompilador escribe `02`) | **el mismo** |
| Escrituras al YM2151 (MAME: 248 448) | 238 314, 225 128 en otra posición | 238 324, 225 128 en otra posición |
| Escrituras al K053260 (MAME: 11 157) | 10 826, 10 191 en otra posición | 10 815, 10 191 en otra posición |
| `ram_sin_pila` distinta de MAME | 34 de 3600 cuadros, desde el 6 | **los mismos 34**, desde el 6 |
| Audio de 71,10 s contra MAME (`audio_cmp`) | RMS 1,029 veces; por segundo, correlación 0,821; envolvente 0,727 | RMS 1,029 veces; correlación 0,821; envolvente **0,726** |
| Cadena de vídeo de `--hash-frames` (3600 cuadros) | `e98ff0e20143cb4a` | **la misma**: las 3600 imágenes son idénticas |

Entre el volcado de antes y el de ahora, las lecturas de `0x1FC4` y las escrituras a `0x1FC6-0x1FC7` de la CPU principal son las mismas en los 3600 cuadros; `ram_sin_pila` difiere en 4 de 3600 cuadros (desde el 586), y las escrituras del Z80 a los chips empiezan a diferir en el cuadro 13 (K053260) y en el 365 (YM2151), con 61 038 de las del YM2151 y 3573 de las del K053260 en otra posición. Es lo esperado de cambiar el tiempo de una instrucción de 4528 cada 5000 cuadros (3 T de `LD (IX+d),n`) y de que la NMI pueda atenderse entre la entrada a una interrupción y la primera instrucción del manejador (antes esa instrucción siempre corría), y no mueve nada de lo que ve la imagen.

**Conclusión:** el Z80 de Simpsons no es la causa de que no siga a MAME desde el arranque. Con la cuenta de ciclos y la semántica del chip (el común pasa el 99,81 % de las SingleStepTests) la distancia es la misma, así que la causa está en el modelo de tiempo de la placa: los candidatos que quedan de arriba son el bit de ocupado del YM2151 que no se modela, los temporizadores contados en muestras y no en ciclos, el avance del Z80 por líneas de vídeo y el modelo del NMI del K053260. Ninguno se probó por separado.

### Temporizadores del YM2151 en Simpsons (25 de diciembre de 2026)

Los temporizadores ya son los comunes (`nucleos/ym2151/opm_temporizadores.c`), y Simpsons empezó a usarlos sin cambiar su salida: de muestra en muestra, con el primer periodo del B entero y sin el ocupado. Con eso se pudieron probar, en una copia, los dos candidatos del YM2151. Mismas opciones que arriba (`--mode recomp`, 3600 entradas a la IRQ, con `--dump-chips`) y MAME 0.289:

| | Antes | **Primer periodo del B como MAME (lo que quedó)** | Eso y el ocupado | Todo en ciclos del chip | MAME |
|---|---|---|---|---|---|
| Escrituras al YM2151 | 238 324 | **248 674** | 248 510 | 248 434 | 248 448 |
| Iguales a las de MAME desde el principio | 23 836 | **25 132** (hasta el cuadro 11) | 25 132 | 25 132 | |
| Escrituras al K053260 | 10 815 | **11 184** | 11 152 | 11 174 | 11 157 |
| Iguales a las de MAME desde el principio | 669 | **1087** (hasta el cuadro 12) | 1087 | 1087 | |
| Veces que el programa carga el temporizador B | 32 301 | **34 023** | 33 996 | 33 961 | 33 976 |
| Audio de 71,10 s contra MAME: RMS | 1,029 | **1,011** | 1,012 | 1,012 | |
| Correlación del nivel por segundo | 0,821 | **0,998** | 1,000 | 1,000 | |
| Correlación de la envolvente de 10 ms | 0,726 | **0,908** | 0,924 | 0,955 | |

**Conclusión:** la causa principal es el primer periodo del temporizador B. El programa del Z80 lo para y lo vuelve a cargar en cada paso, así que todos sus periodos son «el primero»: sin el ajuste de MAME, la música iba un 5 % lenta. **Aplicado ese mismo día** (`juegos/simpsons/src/sound/ym2151.c`). El ocupado y contar en ciclos afinan el resto y no se aplicaron, porque habría que guardarlos en el estado y su formato no cambia. Lo que queda distinto desde el cuadro 11 no se investigó.

En los nueve sets (1200 entradas `simpsons` y `simpsons2p`, 900 los demás), contra MAME: la correlación por segundo pasa de 0,968-0,988 a 0,999-1,000 y la de la envolvente, de 0,814-0,889 a 0,907-0,942. Las lecturas y escrituras de la CPU principal que anota el volcado son las mismas que antes, y la imagen también, salvo el fotograma 567 de `simpsons`, `simpsons4pe` y `simpsons4pe2`: es el instante en que el arranque cambia de pantalla.

## YM2151

**Síntesis.** `opm.c` y `ss_opm.c` son el mismo port de ymfm (Aaron Giles, BSD-3-Clause): 22 líneas de diferencia, todas portabilidad (guardas de inclusión, cabecera, y `__builtin_clz` con su sustituto
para MSVC en la copia de Simpsons). Las tablas (`opm_tablas.h` y `ss_opm_tablas.h`) solo se diferencian en la guarda. El plan anota que el port coincide bit a bit con ymfm en 300 000 muestras y 3 semillas; esa comparación necesita las fuentes de ymfm, que no están
en este equipo, y no se repitió.

**Temporizadores y estado** (`ym2151.c` contra `ss_sonido.c`): ver «Sonido». Aquí solo la lista: en Simpsons los temporizadores cuentan muestras y se mueven al generarlas; el periodo del B es `(256 − NB) × 16` muestras sin el ajuste del primer
periodo; no hay bit de ocupado. En Sunset, los dos se cuentan en ciclos del 68000 con la parte fraccionaria arrastrada, el primer periodo del B lleva `(total_clocks + 1) & 15` y el bit 7 del estado es el ocupado durante 64 ciclos del chip. **Desde el 25 de diciembre de 2026 la lógica es una sola**,
`nucleos/ym2151/opm_temporizadores.c`, para todos los juegos, y Simpsons también acorta el primer periodo del B; el ocupado, que no modela, lo decide su adaptador.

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
2. **La posición inicial del ADPCM.** Simpsons empieza en la posición 0 y Sunset en la 1 («el preincremento es intencionado»). Con 0, el primer paso lee el nibble alto del byte 0, que con 1 se salta, y de ahí en adelante la secuencia de nibbles es la misma:
   la voz suena una muestra de ADPCM más tarde y con la variación de ese nibble como continua. En el audio de Simpsons la diferencia es de RMS 873 sobre 2260 (el 39 %), con picos de 25 860, **pero casi toda es ese desplazamiento de una muestra y no un
   cambio de forma ni de nivel** (ver «Audio de Simpsons contra MAME»).

Otras diferencias que no cambian la salida de las pruebas, o no se miden en ellas: apagar una tecla (Sunset pone a cero posición y salida, Simpsons solo detiene la voz; solo se nota leyendo la ROM por el registro `0x2E`), el reinicio (Sunset conserva el
modo y las teclas, como MAME; Simpsons lo borra todo), el modo (Sunset guarda el byte, Simpsons sus tres bits bajos), la envoltura de direcciones (Sunset a 1 MB; Simpsons a 2 MB con comprobación contra el tamaño de la ROM) y dónde viven los latches con el 68000.

### Cuál copia sigue a MAME: la de Sunset

Simpsons **sí usa ADPCM** (el registro `0x2A` recibe `80` 220 veces, y `60`, `E0`, `20` y `A0` en 3600 cuadros de MAME) y Sunset no (siempre `00`): la copia de Sunset nunca se ejerció con ADPCM en su propio juego, y la de Simpsons nunca se comparó
con el audio de MAME. Comparar el nivel por segundo del audio de MAME con el de Simpsons no discrimina (la correlación es 0,922 con las tres variantes), así que el audio no servía para decidirlo. Se decidió **leyendo el código**: el 20 de diciembre de 2026 se leyeron
`src/devices/sound/k053260.cpp` (14 321 bytes, blob `55683cb2…`) y `k053260.h` (2969 bytes) de MAME en la etiqueta `mame0289`, la misma versión que usan las mediciones, desde `mamedev/mame` en GitHub. Se leyeron sin copiarlos al repo ni usarlos en
código; de ahí salen solo los valores y el comportamiento de esta tabla. Es una comparación de lectura: no se corrió MAME con audio ADPCM (las ROM ya no están en `Documents`).

| Punto | MAME 0.289 | Sunset | Simpsons |
|---|---|---|---|
| Pan | multiplicadores de 16 bits (`65536, 59870/26656, 53684/37950, 46341/46341…`) por el volumen, `>> 15` | igual | tabla de 7 bits (`127, 116/52, 104/73, 90/90…`) y `>> 6` |
| Posición inicial al encender la tecla | 1 en ADPCM y 0 en PCM (el bit bajo es el nibble) | igual | 0 siempre |
| Apagar la tecla | detiene la voz y pone a cero posición y salida | igual | solo detiene la voz |
| Reinicio | solo las voces; teclas, modo y puertos conservan su valor | igual | borra todo |
| Registro de modo (`0x2F`) | guarda el byte; solo cuentan los bits 0 y 1 | igual | guarda 3 bits; sin efecto observable |
| Tipos de la voz | `m_output` s8, `m_counter` u16, `m_position` u32, `m_length` y `m_pitch` u16 | iguales | — (sin comparar el encabezado) |
| Bucle, preincremento, nibble, tabla ADPCM, inversión, recorte a 16 bits | — | igual | igual |
| Lectura de ROM por `0x2E` | solo con el bit 0 del modo; posición de la voz 0, que avanza con máscara `0xFFFF` | igual | igual |
| Dirección de ROM | 21 bits (2 MB) | se enmascara a 1 MB (`K260_ROM_TAM`) | 21 bits, y 0 fuera de la ROM cargada |
| Salidas SH1, SH2 y TIM2 (temporizador del chip, un paso cada 16 ciclos) | sí | no | no |

Qué sale de aquí:

- **La copia común es la de Sunset** (el port con su aviso BSD-3-Clause). Coincide con MAME en todo lo que se comparó; solo falta que el tamaño de la ROM sea un parámetro y no un 1 MB fijo, porque MAME decodifica 21 bits y la copia de Simpsons ya usa 2 MB.
- **La de Simpsons tiene cuatro desviaciones** (pan, posición inicial del ADPCM, apagar la tecla y reinicio). Las dos primeras son las únicas que cambian el audio de las pruebas. Las tres primeras se corrigieron en [Simpsons #12](https://github.com/Xalcker/simpsons-arcade-recomp/pull/12) (la copia sigue siendo propia, con los valores y el comportamiento de MAME): el reinicio se dejó como
  está, porque solo se llama al arrancar la máquina o la prueba de sonido, cuando el estado de MAME también está en cero, y el modo no tiene efecto observable. Con la corrección, la copia de Simpsons da las mismas muestras que la de Sunset en 1000 escenarios aleatorios por cada uno de los 6 modos del arnés (antes, entre el 25 % y el 29 % de los escenarios diferían).
- Ninguna de las dos copias modela las salidas SH1, SH2 y TIM2. Cuáles de ellas conectan los dos juegos no se comprobó.
- **Licencia:** el encabezado de `k053260.cpp` dice `license:BSD-3-Clause` y `copyright-holders: Ernesto Corvi, Alex W. Jackson`, que es lo que anota el aviso de Sunset ([Sunset #6](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/6)); MAME no pone año. Queda comprobado y no hay que rehacer el port.

### Audio de Simpsons contra MAME (20 de diciembre de 2026)

Con las ROM del set `simpsons` ya en el equipo (los 14 archivos, con tamaño y CRC comprobados contra `romsets.def`) se grabó el audio del modo demostración, sin monedas, durante 3600 entradas a la IRQ (4208 fotogramas, 71,10 s): MAME 0.289 con
`-wavwrite` y `tools/mame_frames.lua`, y `simpsons-cli --mode recomp --frames 4208 --dump-samples 3600 --dump-chips --wav` en dos compilaciones del set `simpsons`: `main` de Simpsons (5937d0a) y la rama del [PR 12 de Simpsons](https://github.com/Xalcker/simpsons-arcade-recomp/pull/12), con la corrección. Los volcados de cuadros de las dos
compilaciones son idénticos byte a byte (RAM, RAM del Z80 y las 249 090 escrituras a los chips), y la huella del estado final es distinta (el estado del K053260 cambia). Se comparó con `tools/inventario/audio_cmp.c` (ver «Cómo reproducirlo»), que pasa todo a 48 kHz y mono.

| Medida | `main` (A) | Con la corrección (B) |
|---|---|---|
| RMS mono contra MAME (1270,1) | 2155,3 (1,697 veces) | 2164,5 (1,704 veces) |
| Nivel por bandas contra MAME | de 4,2 a 4,9 dB por encima en todas, de <20 Hz a 8 kHz | igual |
| Nivel por segundo contra MAME: correlación y cociente mediano | 0,822 y 1,601 | 0,821 y 1,611 |
| Envolvente de 10 ms: correlación con MAME | 0,735 | 0,734 |
| En los 111 tramos de 0,1 s donde A y B suenan distinto: Pearson con MAME | 0,427 | 0,427 (B mejor en 3, A mejor en 3, iguales en 105) |
| Desfase de B respecto de A en esos tramos | — | mediano −4 muestras a 48 kHz (percentiles 10 y 90: −6 y 0) |
| Desde los 62 s (36 tramos): Pearson con MAME y desfase de B respecto de A | 0,929 | 0,930; desfase mediano −6 muestras (percentiles 10 y 90: −6 y −4), 0,125 ms |

Qué dice:

- **La corrección no acerca el nivel a MAME y no explica el 1,7.** El RMS sube un 0,4 %. Queda descartada la hipótesis de que el error del ADPCM explicara parte de esa diferencia.
- **El 1,7 es una ganancia casi uniforme**: de +4,2 a +4,9 dB en todas las bandas, de 20 Hz a 8 kHz, y no un cambio de timbre. Por segundo, el cociente va de 1,28 (percentil 10) a 2,10 (percentil 90) porque los dos chips tenían errores de ganancia distintos. La causa es la mezcla de los dos chips (sección siguiente).
- **La corrección desplaza las voces ADPCM una muestra y no cambia su forma de onda.** El desfase mediano de B respecto de A es de −6 muestras a 48 kHz, 0,125 ms, que es lo que se espera de una muestra de ADPCM si la voz suena a unos 8 kHz (no se comprobó el tono de cada voz); con el desfase libre dentro de ±1 ms, A y B se parecen igual a MAME. Lo que
  cambia es la alineación fina, y esta depende de cuándo se enciende la tecla en cada lado: el mejor desfase contra MAME va de −36 a +30 muestras. Por eso **el audio no permite decidir cuál de las dos copias es la de MAME**: esa decisión descansa en el código de MAME (tabla de arriba), y la
  medida solo confirma que la corrección no rompe nada y que su efecto es el que predice el código.
- **La medida cruda engaña:** restando una señal de otra, la diferencia es el 39 % del RMS de A (840 de 2155). Es el desplazamiento de una muestra de las voces ADPCM, no un cambio de nivel ni de forma.

### Mezcla de los dos chips de Simpsons (20 de diciembre de 2026)

El 1,7 era la mezcla. Se leyó `src/mame/konami/simpsons.cpp` de MAME 0.289 (43 222 bytes, blob `f8ba67b8…`, de `mamedev/mame` en la etiqueta `mame0289`; solo lectura, fuera del repo y sin copiar nada), y su `simpsons_state::simpsons` dice:

| Chip | Rutas en MAME | En el recompilador (`sound_line` de `simpsons.c`) |
|---|---|---|
| YM2151 | salida 0 a 0,5 en los dos lados («only left channel is connected»); salida 1 a 0,0 | 1,0, cada salida a su lado |
| K053260 | salida 0 a 0,5 a la izquierda, salida 1 a 0,5 a la derecha | 0,75 por lado |

Para comprobarlo se compiló una copia de trabajo con tres mezclas elegibles y se grabó el mismo audio de 71,10 s (la variable `MEZCLA` solo existió en esa copia, no está en ningún repo):

| Mezcla | RMS mono (MAME: 1270,1) | Izquierda y derecha contra MAME | Balance izquierda/derecha (MAME: 1,020) | Por segundo: correlación, cociente mediano (percentiles 10 y 90) |
|---|---|---|---|---|
| Anterior: `l = ym_i + 3/4 · k_i`, `r = ym_d + 3/4 · k_d` | 2164,5 (1,704 veces) | 1,709 y 1,741 | 1,002 | 0,821; 1,611 (1,289 y 2,107) |
| Rutas de MAME: `l = (ym_i + k_i) / 2`, `r = (ym_i + k_d) / 2` | 1307,4 (**1,029** veces) | 1,032 y 1,027 | 1,025 | 0,821; 1,020 (0,783 y 1,222) |
| Solo las ganancias de MAME: `l = (ym_i + k_i) / 2`, `r = (ym_d + k_d) / 2` | 1299,5 (1,023 veces) | 1,032 y 1,041 | 1,012 | 0,819; 1,018 (0,787 y 1,206) |

- **Las rutas de MAME dejan el nivel casi igual al de MAME:** de 1,704 a 1,029 veces el RMS. Por bandas, de +0,1 a +1,0 dB (la mayor, en 8 kHz), contra de +4,2 a +4,9 dB antes. El balance izquierda/derecha también sale como el de MAME, que no es 1: como solo se conecta la salida izquierda del YM2151,
  la derecha (`yr`) no suena, y en la mezcla anterior sí.
- **Queda un 3 % de más y, por segundo, un cociente entre 0,78 y 1,22.** Ya no es de ganancia: la correlación por segundo y la de la envolvente (0,727) no mejoran, y lo más probable es que el YM2151 de Simpsons y el de MAME no vayan alineados (los temporizadores de Simpsons cuentan muestras, ver «Sonido»); eso no se aisló. *El 25 de diciembre de 2026 se encontró la causa (ver «Temporizadores del YM2151 en Simpsons»): queda un 1 % y, por segundo, entre 0,98 y 1,04.*
- **El volcado de cuadros no cambia con la mezcla** (idéntico byte a byte al de `main`): solo cambian el audio y la huella del estado final, que incluye el audio.
- **El cambio está en [Simpsons #13](https://github.com/Xalcker/simpsons-arcade-recomp/pull/13)** (una línea en `sound_line`, con la mezcla de la fila «Rutas de MAME»); su audio es byte a byte el de esa fila. El audio del juego queda a la mitad de volumen, que es el de MAME.

### Mezcla de Sunset Riders (20 de diciembre de 2026)

Sunset Riders no tiene archivo propio en MAME 0.289: está en `src/mame/konami/tmnt2.cpp` (183 082 bytes, blob `dffef79c…`, etiqueta `mame0289`; solo lectura, fuera del repo y sin copiar nada), en `ssriders_state::ssriders`, y no en `ssriders.cpp`, que no existe. Lo que se pidió leer era la configuración de sonido de Sunset Riders,
y de ese archivo solo se leyeron las rutas de mezcla de las máquinas que ahí se configuran:

| Máquina de `tmnt2.cpp` | YM2151 | K053260 |
|---|---|---|
| `ssriders` (**Sunset Riders**) | salida 0 a 1,0 a la izquierda y salida 1 a 1,0 a la derecha | 0,70 por lado |
| `tmnt2` (**TMNT2**: siete sets de Turtles in Time y `qgakumon`) | 1,0 por lado | 0,75 por lado |
| `lgtnfght` | 1,0 por lado | 0,70 por lado |
| `punkshot` | mono, todas las salidas a 1,0 | mono, 0,70 |
| `blswhstl` | 0,70 por lado | 0,50 con los canales invertidos («fixed inverted stereo channels») |
| `glfgreat` | no tiene | 1,0 con los canales invertidos |

- **La mezcla de Sunset coincide con la de MAME.** `ss_audio_hasta` de `ss_sonido.c` (Sunset, `main` 72e6216) hace `ym[c] + 0,70 · k[c]` por canal, que son las rutas de `ssriders_state::ssriders`. No hay nada que cambiar en Sunset.
- **Medido con las ROM de Sunset (20 de diciembre de 2026):** 6000 entradas a la IRQ (6256 fotogramas, 105,70 s) de MAME 0.289 con `tools/mame/volcado_cuadros.lua` y `-wavwrite`, y de `ssrun --recomp --frames 9000 --dump-frames ARCHIVO --dump-samples 6000 --wav` con la misma entrada de prueba, comparados con `tools/inventario/audio_cmp.c`. El RMS mono es **1,016 veces** el de MAME (2975,3 contra 2927,1), el nivel por segundo correlaciona **1,000**
  (cociente mediano 1,010; percentiles 10 y 90: 1,004 y 1,028), la envolvente de 10 ms **0,998** sin desfase, y por bandas de 20 Hz a 8 kHz la diferencia va de 0,0 a +0,7 dB (la mayor, en 8 kHz). Izquierda y derecha son iguales en los dos. Con la mezcla de Simpsons antes de #13 el cociente era 1,7; aquí, 1,016: la mezcla de Sunset está bien.
- **Lo que no se ejerce en Sunset:** el ADPCM del K053260 (el registro `0x2A` siempre recibe `00`), así que la corrección de Simpsons #12 no se puede comprobar con ese juego.
- **La mezcla que tenía Simpsons era la de `tmnt2`** (YM2151 a 1,0 con cada salida a su lado y K053260 a 0,75); no se sabe si salió de ahí. Simpsons, en cambio, mezcla el YM2151 en mono (solo su salida izquierda, a los dos lados) a 0,5 y el K053260 a 0,5.
- **Las rutas son datos de cada juego**, con cuatro formas distintas (mono, estéreo, solo un chip y canales invertidos), así que el descriptor de la fase 4 tiene que llevar ganancia por chip, por salida y por lado.
- **La mezcla de TMNT, el tercer juego previsto, es la de la fila `tmnt2`.** El plan llama TMNT a la familia de `tmnt2_state`, que deriva de `ssriders_state`, y su `tmnt2_state::tmnt2` ya estaba en la tabla (el mismo archivo, sin leer nada más): YM2151 a 1,0 y K053260 a 0,75 por lado. La misma configuración la usan los siete sets de Turtles in Time (`tmnt2`, `tmnt2a`, `tmnt2o`, `tmht22pe`, `tmht24pe`,
  `tmnt22pu` y `tmnt24pu`) y `qgakumon` (Quiz Gakumon no Susume). Frente a la de Sunset, en la mezcla solo cambia el K053260 (0,75 contra 0,70). Sin analizarlas, en esa configuración se vieron otras diferencias con la de Sunset: el área visible de la pantalla (de `0+8` a `320-8`, contra de `0+16` a `320-16` en Sunset), `VIDEO_ALWAYS_UPDATE` (el comentario dice «ball position») y un comentario del Z80
  que dice que lleva un ciclo de espera en ROM y RAM que MAME no emula, por lo que la prueba de ROM termina en 02 y no en 00. Sirven de aviso para la fase 6: TMNT es de la misma familia que Sunset, pero no se configura igual. El TMNT original (`tmnt.cpp`) no se leyó, y no se midió audio de TMNT2 (desde el 20 de diciembre de 2026 las ROM del set `tmnt2` están en el equipo, verificadas, pero todavía no hay un TMNT2 recompilado con el que compararlo).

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

El 68000 está en un solo juego, Sunset, con la copia del núcleo común (`m68k_ops.h` es «la única fuente de verdad» para el intérprete y para el código generado).

**SingleStepTests.** `tools/inventario/m68k_sst.py` compila el `m68ktest.c` de Sunset con su `m68k.c` y corre las 124 familias de [SingleStepTests/680x0](https://github.com/SingleStepTests/680x0) (v1; el programa omite las dos
pruebas con datos malos conocidos, [issue 4](https://github.com/SingleStepTests/680x0/issues/4)). Cada prueba da el estado del CPU, la cola de prefetch y la RAM antes y después de una instrucción, y sus ciclos:

| Modo | Pruebas | Pasan | Familias sin fallo |
|---|---|---|---|
| Intérprete | 1 000 058 | **1 000 058 (100 %)** | 124 de 124 |
| Código generado (`--recomp`: cada instrucción por su función `k_*` de `m68k_ops.h`, sin cola de prefetch) | 1 000 058 | **1 000 058 (100 %)** | 124 de 124 |
| Con la secuencia de accesos al bus (`--bus`) | 1 000 058 | 782 189 (78,21 %) | 68 de 124 |

Registros, banderas, ciclos y RAM son exactos por los dos caminos. Lo que el núcleo no modela es el orden exacto de los accesos al bus dentro de una instrucción (si una escritura va antes o después del último prefetch): `RTE` y `RTR` no
pasan ninguna prueba en ese modo, y `PEA`, `TAS`, `BCLR`, `CLR.b`, `Scc` y `NEG.b` pasan entre el 7 y el 17 %. retrorecomp lo documenta igual («78 % con `m68ktest --bus`»). Solo importaría para un chip que reaccione a una escritura a mitad de instrucción; no se midió si Sunset lo necesita.
**Desde el 26 de diciembre de 2026** el núcleo hace el prefetch antes de escribir y escribe la palabra baja primero, y en ese modo pasan 968 733 (96,87 %), con 119 de 124 familias sin fallo (ver [`nucleos/m68k`](../nucleos/m68k/PROCEDENCIA.md)).
El plan midió además el 68000 de retrorecomp contra Musashi (mismo estado final en un bucle y una mezcla de registros; Musashi unas 2,7 veces más rápido en el intérprete).

### 68000 común en `nucleos/m68k` (20 de diciembre de 2026)

[`nucleos/m68k/`](../nucleos/m68k/PROCEDENCIA.md) trae los siete archivos del 68000 de Sunset (`m68k.c`, `m68k.h`, `m68k_ops.h`, `m68k_dis.c/h`, `m68k_recomp.h` y `metrica.h`) y, en `pruebas/`, el arnés de las SingleStepTests (`m68ktest.c`, `json.h` y `console.h`, copias sin cambios de retrorecomp). Seis de los siete son idénticos a `retrorecomp/shared` (5ba5ae2), y **`m68k_ops.h` lleva el guardia de `M68K_INL` como parche anotado** (siete líneas): `test_m68k.py` las quita y exige el blob de retrorecomp, y compila el núcleo con `M68K_INL` definido de fuera, como el código de `ssrecomp`. Cada placa pone su `m68k_host.h` y su cabecera; las pruebas de aquí llevan una placa mínima (`pruebas/placa.h`).

- **SingleStepTests** (`m68k_sst.py --nucleo nucleos/m68k`): 1 000 058 de 1 000 058 en el intérprete y en el camino del código generado, y 782 189 (78,21 %) con los accesos al bus: lo mismo que la copia de Sunset y que documenta retrorecomp.
- **`test_m68k.c`**: 103 comprobaciones sin ROM ni SingleStepTests (ciclos de las instrucciones comunes, excepciones y su orden en la pila, interrupciones, error de dirección y doble falta, registro de estado, decodificador, `m68k_run`, `m68k_run_hybrid`, métrica y desensamblador), sin avisos con `-std=c99 -Wall -Wextra`. Detecta once cambios deliberados del núcleo en una copia de trabajo.
- **Lo que se vio al escribirla:** (1) las SingleStepTests solo tienen opcodes válidos y no tienen familia de `STOP`, así que no cubren los ilegales, las líneas A y F, `STOP` ni la atención de una interrupción: eso solo lo cubren la prueba nueva y el juego; el paso de `STOP` gasta 8 ciclos en este núcleo y esa cifra no se comprobó contra nada. (2) `ADDQ.L #q,An` da 6 ciclos en las SingleStepTests, que el núcleo cumple, y el manual de Motorola da 8; la prueba no fija esa cifra. (3) Si el `m68k_host.h` de la placa no define `M68K_PC_EN_ROM(g, pc)`, `m68k.c` da el aviso de «variable sin usar `pc0`», porque la definición por omisión del núcleo no lee el PC: cada placa tiene que definirla.

**CPU Konami.** El 053248 solo lo tiene Simpsons: se queda con él. No se buscaron pruebas equivalentes a las SingleStepTests para esa CPU; hoy se comprueba con el oráculo contra MAME.

## Núcleo común (`retrorecomp/shared`)

**Qué es.** La carpeta `shared/` de [`retrorecomp`](https://github.com/Xalcker/retrorecomp) (MIT, público, mismo titular): 69 archivos con lo que repiten sus recompiladores de GB, NES, SMS, Genesis y Neo Geo. Los cinco viven
en un solo repo desde la F1 de su `docs/PLAN-ORDEN.md` (hecha antes del 16 de octubre) y toman `shared/` de la misma carpeta; antes lo hacían por submódulo, y de ese coste salió el cambio. Lo que le sirve a un arcade:

| Pieza | Archivos de `shared/` (líneas) | Sunset | Simpsons |
|---|---|---|---|
| Z80, intérprete y semántica | `z80.c` (201), `z80.h` (66), `z80_ops.h` (670) | Copia idéntica | Tiene el suyo (`z80.c` 340, `z80_ops.h` 288) |
| Z80, recompilador y descubrimiento | `z80_recomp.h` (319), `z80_heuristicas.h` (366), `z80_dis.c/h` (231) | No lo usa: el Z80 corre interpretado | `zrecomp.cpp` (630) y `zruntime.c` propios; **no se compararon** |
| 68000 | `m68k.c` (400), `m68k.h` (68), `m68k_ops.h` (1108), `m68k_dis.c/h` (266), `m68k_recomp.h` (165), `metrica.h` (142) | Copia idéntica salvo `m68k_ops.h` | No tiene 68000 |
| Pruebas de CPU | `z80test.c` (291), `m68ktest.c` (256), `json.h` (94), `sst.py` (87), `testroms.py` (180) | `m68ktest.c`, `json.h` y `console.h`, idénticos | Solo `tools/cli/modtest.h` |
| Utilidades | `sha1.c/h`, `console.h`, `files.c`, `wav.h` | `sha1.c/h` y `console.h` idénticos | Las suyas |
| Lo que no es de un arcade | `psg.c` (SN76489 de Sega), `audio.c` (mezcla de GEN, NEO y SMS), `png`, `ui_*`, `player_*`, `libretro_min.h`, `settings.c`, `inputs.h`, `cli.h`, `visor_html.h`, `trazas.*`... | No | No |

**Cuánto se parece la copia de Sunset.** Comparada byte a byte con `origin/main` de retrorecomp (5ba5ae2, 19 de octubre de 2026): `z80.c`, `z80.h`, `z80_ops.h`, `m68k.c`, `m68k.h`, `m68k_dis.c/h`, `m68k_recomp.h`, `metrica.h`, `sha1.c/h`
y, en las pruebas, `m68ktest.c`, `json.h` y `console.h` son **idénticos**. La cabecera de `z80_host.h` («copia sin cambios») era cierta. **La excepción es `m68k_ops.h`** (1115 líneas contra 1108): Sunset añadió un guardia para que el código que genera `ssrecomp`
defina `M68K_INL` sin `always_inline` (con unas 400 instrucciones por función, clang se queda sin memoria) y un `M68K_NORET` de reserva. Es la única modificación local de los núcleos y no cambia nada cuando `M68K_INL` no está definido. Los hosts (`z80_host.h`, `m68k_host.h`) son de cada placa y no cuentan.
No hay deriva: los archivos de Sunset coinciden con la versión actual de `shared/` (cuyos últimos cambios son 19df6b8 en `z80.c`, ec167c3 en `z80_ops.h` y 463c04d en `m68k_ops.h`).

**Qué sale de aquí para la fase 3.**

- El Z80 y el 68000 de `nucleos/` pueden salir de `shared/` tal cual, con sus pruebas de SingleStepTests (`z80_sst.py` y `m68k_sst.py`) y un archivo con el commit de procedencia de retrorecomp. Los dos pasan el 100 % en estado final, banderas y ciclos. **El Z80 ya está** (20 de diciembre de 2026) en [`nucleos/z80/`](../nucleos/z80/PROCEDENCIA.md), copia sin cambios con sus blobs anotados y sus SingleStepTests (`z80_sst.py --nucleo nucleos/z80`: 1 601 000 de 1 604 000, solo `EX (SP),HL` por el orden de las escrituras). **El 68000 también** (el mismo día), en [`nucleos/m68k/`](../nucleos/m68k/PROCEDENCIA.md) (ver «68000 común en `nucleos/m68k`»).
- Para que la copia del 68000 pueda llamarse «sin cambios» hay que llevar el guardia de `M68K_INL` a `shared/` (siete líneas, en un PR de retrorecomp; no se hizo ni se probó allí). Mientras tanto se mantiene como **parche anotado** en `nucleos/m68k/PROCEDENCIA.md`, con la prueba de que quitarlo da el blob de retrorecomp.
- Conviene un comprobador de procedencia (compara los archivos de `nucleos/` con el commit anotado de retrorecomp). No existe todavía.
- El orden de las escrituras de `EX (SP),HL` es un defecto menor del núcleo común, aguas arriba (ver «SingleStepTests del Z80»); si se arregla en retrorecomp, llega a todos.
- **Resuelto el 20 de diciembre de 2026:** lo que se hace con el recompilador de Z80 de Simpsons (`zrecomp.cpp`), el punto abierto de la fase 3 («qué hacer con el Z80 recompilado»), es quitarlo: los dos juegos corren el Z80 solo interpretado, sin coste medible (ver «Z80 común en Simpsons»). Queda sin evaluar si `z80_recomp.h` de retrorecomp serviría si algún día hiciera falta.
- Cómo se trae (copia con procedencia, `git subtree` o submódulo) lo decide la fase 3; la experiencia de retrorecomp con los submódulos (ver «Qué es») apunta a no usarlos.

## Licencias y procedencia

| Pieza | Origen | Licencia |
|---|---|---|
| Núcleos comunes (Z80 y 68000 de Sunset) | `retrorecomp/shared` | MIT (`LICENSE` de retrorecomp, mismo titular). La copia de Sunset coincide byte a byte con `origin/main` (5ba5ae2), salvo el guardia de `M68K_INL` en `m68k_ops.h` (ver «Núcleo común») |
| YM2151 (`opm.c`, `ss_opm.c`, `nucleos/ym2151/opm.c` y sus tablas) | Port de ymfm (Aaron Giles) | BSD-3-Clause, con su aviso completo en los cuatro archivos desde Sunset #6; la copia común de `nucleos/ym2151/` (20 de diciembre de 2026, G5 de TMNT2) sale de la de Sunset y conserva el aviso en `opm.c` y `opm_tablas.h` |
| K053260 de Sunset | Port de `k053260.cpp` de MAME | BSD-3-Clause (Ernesto Corvi, Alex W. Jackson); **comprobado el 20 de diciembre de 2026 contra el encabezado de `k053260.cpp` de MAME 0.289**. Excepción a «no copiar código de MAME» |
| K053260 de Simpsons | Propia, «según el modelo de MAME» | MIT con [Simpsons #10](https://github.com/Xalcker/simpsons-arcade-recomp/pull/10) |
| Z80 de Simpsons, Konami 053248, EEPROM, vídeo, cargador y estado guardado | Propias | MIT (Simpsons #10; Sunset ya la tenía) |
| EEPROM, vídeo y sonido de Sunset | Propias, siguiendo el comportamiento de MAME | MIT |

MAME en conjunto es GPL-2.0 y cada archivo indica su licencia; solo los dos ports de arriba traen código con licencia BSD-3-Clause.

## Siguiente: la fase 3

Orden que sale de las mediciones (cada paso con los dos juegos compilando y sus pruebas en verde):

1. **Z80 común:** hecho el 20 de diciembre de 2026 en [`nucleos/z80/`](../nucleos/z80/PROCEDENCIA.md). Sunset movió su copia idéntica de `src/cpu/z80/` a `src/nucleos/z80/` ([Sunset #8](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/8)), sin cambiar un byte, y Simpsons lo adoptó ([Simpsons #15](https://github.com/Xalcker/simpsons-arcade-recomp/pull/15)) quitando su Z80 propio, su recompilador de Z80 (`zrecomp.cpp`, `zruntime.c`) y la validación bloque a bloque del Z80: el Z80 corre solo interpretado, como en Sunset, sin coste medible. El cambio de comportamiento observable era el de los 3 T de `LD (IX+d),n` (con el chip como referencia: el común pasa 1 601 000 de las 1 604 000 SingleStepTests, y solo falla el orden de las escrituras de `EX (SP),HL`, y el de Simpsons, el 69,31 %); lo medido está en «Z80 común en Simpsons».
2. **Sonido común:** una sola copia de la síntesis del YM2151, y los temporizadores, el ocupado y el reparto de tiempo del Z80 de `ss_sonido.c` para los dos. Aquí se esperaba que el Z80 de Simpsons se acercara a MAME, y el Z80 común **no lo hizo** (ver «Z80 común en Simpsons»): la divergencia está en el modelo de tiempo de la placa. Las rutas de mezcla (ganancia por chip, por salida y por lado, que en MAME son datos de cada juego, con casos mono, solo un chip y canales invertidos; ver «Mezcla de Sunset Riders») pasan al descriptor de la fase 4.
3. **K053260 común:** hecho el 20 de diciembre de 2026 en [`nucleos/k053260/`](../nucleos/k053260/PROCEDENCIA.md): la copia de Sunset (ver «K053260») con el tamaño de la ROM como parámetro y la dirección de 21 bits. Con 300 escenarios por modo da muestras, estado de las voces y lecturas de la ROM idénticos a los de las copias de los dos juegos
   (la de Sunset, incluida la estructura entera, y la de Simpsons posterior a #12), y con la de Simpsons anterior a #12 da diferencias. **Sunset ya lo adoptó** ([Sunset #7](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/7), copia sin cambios en su repo; con sus ROM, el volcado por cuadro y el audio de `ssrun` salen idénticos byte a byte y `ctest` pasa 12 de 12); **Simpsons también** ([Simpsons #14](https://github.com/Xalcker/simpsons-arcade-recomp/pull/14)): un adaptador (`src/sound/k053260.c`) sobre el núcleo que conserva su API, los puertos con la CPU principal y la ROM, comparado con su copia propia de antes con `tools/inventario/k053260_adaptador.py` (idénticos en cada lectura, muestra, puerto, tecla, modo y voz); con sus ROM, el volcado por cuadro, el vídeo y el audio de 71 s salen idénticos byte a byte, y guardar, cargar y rebobinar el estado funcionan. Lo único que cambia es el estado guardado (16 bytes más, firma `SIMPSST2`), así que las huellas de estado se fijaron de nuevo (ver «Referencias actuales de Simpsons» de `PLAN.md`). Los latches y el NMI siguen en cada juego.
4. **EEPROM común:** la ER5911 de Sunset entró a [`nucleos/er5911/`](../nucleos/er5911/PROCEDENCIA.md) (20 de diciembre de 2026, copia sin cambios con su procedencia y pruebas) y la usa TMNT2. Simpsons tiene otra EEPROM (`src/machine/eeprom.c` y `eeprom.h` en su repo), que no se comparó con esta.
5. **68000:** nada que unificar mientras sea un solo juego, y ya está validado (100 % de las SingleStepTests). **Ya entró a `nucleos/m68k/`** (20 de diciembre de 2026), como el Z80, desde `shared/` y con el guardia de `M68K_INL` de Sunset como parche anotado (no es de retrorecomp todavía). **Sunset ya lo adoptó** ([Sunset #9](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/9)): movió su `src/cpu/m68k/` a `src/nucleos/m68k/` sin cambiar un byte; con sus ROM, `ctest` pasa 12 de 12 y el volcado por cuadro y el audio de `ssrun` salen idénticos byte a byte. Falta que lo use el primer juego nuevo con 68000 (TMNT2).
6. Cargador, vídeo y estado guardado esperan al descriptor de la fase 4. Los chips de video sueltos ya no: desde el 23 de diciembre de 2026, al dar de alta X-Men, el K052109, el K053246/7 y el K053251 están en [`nucleos/`](../nucleos/k052109/PROCEDENCIA.md), usados por Simpsons y por la placa konami-tmnt2. **Vídeo Konami (K052109, K053244/K053245 y K053251)** (desde el 23 de diciembre de 2026, con el resto de la placa, en [`placas/konami-tmnt2/`](../placas/konami-tmnt2/)): Sunset Riders y TMNT2 comparten el dibujo (en MAME, `tmnt2_state` hereda de `ssriders_state`), y el de TMNT2 (`juegos/tmnt2/src/tmnt2_video.c`, 20 de diciembre de 2026) es el de Sunset con las ROM y el área visible de la otra placa y un arreglo del muestreo de los sprites con zoom y volteo (que Sunset todavía no tiene). Es el siguiente candidato a núcleo común: lo que cambia entre las dos placas es una tabla de ROM, el origen de la imagen y su ancho, y un adaptador que le dé al dibujo el estado de la placa.

## Lo que queda sin medir

- El 3 % de nivel que sobra en el audio de Simpsons con la mezcla de MAME (del 2,3 % al 4,1 % según el lado y la mezcla) y 1 dB en 8 kHz; y el cociente por segundo, que sigue entre 0,78 y 1,22 (percentiles 10 y 90), probablemente por la alineación del YM2151 de Simpsons con el de MAME. No se aisló.
- Qué salidas SH1, SH2 y TIM2 del K053260 usan los juegos.
- El audio de TMNT2 (su mezcla se leyó y las ROM ya están en el equipo, pero todavía no hay un TMNT2 recompilado con el que compararlo) y el TMNT original de `tmnt.cpp`, que no se leyó; y el ADPCM del K053260 no se ejerce en Sunset, así que solo Simpsons lo usa y solo se comprobó por lectura del código de MAME.
- El orden de los accesos al bus del 68000 dentro de una instrucción, en lo que falta (`RTE`, `RTR`, `CHK`, `TRAPV` y `TAS`; 96,87 % con `--bus`), si el hardware de alguno de los dos juegos lo llega a necesitar; y pruebas del estilo SingleStepTests para el Konami 053248.
- Un comprobador de procedencia de `nucleos/` contra retrorecomp (hoy cada núcleo comprueba el suyo).
- La causa de que Simpsons no siga a MAME desde el arranque: el Z80 común no la quita (ver «Z80 común en Simpsons»), así que queda en el modelo de tiempo de la placa (no se probó cada candidato por separado).
- El comportamiento del vídeo (K052109, K053251, sprites) entre las dos copias, la EEPROM con un arnés y la síntesis del YM2151 contra ymfm.
- Las copias de los núcleos que llevan `GENRecomp`, `NEORecomp` y los otros recompiladores públicos (en `noche/`), más antiguas que el núcleo común.

## Cómo reproducirlo

Con `clang` en el PATH y las rutas de los dos repos (nada se modifica en ellos; todo se compila en una carpeta temporal):

```powershell
python tools/inventario/z80_diff.py --simpsons C:\ruta\simpsons --sunset C:\ruta\sunsetriders-arcade-recomp
python tools/inventario/k053260_variantes.py --simpsons C:\ruta\simpsons --sunset C:\ruta\sunsetriders-arcade-recomp
python tools/inventario/z80_sst.py --sst C:\ruta\retrorecomp\neo\testroms\z80\v1 --simpsons C:\ruta\simpsons --sunset C:\ruta\sunsetriders-arcade-recomp
python tools/inventario/z80_sst.py --sst C:\ruta\retrorecomp\neo\testroms\z80\v1 --nucleo nucleos/z80
python tools/inventario/m68k_sst.py --sst C:\ruta\retrorecomp\neo\testroms\680x0\68000\v1 --sunset C:\ruta\sunsetriders-arcade-recomp --modo recomp
python tools/inventario/m68k_sst.py --sst C:\ruta\retrorecomp\neo\testroms\680x0\68000\v1 --nucleo nucleos/m68k
python -m unittest discover -s tools/inventario -p "test_*.py"
```

`z80_diff.py` acepta `--semillas`, `--pruebas`, `--json` y `--ejemplos`; `k053260_variantes.py`, `--escenarios`. Las cifras de arriba son con 4 semillas de 100 000 pruebas y 200 escenarios.
`z80_sst.py` acepta `--archivos` (una subcadena, para correr unas pocas instrucciones), `--json` y `--ejemplos`; `m68k_sst.py`, `--modo interprete|recomp|bus` y `--familias`. Tardan unos 40 s (Z80, 1 604 000 pruebas
por los dos núcleos) y 5 s (68000, por modo).

Las SingleStepTests no se versionan ni se bajan solas: las descarga `make testroms` de retrorecomp (unos 450 MB; los commits que fija `shared/testroms.py` son `ebe1875d…` para el Z80 y `e0d5ece9…` para el 68000), y las de estas mediciones ya estaban en
`neo/testroms` del clon local. Los arneses no modifican ni las pruebas ni los repos de los juegos. `z80_sst.py` necesita el `z80.c` del repo de Simpsons tal como está en `main`, sin instrumentar.
Los contadores de instrucciones de cada juego (tabla de «Qué ejecutan los juegos de verdad») son un parche de unas 20 líneas sobre una copia: en Simpsons, un contador en `z80_exec` (modo `--mode interp`); en Sunset, uno antes
de `z80_step` en `z80_un_paso` de `ss_sonido.c`.

**Audio.** `audio_cmp.c` solo usa la biblioteca estándar de C (el comparador de `tools/oraculo`, `oraculo.py audio`, necesita numpy). Hacen falta las ROM del set `simpsons`, un MAME 0.289 y dos compilaciones del `simpsons-cli` de `simpsons-arcade-recomp` (aquí ya no está), que se compilan con CMake
con `-DSIMPSONS_SETS=simpsons -DSIMPSONS_BUILD_GUI=OFF`. Los WAV de las mediciones se grabaron así:

```powershell
$env:SIMPSONS_DUMP = "C:\ruta\mame_frames.txt"; $env:SIMPSONS_FRAMES = "3600"; $env:SIMPSONS_HASH_EVERY = "0"
mame simpsons -rompath C:\ruta\simpsons-arcade-recomp -wavwrite C:\ruta\mame_audio.wav -autoboot_script tools\mame_frames.lua -video none -nothrottle -skip_gameinfo -nonvram_save
simpsons-cli --rom-dir C:\ruta\simpsons-arcade-recomp\simpsons --mode recomp --frames 4208 --dump-frames C:\ruta\frames.txt --dump-samples 3600 --dump-chips --wav C:\ruta\audio.wav
clang -O2 -o audio_cmp tools/inventario/audio_cmp.c
audio_cmp C:\ruta\mame_audio.wav C:\ruta\main\audio.wav C:\ruta\fix\audio.wav
```

`--frames 4208` hace falta porque sin él `simpsons-cli` se detiene a los 600 fotogramas, y `--dump-samples 3600` corta en la misma entrada a la IRQ que MAME. `audio_cmp` acepta `--desde SEGUNDOS` (para los tramos afectados) y `--detalle`. Los WAV no se versionan.
