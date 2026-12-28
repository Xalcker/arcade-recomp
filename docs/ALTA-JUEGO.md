# Alta de un juego

Cómo se agrega un arcade al repo. Es como en MAME: el juego se describe y lo que comparten todos no se vuelve a escribir. El resultado
es siempre el mismo tipo de cosa: una carpeta con la misma forma, una ficha y ocho compuertas cerradas con evidencia contra MAME.

| Documento | Para qué |
|---|---|
| Este | Las reglas, el orden y cuándo está hecha cada cosa |
| [`ESTANDAR.md`](ESTANDAR.md) | Qué forma tiene un juego y quién hace qué |
| [`placas/comun/README.md`](../placas/comun/README.md) | El chasis: cómo se describe una placa |
| [`ORACULO.md`](ORACULO.md) | El volcado con el que se compara con MAME |
| [`LECCIONES.md`](LECCIONES.md) | Lo que costó encontrar en los juegos anteriores, por tema. **Lee la parte de cada compuerta antes de empezarla** |
| [`MUDAR-JUEGO.md`](MUDAR-JUEGO.md) | Traer un juego que ya funciona, o llevar a `placas/` la placa de uno |
| [`FAMILIAS.md`](FAMILIAS.md) | Qué CPU o qué placa conviene hacer después, cómo se hace una CPU nueva y cómo se deja una placa lista para dar de alta sola sus juegos |

## Reglas que no cambian

1. **Nunca se versionan** ROMs, código generado a partir del juego ni su arte. Las ROMs viven fuera del repo.
2. **MAME 0.289 es referencia de datos y comportamiento.** No se copia su código. Cada componente (CPU, chip, cargador) anota su
   procedencia y licencia en la ficha. Código de otro proyecto solo entra con su aviso de licencia.
3. **Finales de línea LF** (CRLF solo en `.bat`, `.cmd` y `.ps1`). Commits con el correo noreply de la cuenta.
4. **Un PR pequeño por compuerta** (o por un grupo corto de compuertas), en una rama aparte. Nunca en `main`. Lo que haya que agregar
   a lo común (`nucleos/`, `placas/`, `frontal/`) va antes, en el suyo.
5. **Cada compuerta se cierra con evidencia:** un comando y su resultado, guardados en `ESTADO.md`. «Se ve bien» no cuenta.
6. **Si una compuerta no se cumple, se acota y se explica** (qué difiere, desde cuándo, por qué) y se anota. Se sigue solo con una
   explicación escrita.
7. **No se descarga nada** (herramientas, ROMs, pruebas) sin pedir permiso con nombre, origen y tamaño.
8. **Antes de escribir un núcleo o un recompilador, se busca si ya hay uno con licencia MIT** que podamos usar. La búsqueda se hace en
   G0, sin esperar a que se pida, y se anota qué se encontró y con qué licencia.
9. **No se copia lo común.** Un chip o una CPU es un solo núcleo en `nucleos/`, y lo que es de toda placa está en `placas/comun/`. Lo
   que falte se agrega ahí, y se comprueba con un juego de cada placa que lo usa que las salidas no cambian («Qué se prueba»).

## Qué necesita el flujo de quien da de alta el juego

En este documento, en las fichas y en los `ESTADO.md` es «el usuario»: quien pide el alta, pone las ROM y revisa el resultado. En los juegos que ya
están es el autor del repo.

- El nombre del set padre en MAME (por ejemplo `ssriders`) y qué clones se quieren soportar.
- Las ROMs en una carpeta fuera del repo (el flujo comprueba CRC y SHA-1 contra `mame -listxml`).
- Al final, jugar y aceptar o rechazar juntas las divergencias «acotadas» que quedaron por aceptar (ver «De corrido»).

Todo lo demás lo hace el flujo y lo deja escrito.

## Primero: qué camino le toca

```powershell
python tools/alta/nuevo_juego.py SET --informe --mame C:\ruta\a\mame.exe
```

No escribe nada. Dice la placa, qué chips ya están en `nucleos/`, cuáles faltan y qué no cabe todavía en el repo. El camino sale de la
CPU principal y del driver de MAME:

| Camino | Cuándo | Qué se escribe | Modelo |
|---|---|---|---|
| **A. Placa existente** | Otros juegos del mismo driver ya comparten una de `placas/` | La tabla de sets (sale de la ficha) y lo que el juego tenga distinto | `juegos/ffight` en CPS1; `juegos/tmnt2` en `konami-tmnt2`; `juegos/ddragon` en `technos-ddragon`; `juegos/puckman` en `namco-pacman` |
| **B. Placa propia** | Un 68000 o un Z80 de un driver que el repo no tiene | La placa: su mapa, sus chips, su vídeo y su mezcla. Lo demás es el chasis | Con un 68000, `juegos/snowbros`; `juegos/xmen` si trae chips de Konami. Con un Z80, `juegos/pengo` |
| **C. La placa está en otro juego** | Un juego la tiene en su propia carpeta | Nada todavía: antes se lleva a `placas/`, en su propio PR ([`MUDAR-JUEGO.md`](MUDAR-JUEGO.md)), y luego es el camino A | `placas/konami-tmnt2`, que se juntó así |
| **D. Sin esqueleto** | La CPU principal es otra | Con una CPU Konami o un 6809, la placa entera sobre el chasis, que ya los admite. Con cualquier otra, antes de escribir se decide con el usuario cómo se corre | `juegos/simpsons`, con una CPU Konami; `juegos/ddragon`, con un 6809 |

Si el informe se equivoca (dos placas distintas que comparten archivo en MAME), el camino se elige con `--placa`.

**Una placa nueva se escribe donde la va a usar el siguiente.** Si el repo todavía no la tiene, el informe dice qué otros juegos salen del mismo
archivo de MAME. Cuando alguno lleva la misma, va en `placas/<fabricante>-<juego>/` desde el principio, con lo que cambia de un juego a otro en
un solo archivo del juego (en `technos-ddragon`, su `dd_juego.h`). Así el segundo es un camino A y no hay que mudar nada.

**«No cabe todavía».** Hoy el repo no admite dos CPU iguales (dos 68000 o dos Z80; ya está medido cómo hacerlo, en
[`placas/comun/README.md`](../placas/comun/README.md#dos-cpu-iguales)), un Z80 con bancos de ROM, más de una pantalla, más de cuatro
jugadores o seis botones, controles que no sean palanca y botones, discos (CHD) ni más de seis CPU y chips de sonido por máquina. Uno de
estos avisos no impide el alta: lo que falta se agrega a lo común antes de la compuerta que lo necesita, en su propio PR. Un clon que no
cabe se deja fuera y se dice en la ficha (en X-Men, los de seis jugadores).

## Crear la carpeta

```powershell
python tools/alta/nuevo_juego.py SET --clones todos --mame C:\ruta\a\mame.exe
```

Escribe `juegos/<id>/` con la ficha y `ESTADO.md` y, en los caminos A y B, el esqueleto con su tabla de sets y su `juego.json`. (La placa
`konami-tmnt2` no tiene plantilla: ahí se parte de la carpeta de `tmnt2`.) Nunca pisa un archivo que ya existe. **El esqueleto compila y
corre desde el primer día,** y se rellena sin que deje de hacerlo. Lo que falta está marcado en su sitio:

```c
/* POR COMPLETAR (G2): el nivel y la línea de cada IRQ, medidos en MAME */
```

El número es la compuerta que lo pide. `validar_juego.py` los lista, y da error si queda uno de una compuerta ya cerrada.

En el camino B, esto es lo que se escribe a mano y cuándo:

| Archivo | Qué pone el juego | |
|---|---|---|
| `tools/regiones.py`, `src/<id>_load.c` | A qué región va cada ROM y cómo entran sus bytes; descifrar o decodificar | G1 |
| `src/<id>_bus.c`, `src/<id>.h` | El mapa de la CPU principal, una fila por zona, y las funciones de sus chips; las memorias de la placa | G1, G2 |
| `src/<id>_maquina.c`, `src/<id>_placa.c` | Relojes, chips, líneas de la pantalla, IRQ y perro guardián; qué pasa en el vblank | G2 |
| `src/<id>_oraculo.c`, `mame/*.lua` | Las regiones que se comparan, iguales en los dos lados; los controles | G2 |
| `tools/<id>recomp.c` | Nada, salvo que el juego arme código en la RAM (`copias`). Con un Z80, además, la tabla de IM 2 y la NMI | G3 |
| `src/<id>_video.c` | El dibujo de la imagen, sobre los chips de `nucleos/` | G4 |
| `src/<id>_sonido.c` (nuevo) | La CPU de sonido, sus chips y la mezcla | G5 |
| `tools/<id>run.c` | La entrada que juega una partida | G6 |
| `src/<id>_estado.c`, `driver.c` | Qué campos no entran en el estado; los botones, las monedas y dónde están los interruptores DIP | G7 |
| `tests/test_<id>.py` | Sus números, sus partidas y las pruebas que solo tenga él | En cada una |

El cargador, el planificador, el volcado, el estado guardado, el programa sin ventana, la ventana, el build y las pruebas de cada
compuerta **no se escriben**. Si a la placa le falta algo de eso, se agrega al chasis.

En el camino A con CPS1 o con la placa de Pac-Man solo hay un archivo de C del juego, `src/<id>_juego.c`: en CPS1, la E/S de cada set (G2) y su
CPS-B y su mapeador (G4); en `namco-pacman`, sus interruptores, sus mandos, los cables cruzados de sus ROM y el vector de su IRQ (G1 y G2). Lo
escribe `placas/<placa>/tools/medir_juego.py`, midiendo cada set en MAME.

## Un juego de CPS1 o de la placa de Pac-Man, solo

```powershell
python tools/alta/auto.py SET --hilos 2 --roms CARPETA --mame C:\ruta\a\mame.exe
```

Hace todo lo anterior, rellena la ficha y el README (`placas/<placa>/tools/completar.py`) y corre las pruebas de las ocho compuertas y
`validar_juego.py`, sin que nadie escriba nada. `CARPETA` contiene la de cada juego. Al terminar da un veredicto por set, como el estado de un
driver en MAME:

| Veredicto | Qué quiere decir |
|---|---|
| **bueno** | Pasó todas las compuertas |
| **imperfecto** | Carga, se recompila y se juega, pero algo no es igual a MAME o una parte del programa la corre el intérprete |
| **no funciona** | No carga, no arranca, no se recompila o no se deja jugar |

`ESTADO.md` queda escrito, con lo primero que difiere en cada compuerta que falló, y `build/auto/<id>.json` trae el informe entero. A partir
de ahí el alta sigue a mano: las causas, el PR y la revisión final son las de siempre. Dos cosas que el comando no sabe:

- **Si la partida avanza.** Comprueba que los mandos cambian la imagen y que la partida es la de MAME, no que se pase un nivel. Eso se mira
  jugando.
- **Los juegos que no caben en la placa.** La placa de CPS1 admite hasta cuatro jugadores, el monitor acostado o de pie, las capas de
  estrellas y la placa de sonido con QSound y EEPROM. La de Pac-Man, una palanca y un botón por jugador, y el mapa de memoria del
  original, con otros 16 KB de ROM o sin ellos. Si el set padre lleva controles, un mapa, un CPS-B o un mapeador que la placa no tiene,
  el comando lo dice y se detiene. Si es un clon, lo deja fuera de la ficha, como «no funciona» y con su motivo en el informe, y sigue
  con los demás.

Para otra placa hace falta su `placas/<placa>/tools/automatico.py`: qué programa mide un juego, cuál rellena su ficha y qué pruebas cierran cada
compuerta. Cómo se llega a eso, y qué dieron los pilotos, está en [`FAMILIAS.md`](FAMILIAS.md#una-familia-que-se-da-de-alta-sola).

## Las compuertas

El orden es fijo. G4 y G5 son independientes entre sí; el resto va en secuencia.

| | Qué se hace | Se acepta cuando |
|---|---|---|
| **G0 Ficha** | El camino, la carpeta y la ficha. Los núcleos que faltan: de dónde salen, con qué licencia, y el permiso si hay que descargar | Los CRC de las ROMs coinciden con MAME y no hay archivos del juego en el repo |
| **G1 CPU y ROM** | Las regiones y el mapa de la CPU principal | Todos los sets cargan (tamaño, CRC-32 y SHA-1); lo que ve cada CPU es, byte a byte, lo de MAME, también donde no hay dispositivo; la CPU corre desde el reset sin excepciones y pasa las SingleStepTests (el 68000, con la cabecera de esta placa) |
| **G2 Arranque** | E/S, monedas, EEPROM, IRQ, perro guardián y el volcado del oráculo | Mismo estado inicial y mismos ciclos que MAME (abajo); el volcado de cada set es igual, o lo que difiere está explicado |
| **G3 Recompilación** | El `M68kGenPlaca` o el `Z80GenPlaca` | Intérprete y recompilado dan el mismo volcado, el mismo audio y las IRQ en los mismos ciclos, con 0 instrucciones interpretadas, en todos los sets |
| **G4 Vídeo** | Chips de vídeo, paleta, sombras | Las capturas de cada set son idénticas píxel a píxel, también un fotograma tras otro en el arranque, o la diferencia está acotada |
| **G5 Sonido** | CPU de sonido, chips y mezcla | Las mismas escrituras a los chips, en orden y valor, y el WAV igual muestra a muestra. Si no se puede, dentro de lo medido en Sunset: correlación mediana de 0,96 y nivel de 1,01 |
| **G6 Partida** | La entrada que juega de verdad, con todos los sets y jugadores; los récords | El primer nivel se pasa y la partida es la de MAME, también una de 30 000 fotogramas en todos los sets (abajo); no hay reinicios del perro guardián; el recompilado la juega sin el intérprete |
| **G7 Cierre** | Estado guardado, `driver.c`, README | Cargar un estado da lo mismo que seguir; el juego aparece en [`arcade`](../arcade/README.md), se prepara y se abre desde ahí (`arcade --preparar <id>` y `arcade <id>`) |

**G2 empieza por el estado inicial:** EEPROM o NVRAM idénticas, interruptores DIP iguales y las mismas lecturas de arranque. Si eso
difiere, el resto de la comparación no significa nada. **Después, los ciclos:** en cuál cae cada IRQ y cada toque del perro guardián
(`mame/medir_tiempos.lua` contra `<id>run --medir-irq` y `--medir-wd`). El modelo de ciclos no se acepta sin esa medida.

**G6 termina con una partida larga contra MAME,** de casi nueve minutos, con el volcado y el audio de todos los sets. En Snow Bros y en Double
Dragon encontró errores que 12 000 fotogramas no enseñaban (una escritura al chip de sonido en la muestra de al lado, en el segundo 485). La
batería no la repite: se corre una vez y su resultado va en la fila.

```powershell
$env:CUADROS_PARTIDA = '30000'
```

```powershell
python -m unittest discover -s juegos/mijuego/tests -k las_partidas_son -v
```

### Cómo se trabaja cada una

Cada compuerta corre todas sus pruebas y las de lo que cambió antes de cerrarse. (Con Pengo se probó correrlas una sola vez, después de G7, y el
26 de diciembre de 2026 se volvió a esto. Desde el 27, la batería entera, con todos los juegos, corre solo cuando se pide.)

**Las pruebas, solo al final, si se pide al dar el alta** (como con Double Dragon II). Entonces G1 a G7 se escriben seguidas en una rama, con la
medida corta de cada una: el set padre contra MAME. Las pruebas completas, la partida larga, el validador y las de lo que cambió corren una sola
vez, con todo escrito, y nada entra a `main` hasta que pasan. Conviene cuando la placa ya está y el juego cambia poco: con una placa nueva, un error de G2
se arrastra hasta G7.

1. En `ESTADO.md`, la compuerta pasa a `en curso`. **Eso activa sus pruebas:** las de una compuerta `pendiente` se saltan.
2. Se lee su parte de [`LECCIONES.md`](LECCIONES.md) y se rellenan sus `POR COMPLETAR (Gn)`, con datos medidos, nunca inventados.
3. Se corren las pruebas del juego con las ROM y MAME, con todos los sets. En el camino B, las de todas las compuertas ya vienen hechas
   ([`compuertas.py`](../placas/comun/tests/compuertas.py)), y `-k g2` corre solo las de una:

   ```powershell
   $env:MIJUEGO_ROMS = 'C:\ruta\a\roms\mijuego'
   ```

   ```powershell
   $env:MAME_EXE = 'C:\ruta\a\mame.exe'
   ```

   ```powershell
   python -m unittest discover -s juegos/mijuego/tests -k g2 -v
   ```

   `SST_M68K` es la carpeta de las SingleStepTests. En CPS1, las comparaciones con MAME están en `placas/cps1/tests/` y toman el juego
   solas, con `CPS1_ROMS` (la carpeta que contiene la de cada juego); en `juegos/<id>/tests/` queda su partida (G6), como en `ffight`.
   Mientras se escribe la compuerta, `SOLO_PADRE=1` deja fuera los clones y tarda uno o dos minutos. Con ella puesta no se cierra ninguna,
   y `tools/pruebas.py` no corre. Si algo de una compuerta anterior no cuadra con MAME, se arregla antes de seguir: en Pengo, lo que faltaba
   en G2 (tres ciclos en una IRQ) dejaba mal todo lo demás.
4. El validador, sin errores:

   ```powershell
   python tools/alta/validar_juego.py juegos/mijuego --roms C:\ruta\a\roms\mijuego --mame C:\ruta\a\mame.exe
   ```

5. Las pruebas de lo que cambió, `uv run python tools/pruebas.py`, con las variables de ROM y MAME: es la que dice si un cambio común alteró otro juego.
   Qué juegos elige está en «Qué se prueba», abajo.
6. La fila en `ESTADO.md`, el PR y la siguiente. En el mismo commit van los `juegos/<id>/comparado.json` que esa corrida haya escrito («Los
   pendientes», abajo).

**Se comparan todos los sets, no solo el padre.** Ahí han salido los puertos cambiados de los piratas, los sets sin botón Start y el
código que solo ejecuta un clon.

**Si en G3 algo queda al intérprete,** primero se mira por dónde se llega ahí: casi siempre es una tabla que el análisis leyó mal, y se
arregla en `nucleos/m68k_gen` o `nucleos/z80_gen`, sin direcciones fijas. Lo que el análisis no puede saber lo cubre la traza de una partida: el set se
anota en `CON_TRAZA`, en su prueba, y se valida con otra semilla.

### De corrido: cuándo se fusiona y cuándo se para

Las compuertas se corren una tras otra sin pedir confirmación (decidido el 22 de diciembre de 2026). Cada una lleva su rama y su PR;
se hace commit, push y fusión a `main`, y se sigue con la siguiente, cuando:

- cumple su «Se acepta cuando», o queda «acotada» sin caer en ninguna de las paradas de abajo;
- `validar_juego.py` no da errores;
- `uv run python tools/pruebas.py` pasa, con las variables de ROM y MAME definidas (sin ellas se salta las pruebas que las piden y no se ve si
  un cambio común alteró otro juego).

**Qué se prueba.** `tools/pruebas.py` mira qué archivos cambiaron desde que la rama salió de `origin/main` y corre las pruebas cortas y los juegos
que eso pide. Los demás no corren, y al final dice cuáles quedan pendientes. En una rama apilada, `--cambios RAMA` cuenta desde la de abajo, si esa ya se probó:

| Qué cambió | Qué corre, además de lo corto |
|---|---|
| Un juego | Ese juego, con todos sus sets, y su compilación |
| Lo que comparten varios: un núcleo, una placa, `placas/comun`, una herramienta o prueba común, cómo se compila o la ventana | Un juego de cada placa que lo usa: uno que ya esté elegido o, si no hay, el que lleva menos sets |
| Un documento, una plantilla o el propio `tools/pruebas.py` | Nada más |

Un cambio en CPS1 prueba un juego y no los 23; uno en el 68000, 4 y no 27; uno en `placas/comun/src`, 8 y no los 41 (decidido el 27 de diciembre
de 2026). **Lo que se deja de ver:** si lo compartido rompió un juego que no se eligió, no se sabe hasta que se compare ese. Si el cambio es para
unos juegos en concreto, corre también las pruebas de esos.

**Los pendientes.** Cuando un juego pasa sus pruebas y todos sus sets corrieron en MAME, `tools/pruebas.py` anota la huella de su código en
`juegos/<id>/comparado.json`, con el commit, la fecha y lo que tardó. Entra en ella lo que el juego lleva dentro (su carpeta, su placa, sus núcleos y
`placas/comun/src`), pero no los documentos, las herramientas, las pruebas comunes ni la ventana. Si algo de eso cambia, el juego queda pendiente hasta que se compare otra
vez. Cuáles son, sin correr nada:

```powershell
uv run python tools/pruebas.py --pendientes
```

Con `--minutos` los compara de uno en uno, empezando por el que lleva más tiempo pendiente, y no empieza uno que ya no cabe por lo que tardó la última
vez. Pide las mismas variables de ROM y MAME, no hace falta para cerrar una compuerta y corre cuando lo pides:

```powershell
uv run python tools/pruebas.py --pendientes --minutos 60
```

**La batería entera** es `uv run python tools/pruebas.py --todo`, y corre solo cuando la pides. Compara con MAME todos los sets de todos los juegos,
tarda horas y no hace falta para cerrar una compuerta.

**Qué corrida sirve.** Una corrida vale para una compuerta si el árbol probado tiene su mismo código, es decir, si `git diff` entre los dos solo
muestra `ESTADO.md` o la ficha sin cambios en la tabla de ROM; la fila dice sobre qué árbol fue. Así, una compuerta que solo escribe su evidencia no pide otra corrida.
Para seguir trabajando mientras corre, se prueba una copia del árbol (`git archive RAMA`); dos copias pueden correr a la vez.

**No repetir lo que ya hizo MAME.** Con la misma entrada, MAME siempre deja lo mismo. Con `MAME_GUARDADO`, una carpeta de un disco con espacio, cada
corrida se guarda y las siguientes iguales la toman de ahí:

```powershell
$env:MAME_GUARDADO = 'D:\ruta\con\espacio'
```

MAME vuelve a correr si cambia algo de lo que depende su salida: el propio MAME, las ROM, el guion de Lua o los que carga, una opción, una variable o un
archivo que recibe ([`mame_guardado.py`](../placas/comun/tests/mame_guardado.py)). Lo nuestro se compila, corre y se compara siempre, así que una corrida
con lo guardado cierra una compuerta igual que otra. Cada carpeta de pruebas dice al final cuántas corridas de MAME tomó de ahí y cuántas fueron nuevas.
Para que MAME corra otra vez, se quita la variable o se borra la carpeta del set. Lleva datos del juego: no va en el repo.

**Solo se para a preguntarle al usuario si:**

- una diferencia toca el estado del juego, la imagen o el audio fuera de tolerancia (en audio, las cifras de G5);
- hay que descargar algo;
- un cambio en `nucleos/`, `placas/` o `frontal/` altera las salidas de otro juego;
- entraría código GPL u otra licencia restrictiva.

Antes de acotar una diferencia se prueban los arreglos ya conocidos, que están en [`LECCIONES.md`](LECCIONES.md). Lo que quede acotado sin
preguntar, como una diferencia que solo está en la pila, lleva «por aceptar» en la última columna de `ESTADO.md`.

Al final hay una sola revisión del usuario: juega (sonido y mando) y acepta o rechaza juntas las que estén por aceptar.

## La ficha

`juegos/<id>/ficha.md` es la fuente única: de ella salen la tabla de sets en C y `juego.json`
(`python placas/comun/tools/sets_desde_ficha.py <id>`), y las pruebas comparan con ella la máquina, los relojes y los tiempos. De MAME
salen los sets con sus ROMs, los chips y sus relojes, la pantalla, las entradas, los DIP y la EEPROM. Lo que MAME no sabe queda como
`POR COMPLETAR`.

| Campo | Contenido | Completo en |
|---|---|---|
| `id` | Nombre corto en minúsculas (`simpsons`, `ssriders`), el del set padre | G0 |
| Sets | Padre y clones soportados, con CRC-32 y SHA-1 de cada archivo | G0 |
| CPU principal | Modelo, reloj, mapa de memoria, vector y nivel de la IRQ de vídeo | G1 |
| CPU de sonido y chips | Modelo y reloj de cada uno (Z80, YM2151, K053260…) | G1 |
| Procedencia | Para cada núcleo o chip: de dónde sale, licencia, versión fijada | G1 |
| Vídeo | Reloj de píxel, tamaño total y visible, líneas por fotograma, una línea por cada IRQ y el perro guardián | G2 |
| Almacenamiento | EEPROM o NVRAM (tamaño, imagen de fábrica) y la tabla de interruptores DIP, que escribe la herramienta desde MAME (`tools/alta/dips.py`): de ella sale la página del menú | G2 |
| Entradas | Jugadores, monedas, servicio, y qué entrada de prueba usa el oráculo | G2 |
| Cuadro del oráculo | Qué IRQ es el cuadro y dónde se toma la muestra (ver `ORACULO.md`) | G2 |
| Regiones del oráculo | RAM de trabajo, RAM sin la cima de la pila (un tramo por lado si la pila queda en medio), RAM del Z80, y las de vídeo que apliquen | G2 |

## El oráculo

El detalle está en [`ORACULO.md`](ORACULO.md). Para que dos juegos nunca se comparen con criterios distintos:

- **Cuadro** = entrada a la IRQ de la CPU principal, con la muestra tomada con el contexto ya apilado.
- **Una región sin la cima de la pila.** La IRQ entra en puntos distintos del bucle principal y la pila difiere aunque el juego esté
  igual. Cómo se encuentra la pila está en [`LECCIONES.md`](LECCIONES.md#comparar-con-mame).
- **Mismo orden:** primero el recompilado contra el intérprete del propio juego, que debe dar lo mismo, y después contra MAME.
- **Determinismo:** dos corridas con la misma entrada dan el mismo archivo.
- **Mismas opciones en todos:** `<id>run --ayuda` las dice.

## Las herramientas

De `tools/alta/`, solo con la biblioteca estándar de Python 3.8 o posterior (Windows y macOS). MAME se busca en `--mame`, en la variable
`MAME_EXE` o en el PATH; con `--xml ARCHIVO` se usa un `mame -listxml` guardado.

- **`nuevo_juego.py`** empieza el alta: el informe, la ficha y el esqueleto. `--clones todos` toma los del mismo hardware que el padre
  (los bootlegs con otros chips no entran) y `--clones a,b`, una lista; sin `--clones` solo dice cuáles hay.
- **`auto.py`** da de alta un juego entero de una placa que sabe medirse sola (hoy, CPS1) y dice cómo quedó. No toca los hechos a mano.
- **`ficha_desde_mame.py`** escribe solo la ficha y `ESTADO.md`.
- **`familias.py`** cuenta qué CPU y qué placas abren más juegos: las tablas de [`FAMILIAS.md`](FAMILIAS.md).
- **`validar_juego.py`** revisa la carpeta: la ficha y lo que cada compuerta cerrada exige en ella; que `ESTADO.md` tenga las ocho
  compuertas en orden, con evidencia, fecha y PR en las cerradas; que el código se apoye en lo común y no abra ventanas; que no quede un
  `POR COMPLETAR (Gn)` vencido; que lo generado esté al día; y que no haya ROMs, código generado ni arte. Con `--roms` compara las ROMs en
  disco (carpeta plana, por set o en `.zip`); con `--mame` o `--xml`, la ficha contra MAME; con `--volcado`, las regiones de un volcado.
  Sale con 0 sin errores (puede haber avisos), 1 con errores y 2 si se usa mal. No corre los comandos que `ESTADO.md` da como evidencia.

**Regla:** una compuerta no se marca `hecha` o `acotada` si `validar_juego.py` da errores.

## ESTADO.md (plantilla)

Un archivo por juego, `juegos/<id>/ESTADO.md`. Una fila por compuerta.

```
| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | ... | | | |
| G1 CPU y ROM | en curso | | | | |
```

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada por el usuario o «por aceptar» hasta la
revisión final). La evidencia se escribe al cerrar la compuerta, no antes: así dos ramas seguidas no chocan en este archivo.
