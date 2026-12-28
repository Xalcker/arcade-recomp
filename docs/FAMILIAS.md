# CPU y familias de placas

Qué conviene hacer antes para que agregar un juego cueste poco. [`ALTA-JUEGO.md`](ALTA-JUEGO.md) dice cómo se da de alta uno; esto, cómo elegir la
siguiente CPU o la siguiente placa y cómo dejarlas listas para que sus juegos entren solos, como los de CPS1.

**En corto:** se elige por familia de placa, no por CPU. Una CPU se escribe una vez y la usan muchas placas, pero no trae ningún juego por sí sola.
Una placa pide más trabajo y abre todos los suyos: con la de CPS1 hecha, un juego nuevo es un comando y unos archivos que se escriben solos.

## Qué hay y qué falta

Las tablas las escribe `tools/alta/familias.py` con lo que dice MAME 0.289 y lo que hay en `nucleos/` y en `juegos/`. No se editan a mano:

```powershell
python tools/alta/familias.py --escribir --mame C:\ruta\a\mame.exe
```

<!-- total -->
3273 juegos; 1711 con todas sus CPU en el repo y, de esos, 524 con dos o más de la principal.
<!-- /total -->

Un juego cuenta si es un padre que MAME da por jugable, con monedas y controles de arcade. Quedan fuera los pinballs, las tragamonedas, los de mahjong y
los de solo botones.

### Por CPU

Primero las que ya están y luego las diez que más juegos completan, una tras otra. Un juego está completo cuando tiene **todas** sus CPU, también
las de sonido y las de protección.

<!-- cpu -->
| Familia | En el repo | Juegos que la llevan | Como principal | Juegos con todas sus CPU, sumando las de arriba |
|---|---|---|---|---|
| Z80 | recompilador | 1740 | 831 | 613 (18.7 %) |
| 68000 / 68010 | recompilador | 1297 | 1138 | 1475 (45.1 %) |
| 6809 / 6309 / Konami | recompilador | 295 | 207 | 1618 (49.4 %) |
| 6800 / 6803 / HD6301 | intérprete | 105 | 12 | 1711 (52.3 %) |
| 6502 y variantes | no | 358 | 198 | 1972 (60.3 %) |
| 8086 / NEC V20 a V53 | no | 103 | 76 | 2058 (62.9 %) |
| 8080 / 8085 | no | 98 | 90 | 2143 (65.5 %) |
| MCS-48 | no | 93 | 0 | 2230 (68.1 %) |
| PlayStation (MIPS I) | no | 155 | 154 | 2311 (70.6 %) |
| MCS-51 | no | 114 | 0 | 2389 (73.0 %) |
| 6805 | no | 70 | 0 | 2456 (75.0 %) |
| 68020 a 68040 | no | 143 | 143 | 2501 (76.4 %) |
| ES5510 | no | 46 | 0 | 2542 (77.7 %) |
| NEC V60 / V70 | no | 48 | 48 | 2582 (78.9 %) |
<!-- /cpu -->

Es un techo, no una promesa. «En el repo» quiere decir que hay un núcleo de esa familia, no que corra a todos sus parientes: un 6800 o un 6803 no cuentan
los ciclos como el HD6301, el modo nativo del 6309 no está y un 68010 no se ha comprobado. Las CPU cifradas también cuentan como cubiertas.

### Por placa

Los archivos de MAME con más juegos cuyas CPU ya están:

<!-- placas -->
| Archivo de MAME | Juegos | Con sus CPU ya en el repo | De esos, llevan dos de la principal | Dados de alta |
|---|---|---|---|---|
| `snk/neogeo.cpp` | 158 | 158 | 0 | - |
| `galaxian/galaxian.cpp` | 49 | 47 | 22 | - |
| `capcom/cps2.cpp` | 39 | 39 | 0 | - |
| `capcom/cps1.cpp` | 33 | 33 | 0 | 28 |
| `seta/seta.cpp` | 28 | 28 | 0 | - |
| `sega/segas16b.cpp` | 31 | 26 | 0 | - |
| `sega/system1.cpp` | 27 | 24 | 24 | - |
| `bally/balsente.cpp` | 23 | 23 | 0 | - |
| `pacman/pacman.cpp` | 24 | 22 | 0 | 10 |
| `sega/segac2.cpp` | 22 | 22 | 0 | - |
| `namco/namcos1.cpp` | 20 | 20 | 20 | - |
| `snk/snk.cpp` | 20 | 20 | 20 | - |
| `taito/taito_f2.cpp` | 20 | 19 | 0 | - |
| `nmk/nmk16.cpp` | 31 | 17 | 0 | - |
| `williams/williams.cpp` | 17 | 17 | 1 | - |
<!-- /placas -->

Un archivo de MAME no siempre es una sola placa: `galaxian.cpp`, `pacman.cpp` o `nmk16.cpp` reúnen varias. El informe de `nuevo_juego.py` dice qué le
falta a un juego concreto.

## Qué sigue, y en qué orden

1. **Las placas con muchos juegos y CPU conocidas.** Neo Geo y CPS2 llevan un 68000 y un Z80.
   - **Neo Geo** es la que más abre. Los demás chips (el YM2610 y el vídeo) ya están escritos en `neo/` de
     [retrorecomp](https://github.com/Xalcker/retrorecomp), que es MIT y del mismo titular. Falta traerlos y compararlos con MAME. Para que el audio
     salga idéntico quizá convenga portar el YM2610 de MAME (ymfm, BSD-3-Clause), como se hizo con el YM2151.
   - **CPS2** se parece a CPS1 en el vídeo y su sonido (QSound) ya está en `nucleos/`, pero su programa va cifrado.
   - **La familia de Pac-Man** ya entra sola ([lo que dio](#lo-que-dio-el-piloto-de-la-placa-de-pac-man)). A la que más le falta poco es Ms. Pac-Man: su
     placa cambia todo el programa al leer unas direcciones, y eso pide bancos en el bus del Z80 y en su recompilador.
2. **Dos CPU iguales como principales.** No piden un núcleo nuevo y abren más juegos que cualquier CPU de la tabla. Lo que falta está medido y en orden en
   [`placas/comun/README.md`](../placas/comun/README.md#dos-cpu-iguales).
3. **El 6502,** la CPU nueva que más suma. El núcleo de `nes/` de retrorecomp sirve de base; le falta el modo decimal, que la NES no tiene.
4. **Los intérpretes chicos** (MCS-48, MCS-51 y 6805), cuando los pida un juego.

No se hacen las diez CPU por adelantado. Un recompilador sin un juego de verdad no se puede dar por bueno: las tablas de saltos, los bancos y el código
que se arma en la RAM salen en los programas reales, no en las pruebas.

## Una CPU nueva

**1. Buscar antes de escribir.** Es la regla 8 de [`ALTA-JUEGO.md`](ALTA-JUEGO.md#reglas-que-no-cambian): primero en `nucleos/`, luego en retrorecomp y
luego un proyecto MIT. Qué se encontró y por qué no sirvió se anota en la ficha del juego que la pidió (la de
[Double Dragon](../juegos/ddragon/ficha.md) es el ejemplo). Para descargar algo se pide permiso.

**2. ¿Intérprete o recompilador?** Lo dice la columna «Como principal»:

| La CPU | Qué se hace | Ejemplo |
|---|---|---|
| Casi nunca es la principal: sonido, protección o mandos | Solo el intérprete | `nucleos/hd6301`, 375 líneas |
| Es la principal | El intérprete primero y el recompilador encima | `nucleos/m6809` y `nucleos/m6809_gen` |

El intérprete no sobra cuando hay recompilador: corre lo que este no encuentra, y compararlos (`--mode validate`) es lo que dice que el código
recompilado está bien.

**3. La semántica se escribe una sola vez.** Lo que hace cada instrucción va en `<cpu>_ops.h`, y de ahí salen el intérprete y el código generado
(`m68k_ops.h`, `m6809_ops.h`). Así un arreglo llega a los dos, y una prueba de uno sirve para el otro. Si la CPU se parece a otra, lo común se saca a su
carpeta, como `nucleos/familia6809` para el 6809 y la CPU Konami.

**4. Se prueba antes del primer juego, de dos maneras:**

- **Con pruebas públicas, si las hay.** [SingleStepTests](https://github.com/SingleStepTests) trae las del 68000 y el Z80, que ya se usan, y también las del
  6502 y el 65C02, el 8080, el 8086, los NEC V20 y V30, el HuC6280, el R3000 y el SH-4. No hay del 6809, el 6805, el MCS-48 ni el MCS-51.
- **Con un programa inventado, contra MAME.** Recorre todas las instrucciones con datos al azar, se pone en lugar del programa de un juego y se compara
  cada acceso con su ciclo. Así se hizo el HD6301 (`nucleos/hd6301/pruebas/`): 62 009 accesos iguales. Hace falta también cuando hay pruebas públicas: las
  del 68000 no traen instrucciones ilegales, `STOP` ni interrupciones, y en el error de dirección apilan otro PC que MAME.

**5. Se conecta al chasis.** Para que sea la principal:

| Dónde | Qué |
|---|---|
| `nucleos/<cpu>/`, `<cpu>_gen/`, `<cpu>_placa/` | El núcleo, el generador y lo que lo une a una placa, cada uno con su `PROCEDENCIA.md` y sus pruebas |
| `placas/comun/src/cpu_<cpu>.h` | Lo que el planificador y el run piden de la CPU |
| `placas/comun/tests/compuertas.py`, `CPUS` | Cómo se compila y el programa inventado que prueba su código recompilado sin ROM |
| `tools/alta/nuevo_juego.py`, `CHASIS` o `SIN_ESQUELETO` | Que el informe la conozca |
| `tools/alta/familias.py`, `FAMILIAS` | Su carpeta en `nucleos/`, si no es la que ya dice |

Una CPU que no es la principal solo necesita la primera fila, y su nombre en `NUCLEO` de `nuevo_juego.py` si MAME la llama de otra forma.

## Una familia que se da de alta sola

CPS1 y la placa de Pac-Man lo hacen: `tools/alta/auto.py SET` mide el juego en MAME, escribe lo suyo, corre las compuertas y da un veredicto. Para
otra placa se llega así:

1. **Los dos primeros juegos, a mano.** Con uno no se sabe qué es de la placa y qué es del juego; el segundo lo enseña.
2. **Lo que cambia de un juego a otro, en un solo archivo de datos** (`cps1_juego.h` define qué lleva y cada juego lo llena). Si hace falta código por
   juego, la placa todavía no está lista.
3. **Un programa que llene ese archivo midiendo en MAME,** sin leer su código. `medir_juego.py` deja el juego quieto, toca la máquina y mira qué contesta:
   dónde está cada botón, qué registro manda en cada capa, qué ROM va con los bytes al revés. Lo que la placa no sabe hacer es un error que lo nombra,
   nunca un valor supuesto.
4. **Pruebas que no sepan nada del juego.** En uno que nadie ha mirado no se sabe qué byte dice que se pasó un nivel. `test_cps1_automaticos.py` pide otra
   cosa: que los mandos cambien la imagen, que la partida sea la de MAME y que el código recompilado haga lo mismo que el intérprete con una entrada que no
   vio.
5. **`placas/<placa>/tools/automatico.py`,** que junta lo anterior para `auto.py`:

   | Nombre | Qué dice |
   |---|---|
   | `MEDIR`, `COMPLETAR` | El programa que mide y el que rellena la ficha y el README |
   | `PRUEBAS`, `COMPUERTAS` | Dónde están las pruebas, cuáles cierran cada compuerta y cuáles de ellas solo comparan con MAME |
   | `es_automatico(juego)` | Si se puede medir otra vez sin pisar lo que alguien hizo a mano |
   | `leve(texto)` | Si un fallo deja que el juego funcione |
   | `entorno(juego, roms)` | Las variables que piden las pruebas |

6. **Las pruebas completas en los dos juegos hechos a mano, antes del piloto.** Una prueba escrita con un solo juego delante supone cosas de ese juego.
   En la placa de Pac-Man, eso frenó a seis de los ocho que no entraron a la primera.
7. **Un piloto que mida cuántos salen a la primera.** La muestra se fija antes de correr nada, y lo que se arregló gracias a ella no cuenta como acierto.

Vale la pena cuando quedan muchos juegos por entrar. Los tres programas de CPS1 son unas 800 líneas, sin contar las pruebas ni los guiones de MAME: para una placa de tres o
cuatro juegos sale mejor darlos de alta a mano.

### Lo que dio el piloto de CPS1

Diciembre de 2026, contra MAME 0.289:

| Tanda | A la primera | Qué frenó a los demás |
|---|---|---|
| Cinco juegos elegidos antes de empezar | 1 de 5 (Nemo) | El orden de las escrituras del 68000, una región del Z80 más grande, nombres que empiezan con cifra, un chip que no tenemos |
| Los ocho siguientes | 3 de 8 (Dynasty Wars, Magic Sword y Pnickies) | Entre otras cosas, un salto que el recompilador no seguía, el redondeo de una muestra de audio y cuándo parte MAME el turno del Z80 |
| Otros seis, que ya se sabía que pedían ampliar la placa | No cuentan | Tres y cuatro jugadores, monitor de pie, capas de estrellas |
| Los cinco del QSound, que también la pedían | No cuentan | Además de la placa de sonido: una IRQ que llega mientras se reconoce la anterior, la medida de las prioridades, los espejos del botón 3 y seis formas de llegar a una rutina que el recompilador no seguía |

Con lo arreglado entraron 23 juegos, todos iguales a MAME en estado, imagen y audio con los interruptores de fábrica. Quedaron fuera `3wonders` y `ganbare`. Lo que se aprende:

- **Los fallos casi nunca fueron del juego.** Eran de la placa, del núcleo o de la herramienta, así que cada arreglo sirve para los que siguen.
- **La herramienta no quita el trabajo de investigar;** lo deja en lo que nadie había visto. Repetir un alta, recompilar y comparar no piden a nadie.
- **«Bueno» no quiere decir que alguien lo haya jugado.** Las pruebas ven que la partida es la de MAME, no que se pueda terminar.

### Lo que dio el piloto de la placa de Pac-Man

Diciembre de 2026, contra MAME 0.289, con Ponpoko dado de alta a mano para saber qué era de la placa y qué de Pac-Man:

| Tanda | A la primera | Qué frenó a los demás |
|---|---|---|
| Nueve juegos elegidos antes de escribir la herramienta | 1 de 9 (Jump Shot) | A seis, las pruebas: la entrada ya pulsaba en el fotograma 0, dos semillas daban la misma palanca, un espejo del perro guardián sin vigilar y un modo de prueba mudo. A Birdiy, su mapa. A Crush Roller, una protección |

Con lo arreglado, ocho de los nueve entraron en una segunda vuelta desde cero, iguales a MAME en estado, imagen y audio en todos sus sets, con partidas de
30 000 cuadros: Birdiy, Eyes, Jump Shot, Lizard Wizard, Mr. TNT, Naughty Mouse, Pac-Man Plus y Woodpecker. Lo que se aprende:

- **Un acierto bajo no dice que la placa esté mal.** En esos seis, el juego recompilado ya hacía lo mismo que MAME; fallaban las pruebas.
- **Lo que un juego no usa no se ve al mirarlo.** Qué hace cada salida del latch y para dónde se mueven los sprites se miden con programas inventados
  que corren en lugar del juego (`programa_del_latch` y `programa_de_los_sprites`, en `medir_juego.py`).
- **Ocho juegos por unas 1250 líneas,** sin contar las pruebas. A mano, cada uno pedía sobre todo la ficha, los cables cruzados y los mandos, que es lo que
  la herramienta mide en un par de minutos.

De los demás candidatos con el mismo Z80 y el mismo sonido, no caben en la placa, según su mapa y sus lecturas en MAME:

| Juego | Qué le falta a la placa |
|---|---|
| Ms. Pac-Man (`mspacman`) | Cambia todo el programa al leer unas direcciones, de 3 a 7 veces en 6000 cuadros: bancos en el bus y en el recompilador |
| Crush Roller (`crush`) | En ocho de sus doce sets, el padre incluido, los interruptores contestan otra cosa según una protección |
| `bwcasino`, `superabc` | Bancos de programa: el primero cambia de banco cientos de veces por segundo |
| `mspactwin` | Las instrucciones van cifradas aparte de los datos |
| `alibaba`, `clubpacm`, `jrpacman`, `numcrash` | Otro mapa de memoria |
| `bigbucks`, `rocktrv2` | ROM de preguntas o una protección |
| `shootbul` | Se juega con trackball |
