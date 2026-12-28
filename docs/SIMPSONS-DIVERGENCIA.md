# Simpsons: por qué el recompilador no coincide con MAME

> **Superado el 26 de diciembre de 2026.** Simpsons se rehízo sobre el chasis común, con los ciclos de su CPU medidos en MAME y la IRQ
> atendida en la instrucción que toca, y ahora coincide con MAME, también en la pila ([ESTADO.md](../juegos/simpsons/ESTADO.md)). Lo que sigue
> explica la versión anterior y se queda como historia.

Cierre de la fase 1 para los [issues 1 a 4](https://github.com/Xalcker/simpsons-arcade-recomp/issues) de
`simpsons-arcade-recomp`, que es privado (sus enlaces solo le abren al autor). Mediciones del 13 de diciembre de 2026, con MAME 0.289 y los emisores v1 de
[`ORACULO.md`](ORACULO.md) (3600 cuadros, mismo recorrido sin entradas). El issue 2 se corrigió y se midió de nuevo el
14 de diciembre de 2026 (ver su sección): el desfase tenía dos causas, no una.

## Resumen

La divergencia **no viene de un error de lógica del juego**. Viene de tres cosas medibles:

1. **Un ciclo de diferencia en `TST` con direccionamiento extendido** (issue 2). MAME lo cuenta con un ciclo más que el
   modelo de ciclos del recompilador. Las rutinas de arranque leen el perro guardián (`TST $1FCA`) 306 711 veces antes
   de la primera IRQ, y 306 711 ciclos son 6,05 fotogramas: casi lo que tarda de más MAME en llegar a la primera IRQ.
2. **La fase del vblank** (issue 2). En MAME el vblank cae en múltiplos exactos del periodo de cuadro desde el arranque;
   en el recompilador caía en la línea 240 de cada cuadro con el primer cuadro empezando en el reset, es decir, 24 líneas
   (4608 ciclos) antes. Quedaba oculta por el contador de fotogramas, que se cuenta distinto en cada lado.
3. **La IRQ cae en otro punto del bucle principal** (issues 1 y 3). Con el reloj desfasado y con una granularidad
   distinta para aceptar interrupciones (por instrucción en MAME y en el intérprete, por bloque en el código
   recompilado), el marco de pila de la IRQ y las subrutinas interrumpidas son otros. Eso mueve unos 4 a 40 bytes de la
   cima de la pila (`0x5DB0–0x5DFF`) y deja distinto el hash de toda la RAM en **cada** cuadro.

Fuera de esa zona, la RAM de trabajo coincide con MAME: **2962 de 3000 cuadros (98,7 %)** tienen idénticos los bytes
`0x4000–0x5DAF`. La RAM completa no coincide en ninguno de los 3000. Las lecturas de entradas y del perro guardián, y las
escrituras de sonido, son idénticas en valor y cuadro (salvo tres eventos pegados a una frontera de IRQ).

Por eso los emisores de Simpsons llevan ahora una tercera región, `ram_sin_pila` (`0x4000–0x5DAF`): es la que dice si el
estado del juego coincide, y el comparador la muestra aparte.

| Comparación (3600 cuadros) | `ram` | `zram` | `ram_sin_pila` |
|---|---|---|---|
| MAME contra recompilador | distinta en 3600, desde el cuadro 1 | distinta en 3600, desde el 1 | distinta en 38, desde el 6 |
| MAME contra intérprete | distinta en 3600, desde el 1 | distinta en 3600, desde el 1 | distinta en 27, desde el 6 |
| Intérprete contra recompilador | distinta en 3279, desde el 2 | distinta en 2, desde el 2691 | distinta en 25, desde el 8 |

## Issue 4: ¿mismo estado inicial? Sí

- MAME no tiene interruptores DIP en `simpsons` (`mame -listxml simpsons` no lista ninguno): los ajustes viven en la
  EEPROM.
- La EEPROM que guarda MAME al salir (el juego no llegó a escribirla) es idéntica a la de fábrica
  (`simpsons.12c.nv`) y a la EEPROM por omisión del recompilador: SHA-256
  `9806790b91b501cbb683c030f16e4908a2a3015fa082c5e0cf9de4706f23ec26`.
- Las lecturas completas de `0x1F81` (4809 en 3600 cuadros) y de `0x1FCA` (310 243) son idénticas en valor y en cuadro
  en los dos lados. Antes de la primera IRQ, los dos hacen 306 711 lecturas de `1FCA`, 1209 de `1F81` y 6 de `1FC4`.

## Issue 2: el arranque tarda 6 fotogramas más en MAME

Síntoma: la primera IRQ llega en el fotograma de vídeo 608 en MAME y en el 602 en el recompilador (4208 y 4203
fotogramas en total). Los dos hacen la misma secuencia de accesos hasta ahí.

Medición: con un `install_read_tap` en `0x1FCA` se midieron los ciclos (a 3 MHz) entre lecturas consecutivas del perro
guardián en MAME, y se compararon con la suma de `c->cycles -= N` del código generado para las mismas instrucciones:

| Tramo (direcciones del `TST $1FCA`) | MAME | Recompilador |
|---|---|---|
| Bucle `8DDE–8DE8` (`STX ,U++`, `NOP`, `TST`, `SUBD`, `BNE`) | 21 | 20 |
| Bucle `8DED–8DF4` (`TST`, `SUBD`, `BNE`) | 13 | 12 |
| Bucle `8DFE–8E09` (`TST`, `CMPX ,U++`, `BNE`, `SUBD`, `BNE`) | 23 | 22 |
| Pasada de prueba de RAM `876D` → `8781` (768 vueltas de `CMPA ,U+`, `LBNE`, `LEAX`, `BNE`) | 13 837 | 13 836 |
| Pasada de prueba de RAM `8781` → `876D` (768 vueltas de `STA ,U+`, `LEAX`, `BNE`) | 10 772 | 10 771 |

Siempre falta exactamente un ciclo **por cada `TST $1FCA`**, y nada más: las 768 vueltas de los otros bucles cuentan lo
mismo en los dos lados. `TST` extendido (opcode `0x92`) cuesta 7 ciclos en MAME y 6 en `k_cycles`
(`src/cpu/konami_isa.c`, que se declara «modelo de ciclos aproximado»).

Cuenta: 306 711 lecturas × 1 ciclo = 306 711 ciclos; un fotograma son 264 líneas × 192 ciclos = 50 688. Da 6,05
fotogramas, y el retraso observado es 6. (Se midieron los ciclos de las primeras 40 000 lecturas, que salen de cinco
`TST`; se da por hecho que las 306 711 son del mismo tipo, y el resultado de la copia de comprobación lo respalda.)

Primera comprobación (13 de diciembre, en una copia fuera del repo): sumar un ciclo al opcode `0x92` en `k_cycles` y
regenerar el código llevó el total del recompilador de 4203 a 4209 fotogramas (MAME: 4208), y se atribuyó el fotograma de
más a que el cambio tocaba todos los modos de `TST`. **Esa explicación era errónea**: con el ciclo solo en el modo
extendido sobra el mismo fotograma.

Corrección (14 de diciembre de 2026, [Simpsons #11](https://github.com/Xalcker/simpsons-arcade-recomp/pull/11), fusionado).
Medidos en ciclos de 3 MHz desde el arranque, no en fotogramas: con el ciclo extra del `TST` extendido, la primera IRQ del
recompilador cae en `30 864 404` y la de MAME en `30 869 012`, 4608 ciclos (24 líneas exactas) más tarde. Ese resto no es
de `TST`: es la fase del vblank (MAME: `30 869 012` mod 50 688 = 20, línea 0; recompilador: línea 240). El arreglo hace
que el primer cuadro empiece 24 líneas antes de su línea 0, solo con CPU y sonido. Con los dos cambios, en 3600 IRQ medidas
cada 100 la diferencia de instante con MAME es de 57 ciclos como máximo y no hay deriva (IRQ 1: 1 ciclo; IRQ 3600: 5).

Los pies de los volcados (`# fin cuadros N fotogramas M`) no sirven para comparar los relojes: MAME cuenta
`frame_done` (al empezar el vblank) y el recompilador `frame_no` (al acabar el cuadro), así que difieren en 1 aun con las
IRQ alineadas al ciclo. Las cifras de «608 contra 602» de arriba son de esos contadores.

El desfase no es constante (+1, +5, +7, +6 fotogramas en distintos puntos del arranque) porque las lecturas de `1FCA`
se concentran en esos bucles; fuera de ellos el reloj de los dos lados va igual.

## Issue 1: la RAM y la RAM del Z80 difieren desde el cuadro 1

RAM de trabajo (`0x4000–0x5FFF`), volcada en cada entrada a la IRQ de MAME y del recompilador:

- Las diferencias son de 4 a 42 bytes y casi todas caen en `0x5DB0–0x5DFF`, la cima de la pila: el marco de la IRQ
  (12 bytes: CC, A, B, DP, X, Y, U, PC) y los de las subrutinas interrumpidas.
- La IRQ llega en otro punto. Primeras IRQ (S y PC interrumpido): MAME `5DF2/89C0`, `5DEE/92DA`, `5DF4/89CB`; recompilador
  `5DF4/89CB`, `5DEE/92D1`, `5DF4/89BC`. La profundidad de pila y el PC cambian, y con ellos los bytes apilados.
- En las IRQ muestreadas (1 a 8, 50, 100, 500, 1000 y 3000) solo hay diferencias fuera de la pila en las 6 a 8 (`480E`,
  `48A3`, `48C4`, `48F0–48FF`): un dato en construcción que el juego termina de escribir después.
- Con la corrección de un ciclo del issue 2 el resultado casi no cambia (98,9 % en vez de 98,7 %): el fallo no es solo
  el reloj, sino cualquier diferencia de fase.

RAM del Z80 (`0xF000–0xF7FF`, `zram`): difieren siempre dos bytes, `F3D0` y `F7FE`. `F3D0` cambia unos 8 por cuadro
(se comporta como un contador; fase distinta en cada lado) y `F7FE` es el byte bajo de una dirección de retorno en la
pila del Z80 (`9B` en MAME, `86` en el recompilador): el Z80 está en otro punto de su bucle de espera cuando entra la
IRQ. Más adelante aparecen diferencias periódicas (`F03D`, `F08D`, `F0DD`…, cada `0x50` bytes) que parecen las
estructuras de los canales de sonido. No se investigó más: es temporización del Z80, no del juego.

## Issue 3: el intérprete y el recompilador dan huellas distintas

Con la misma configuración, el intérprete (`--mode interp`) y el recompilador acaban con 4203 fotogramas, mismos eventos
(`R 1f81`, `R 1fc4`, `R 1fca`, `W 1fc6-1fc7`) y `zram` igual salvo dos cuadros. Solo cambia dónde se atiende la IRQ:

| IRQ | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|
| Intérprete (PC interrumpido) | `92D5` | `89D1` | `89C0` | `6072` | `C6CC` | `C8CD` | `C6D1` |
| Recompilador y `validate` | `92D1` | `89BC` | `89C6` | `606E` | `C6C6` | `C8CA` | `C6D9` |

En el código generado, **las nueve direcciones del recompilador que se comprobaron (IRQ 1 a 8 y la 50) son entrada de
bloque**; de las ocho del intérprete (IRQ 2 a 8 y la 50), siete no lo son. Es la hipótesis del issue: `kcpu_run` (`src/cpu/kruntime.c`) llama a `k_check_interrupts` antes de cada
instrucción en el intérprete y antes de cada bloque en el recompilado y en `validate` (que por eso coincide con el
recompilador). La IRQ del recompilador espera al final del bloque en curso.

Resultado: `ram_sin_pila` difiere solo en 25 de 3600 cuadros, y las huellas de estado final difieren porque incluyen la
pila. **No parece un error de recompilación**: en esta corrida (las primeras 100 IRQ), `validate`, que compara cada
bloque con el intérprete, no reportó divergencias.
MAME acepta la IRQ por instrucción, así que el intérprete se acerca algo más (27 cuadros distintos de `ram_sin_pila`
contra 38 del recompilador).

## Qué cierra y qué queda

- **Issue 4:** cerrado. Estado inicial idéntico.
- **Issue 2:** explicado y corregido en [Simpsons #11](https://github.com/Xalcker/simpsons-arcade-recomp/pull/11)
  (fusionado; el issue está cerrado): un ciclo más para `TST` extendido en `k_cycles` y la fase del vblank. Cambia las huellas de referencia
  (ver `PLAN.md`).
- **Issue 1:** acotado a la pila (98,7 % de los cuadros con la RAM de trabajo igual fuera de ella) y a un contador y una
  dirección de retorno del Z80. Cerrarlo del todo exige igualar el punto de entrada de la IRQ, que depende del issue 3.
- **Issue 3:** explicado y acotado (granularidad de la aceptación de IRQ). Una opción es que el intérprete solo acepte
  IRQ en direcciones que sean entrada de bloque; así, intérprete y recompilador deberían dar la misma huella. No se probó.
- **No verificado:** otros ciclos mal contados (solo se midieron los de `TST`); si `TST` con otros modos también cuesta
  uno más; el origen exacto de las diferencias periódicas de `zram`; las 25 diferencias de `ram_sin_pila` entre
  intérprete y recompilador, y las 38 contra MAME (se ven en transiciones de datos, no se rastrearon una a una).
