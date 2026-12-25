# Alta de un juego: flujo estándar (v0)

Cómo se agrega un arcade al monorepo para que el resultado sea siempre el mismo tipo de cosa: una ficha, una carpeta con
la misma forma, un oráculo contra MAME y una lista de compuertas con evidencia. Sale de lo que se hizo con Simpsons
(Konami 053248) y Sunset Riders (68000), los dos de Konami y con chips parecidos. **Es v0**: se corrige con el primer juego
nuevo, y mejor si ese juego es de otra familia de hardware (TMNT es de la misma que Sunset, así que prueba poco).

## Reglas que no cambian

1. **Nunca se versionan** ROMs, código generado a partir del juego ni su arte. Las ROMs viven fuera del repo.
2. **MAME 0.289 es referencia de datos y comportamiento.** No se copia su código. Cada componente (CPU, chip, cargador)
   anota su procedencia y licencia en la ficha. Código de otro proyecto solo entra con su aviso de licencia.
3. **Finales de línea LF** (CRLF solo en `.bat`, `.cmd` y `.ps1`). Commits con el correo noreply de la cuenta.
4. **Un PR pequeño por compuerta** (o por un grupo corto de compuertas), en una rama aparte. Nunca en `main`.
5. **Cada compuerta se cierra con evidencia:** un comando y su resultado, guardados en `ESTADO.md`. «Se ve bien» no cuenta.
6. **Si una compuerta no se cumple, se acota y se explica** (qué difiere, desde cuándo, por qué) y se anota. Se sigue solo
   con una explicación escrita, como se hizo con los issues 1 a 4 de Simpsons.
7. **No se descarga nada** (herramientas, ROMs, pruebas) sin pedir permiso con nombre, origen y tamaño.
8. **Antes de escribir un núcleo o un recompilador, se busca si ya hay uno con licencia MIT** que podamos usar. La búsqueda
   se hace al empezar cada alta o mudanza, sin esperar a que se pida, y se anota qué se encontró y con qué licencia.

## Qué necesita el flujo de ti

- El nombre del set padre en MAME (por ejemplo `ssriders`) y qué clones se quieren soportar.
- Las ROMs en una carpeta fuera del repo (el flujo comprueba CRC y SHA-1 contra `mame -listxml`).
- Al final, jugar y aceptar o rechazar juntas las divergencias «acotadas» que quedaron por aceptar (ver «De corrido»).

Todo lo demás lo hace el flujo y lo deja escrito.

## La ficha

Un archivo por juego, `juegos/<id>/ficha.md`, con estos campos. La genera
[`tools/alta/ficha_desde_mame.py`](../tools/alta/ficha_desde_mame.py) desde `mame -listxml` y se verifica en G0. Es la
fuente única: el descriptor de la fase 4 del plan saldrá de aquí.

| Campo | Contenido |
|---|---|
| `id` | Nombre corto en minúsculas (`simpsons`, `ssriders`) |
| Sets | Padre y clones soportados, con CRC-32 y SHA-1 de cada archivo |
| CPU principal | Modelo, reloj, mapa de memoria, vector y nivel de la IRQ de vídeo |
| CPU de sonido y chips | Modelo y reloj de cada uno (Z80, YM2151, K053260…) |
| Vídeo | Reloj de píxel, tamaño total y visible, líneas por fotograma, línea de la IRQ |
| Almacenamiento | EEPROM o NVRAM (tamaño, imagen de fábrica), interruptores DIP si hay |
| Entradas | Jugadores, monedas, servicio, y qué entrada de prueba usa el oráculo |
| Cuadro del oráculo | Qué IRQ es el cuadro y dónde se toma la muestra (ver `ORACULO.md`) |
| Regiones del oráculo | RAM de trabajo, RAM sin la cima de la pila (un tramo por lado si la pila queda en medio), RAM del Z80, y las de vídeo que apliquen |
| Procedencia | Para cada núcleo o chip: de dónde sale, licencia, versión fijada |

**Qué sale solo y qué va a mano.** De MAME salen el `id`, los sets con sus ROMs (CRC-32 y SHA-1), los modelos y relojes de
los chips, la pantalla, las entradas, los DIP y la EEPROM. Lo que MAME no sabe queda como `POR COMPLETAR`: el reloj
efectivo, el mapa de memoria, la IRQ de vídeo, la entrada de prueba, el cuadro y las regiones del oráculo, y la procedencia.

**Cuándo debe estar completo cada campo:** `id` y Sets en G0; CPU principal, CPU de sonido y chips y Procedencia en G1;
Vídeo, Almacenamiento, Entradas, Cuadro del oráculo y Regiones del oráculo en G2. El validador lo exige según las
compuertas que ya estén cerradas en `ESTADO.md`.

## Herramientas

Dos programas de `tools/alta/`, solo con la biblioteca estándar de Python 3.8 o posterior (Windows y macOS):

```powershell
# G0: genera juegos/<id>/ficha.md y juegos/<id>/ESTADO.md (no pisa nada que ya exista)
python tools/alta/ficha_desde_mame.py ssriders --clones todos --carpeta juegos --mame C:\ruta\a\mame.exe

# en cada compuerta: comprueba que la carpeta cumple este documento
python tools/alta/validar_juego.py juegos/ssriders --roms D:\roms\ssriders --mame C:\ruta\a\mame.exe --volcado build\volcado.txt
```

- `ficha_desde_mame.py` elige los clones con `--clones todos` (los del mismo hardware que el padre; los bootlegs con otros
  chips no entran) o con una lista (`--clones a,b`). Sin `--clones` solo lista los disponibles. Con `--xml ARCHIVO` usa un
  `mame -listxml` guardado. MAME se busca en `--mame`, en la variable `MAME_EXE` o en el PATH.
- `validar_juego.py` siempre revisa: que existan `ficha.md` y `ESTADO.md`; que la ficha tenga todos los campos y que lo
  que ya debe estar completo no tenga `POR COMPLETAR`; que cada ROM lleve CRC-32 y SHA-1 bien formados; que `ESTADO.md` tenga
  las ocho compuertas, con evidencia, fecha y PR en las cerradas, y con el orden de dependencias; que no haya ROMs, código
  generado ni arte en la carpeta; y los finales de línea. Con `--roms` compara el CRC-32 y el SHA-1 de las ROMs en disco
  (carpeta plana, por set o en `.zip`); con `--mame` o `--xml`, la ficha contra MAME; con `--volcado`, que un volcado del
  oráculo tenga el juego, el set y las regiones de la ficha. `--estricto` convierte cualquier `POR COMPLETAR` en error.
- Código de salida: 0 sin errores (puede haber avisos), 1 con errores, 2 uso incorrecto.

**Regla:** una compuerta no se marca `hecha` o `acotada` si `validar_juego.py` da errores.

## Compuertas

El orden es fijo. G4 y G5 son independientes entre sí; el resto va en secuencia.

| | Qué se hace | Evidencia | Se acepta cuando |
|---|---|---|---|
| **G0 Ficha** | Ficha, carpeta `juegos/<id>/`, `.gitignore` al día | `validar_juego.py juegos/<id> --roms … --mame …` sin errores | Los CRC de las ROMs coinciden con MAME y no hay archivos del juego en el repo |
| **G1 CPU y ROM** | Cargador de sets; CPU de `nucleos/` con el bus del juego | Prueba de carga de cada set; pruebas de conformidad de la CPU | CRC y SHA-1 de todos los archivos; la CPU pasa su conformidad con este bus |
| **G2 Arranque** | Intérprete que arranca: E/S, monedas, EEPROM, watchdog, IRQ. **Emisor v1 y script de MAME** | `oraculo.py validar` en los dos volcados; `oraculo.py comparar` | Mismo estado inicial (G2.1) y ciclos medidos contra MAME (G2.2); lo que difiere está explicado |
| **G3 Recompilación** | Generador de código; mismo contrato de IRQ que el intérprete | Corrida de prueba con otra semilla: 0 instrucciones interpretadas. Intérprete y recompilado: volcados iguales | Volcados v1 idénticos (o diferencias explicadas) y misma regla para aceptar la IRQ |
| **G4 Vídeo** | Chips de vídeo, paleta, sombras | Capturas de MAME contra las propias, píxel a píxel (en Sunset: `tools/mame/captura.lua` y `comparar.py`) | Los cuadros de referencia son idénticos o la diferencia está acotada y anotada |
| **G5 Sonido** | CPU de sonido y chips | Escrituras a chips: `comparar`. Audio: `oraculo.py audio` | Mismas escrituras en orden y valor; audio con correlación y niveles dentro de lo medido en Sunset (mediana 0,96; nivel 1,01) |
| **G6 Partida** | Todos los sets, jugadores, récords | Corrida larga con entrada de prueba sin reinicios del watchdog | Cada set arranca con su EEPROM y el primer nivel se puede jugar |
| **G7 Cierre** | Guardado de estado, entrada en el launcher, pruebas, README | `python tools/pruebas.py` sin fallos (con el repo público, además el CI verde en Linux y Windows); prueba de guardar y cargar | La carga de un estado da lo mismo que seguir sin cargar; el juego aparece en el launcher |

### De corrido: cuándo se fusiona y cuándo se para

Las compuertas se corren una tras otra sin pedir confirmación (lo decidiste el 22 de diciembre de 2026). Cada una lleva su
rama y su PR; se hace commit, push y fusión a `main`, y se sigue con la siguiente, cuando:

- cumple su «Se acepta cuando», o queda «acotada» sin caer en ninguna de las paradas de abajo;
- `validar_juego.py` no da errores;
- `python tools/pruebas.py` pasa, con las variables de ROM y MAME definidas (sin ellas se salta las pruebas que las piden y
  no se ve si un cambio común alteró otro juego).

**Qué corrida sirve.** Con las ROM de CPS1 y MAME, `tools/pruebas.py` tarda de hora y media a casi tres horas. Una corrida vale
para una compuerta si el árbol probado tiene su mismo código, es decir, si `git diff` entre los dos solo muestra `ESTADO.md` o la
ficha sin cambios en la tabla de ROM; la fila dice sobre qué árbol fue. Así, una compuerta que solo escribe su evidencia no pide
otra corrida. Para seguir trabajando mientras corre, se prueba una copia del árbol (`git archive RAMA`); dos copias pueden correr a
la vez.

**Solo se para a preguntarte si:**

- una diferencia toca el estado del juego, la imagen o el audio fuera de tolerancia (en audio, las cifras de G5);
- hay que descargar algo;
- un cambio en `nucleos/`, `placas/` o `frontal/` altera las salidas de otro juego;
- entraría código GPL u otra licencia restrictiva.

Antes de acotar una diferencia se prueban los arreglos ya conocidos (los apartados «en la práctica»; con un 68000, las tres
cosas de tiempo de «G2 en la práctica (lo que salió con CPS1)»). Lo que quede acotado sin preguntarte, como una diferencia
que solo está en la pila, lleva «por aceptar» en la última columna de `ESTADO.md`. La G7 pide además que
el juego aparezca en [`arcade`](../arcade/README.md), se prepare y se abra desde ahí: `arcade --preparar <id>` y `arcade <id>`.

Al final hay una sola revisión tuya: juegas (sonido y mando) y aceptas o rechazas juntas las que estén por aceptar.

### G1 en la práctica (lo que salió con TMNT2)

- **Dónde va el código del juego:** en `juegos/<id>/`, junto a la ficha: `src/` (la placa, su `m68k_host.h`, el bus y el cargador),
  `tools/` (el comprobador del juego, `tmnt2check`), `tests/` y `mame/` (los scripts de Lua). Usa `nucleos/` directamente, sin
  copiarlos (las copias con procedencia son para juegos que viven en otro repo). El validador solo prohíbe ROMs, código generado y arte.
- **La tabla del cargador es de C y la ficha es la fuente única:** la tabla de tamaños, CRC-32 y SHA-1 se genera desde `ficha.md`, y
  una prueba comprueba, en todos los juegos, que está al día.
- **«Conformidad de la CPU con este bus» se probó de tres maneras:** las SingleStepTests con la cabecera de la placa del juego
  (`m68k_sst.py --nucleo nucleos/m68k --host juegos/<id>/src`), la ROM de la CPU volcada de MAME (`mame/volcar_programa.lua`)
  contra la que carga el juego, byte a byte y en cada set, y unas lecturas de direcciones sin dispositivo en los dos lados.
  Las SingleStepTests no usan el bus del juego (cada prueba lleva su RAM): lo que prueban es que el núcleo y la cabecera de
  la placa son compatibles.
- **MAME con los clones en subcarpetas:** `-rompath "CARPETA_DEL_PADRE;CARPETA_QUE_LA_CONTIENE"` encuentra los clones en
  `CARPETA_DEL_PADRE/<clon>/` y el padre en `CARPETA_QUE_LA_CONTIENE/<padre>/` (la carpeta del padre tiene que llamarse como el set).
- **Lo medido en MAME antes de escribir el bus:** qué se lee donde no hay dispositivo (0 en TMNT2; Sunset lee 0xFF), y cuánto
  de la ventana de ROM tiene datos.
- **El bus de un 68000 es una tabla, no código:** `<juego>_bus.c` define `m68k_mapa` con una fila por zona, en el orden del
  `address_map` de MAME, y las funciones de sus chips (`nucleos/bus/bus.h` explica las filas; `juegos/snowbros/src/snowbros_bus.c`
  es un ejemplo corto). En `CMakeLists.txt` se agrega `bus` a `arcade_nucleos`, y la prueba en C de la placa comprueba que
  `bus_error(&m68k_mapa)` da NULL. El mismo mapa va en el `M68kGenPlaca` del recompilador (G3): una zona que falte en la tabla
  también le falta a él.
- **Lo que no es de la placa ya está hecho:** el cargador, el planificador, el volcado del oráculo, el estado guardado y el programa
  sin ventana son el chasis común, [`placas/comun`](../placas/comun/README.md), y una placa nueva solo se describe. En G1 toca la
  máquina (`<placa>_maquina.c`, con sus líneas y sus IRQ), `regiones.py`, la tabla y el `juego.json` que genera
  `placas/comun/tools/sets_desde_ficha.py`, y un `<placa>_load.c` corto. `plan_placa`, el oráculo y el `run` entran en G2, y el
  estado, en G7. Si a una placa le falta algo, se agrega al chasis: no se copia.

### G2 en la práctica (lo que salió con TMNT2)

- **El programa sin ventana no se escribe:** `<placa>run.c` define `run_placa` (`placas/comun/src/run.h`) y CMake lo arma con
  `arcade_run`. Ya trae `--dump-frames`, `--binarios`, `--medir-irq`, `--mode`, `--trace`, `--wav`, `--png` y los estados. Lo propio
  son las entradas de prueba, qué más se compara en `validate` y las opciones que solo tienen sentido en esa placa.
- **Un volcado de MAME y uno propio por regiones iguales:** `validar_juego.py --volcado` exige que las regiones del volcado sean
  exactamente las de la ficha (ni más ni menos). Cada compuerta declara solo lo que su intérprete ya tiene: en G2, la RAM
  principal, la paleta y la RAM sin contexto; la RAM de sprites va con G4 y la del Z80 con G5.
- **Cómo ubicar lo que depende del punto de la IRQ:** `MAME_BINARIOS=1` en el script de MAME y `--binarios` en el emulador escriben
  la RAM entera en cada entrada a la IRQ; un script de comparación dice qué bytes difieren y en cuántos cuadros. En TMNT2 fueron
  cuatro rangos: la pila de supervisor, el fondo de la pila de usuario y los registros que el manejador de la IRQ guarda con su
  primer `MOVEM.L` (que no son una pila, pero dependen igual de dónde cae la IRQ). Conviene mirar el desensamblado del manejador.
- **El indicador de vblank de un puerto incluye el final:** el bit NVBLK de TMNT2 vale 0 desde la línea de inicio del vblank
  (`vbstart`) hasta la línea `vbend` del cuadro siguiente. Con solo la parte de arriba, 9 de las 64 primeras lecturas del arranque
  salían mal. Lo midió un volcado de las lecturas (`R main … primeras 64`) en el estado inicial.
- **Lo que se lee donde no hay lectura:** 0 (se midió con `read_u16` en MAME), también en las direcciones que solo tienen escritura.
- **G2.2 con el watchdog:** `medir_watchdog.lua` y `--medir-watchdog` comparan el ciclo de cada toque. Los intervalos entre toques
  salen idénticos; el desfase constante (10 ciclos en TMNT2) es que MAME da el tiempo del principio de la instrucción y el
  emulador el del acceso. La entrada a la IRQ se mide con `medir_irq.lua`, pero MAME da su tiempo con la granularidad del bucle de
  espera (decenas de ciclos): sirve para la fase del vblank (que el primer vblank caiga a un periodo del reset) y no para el
  punto exacto, que se ve mejor en el PC que apila.
- **Pruebas de las pruebas:** se cambia a propósito una línea de la E/S, la placa o el núcleo en una copia y se comprueba que las
  pruebas fallan. Una prueba que usa la misma constante que el código (el watchdog con `TMNT2_CICLOS_WATCHDOG`) no detecta que
  la constante esté mal: hay que poner el valor a mano. Y al lanzar una sola prueba con `python -I -m unittest`, el módulo no se
  encuentra y da error, que parece un fallo detectado: usa `discover -s . -p test_x.py -k nombre`.

### G2 en la práctica (lo que salió con CPS1)

- **Tres cosas de tiempo del 68000 que el núcleo no cuenta y que separan de MAME en pocos cuadros:** (1) la IRQ por autovector
  espera al reloj E (dura de 49 a 58 ciclos, no 44); (2) el 68000 decide si la atiende antes de terminar la instrucción, casi
  siempre al pedir la palabra siguiente, y eso cambia de una instrucción a otra (`nucleos/m68k_irq`); (3) `ADDQ.L` y
  `SUBQ.L #,An` duran 8 ciclos en MAME y en el manual, y el núcleo cuenta 6. Con las tres, 3000 IRQ de cada juego caen en el
  mismo ciclo y PC que en MAME y los volcados salen idénticos, pila incluida. Otro juego con un 68000 debe probar las tres antes
  de dar por inevitable una diferencia en el punto de la IRQ. Ya están hechas en `nucleos/m68k_placa/m68k_tiempo.h` y las aplica el
  planificador común: la placa solo pone sus tres campos en su estructura (`juegos/snowbros/src/snowbros_placa.h` es el ejemplo).
- **Comparar todos los sets, no solo el padre:** correr los 81 contra MAME tarda unos minutos y es lo que mostró que los piratas
  con chips sin volcar difieren solo porque MAME rellena el hueco con bytes suyos. Para probarlo se ponen esos mismos bytes en
  nuestra ROM y se compara otra vez.

### G3 en la práctica (lo que salió con TMNT2)

- **Es un port del recompilador del juego anterior, no uno nuevo:** `tmnt2recomp` salió de `ssrecomp` (Sunset),
  que sale de GENRecomp, y comparte con ellos `nucleos/m68k/m68k_recomp.h` y `m68k_ops.h`. Lo propio de cada placa son cuatro
  cosas: lo que el análisis da por una dirección razonable (hoy, el mapa de `nucleos/bus`), los vectores que siembra (los 64 de la
  placa, no los 256 del 68000), el tamaño del programa (en TMNT2, 512 KB con datos en una ventana de 1 MB) y cómo se carga el set.
  Con el set padre: 34 077 instrucciones (29,6 % del programa) en 154 funciones y 32 archivos, 8 MB de C.
- **El código generado no se versiona y vale para un solo set:** las pruebas lo generan en una carpeta temporal y lo borran
  (compilarlo con `-O1` tarda unos 40 s con 8 hilos). Los seis clones cambian el programa del 68000: el código del padre con la
  ROM de `tmnt2a` da una diferencia en el cuadro 0, y `validate` la dice.
- **La regla de la IRQ ya estaba decidida en G2, y G3 solo la respeta:** `tmnt2_despues` (hoy `plan_despues`, del planificador común) corre tras cada instrucción en el
  intérprete (`m68k_run`) y en el código generado (la macro `AFTER`), y el código generado sale de su
  función en cuanto hay una IRQ que la máscara deja pasar; la entrada a la IRQ la hace el mismo bucle (`m68k_run_hybrid`). Se
  prueba comparando el ciclo y el PC de cada entrada (`--medir-irq`) en los dos caminos, y que la IRQ caiga en más de un punto
  del bucle de espera (si no, la prueba no distinguiría «por instrucción» de «por bloque»).
- **Los modos de `tmnt2run`:** `--mode interp|recomp|validate`, como pide el apartado de arriba. `--trace` solo en `interp` (el
  intérprete anota cada instrucción de ROM que ejecuta y `tmnt2recomp --trace` la suma al análisis); `--seed S` cambia la entrada
  de P1 (la semilla 1 es la de la ficha y la de MAME); `--forzar-wd K` hace caducar el watchdog en el cuadro K, que en una corrida
  normal no pasa y es la única forma de probar la salida del código generado por un reinicio.
- **El criterio se prueba también al revés:** con `--no-tables --no-spec` el análisis solo sigue el flujo desde los vectores (967
  instrucciones) y el criterio sale PENDIENTE (12 millones de instrucciones interpretadas en 3000 cuadros); aun así `validate` da
  cero diferencias, así que el paso entre código generado e intérprete, función por función, también es exacto.
- **Lo que esta evidencia no cubre:** G3 anotó, sin haberlo mirado, que la entrada de la ficha quizá no salía de un tramo corto
  del juego (5 350 instrucciones de ROM ejecutadas en 3000 cuadros). Las capturas de G4 lo corrigen: esa entrada sí arranca la
  partida (el noticiero, «SCENE 1» y el nivel 1), y esas instrucciones incluyen su comienzo. Lo que sigue sin ejercitarse es lo que
  el nivel 1 no ejecuta (otros niveles, jefes y pantallas): el criterio se repite en G6. Las pruebas del generador necesitaban la
  ROM; la imagen sintética para correrlas sin ella llegó en G7.
- **El botón Start depende del set, no del juego** (medido en G6): `tmnt2` y `tmht24pe` no lo tienen (la partida se arranca con el
  botón 1) y los otros cinco sets sí. Antes de dar una entrada por buena, lee los puertos de cada set en MAME, no solo los del padre.

### G3 en la práctica (lo que salió con CPS1)

- **El generador ya es un núcleo:** un juego con 68000 usa `nucleos/m68k_gen` y solo escribe su `M68kGenPlaca` (ver
  `placas/cps1/tools/cps1recomp.c`), no otra copia del recompilador.
- **Lo que corre ese código también es común:** `nucleos/m68k_placa/m68k_placa.h` tiene `AFTER`, `LEAVE` y el despachador, y
  `placas/comun/src/planificador_recomp.h` los une al planificador. El `<prefijo>_recomp.h` de la placa solo incluye los dos suyos.
- **El build tampoco se copia:** `nucleos/nucleos.cmake` tiene `arcade_nucleos` (agrega los núcleos por su nombre),
  `arcade_recompilador` (el programa que genera) y `arcade_recompilado` (la biblioteca con lo generado y los programas que la
  usan). `juegos/snowbros/CMakeLists.txt` es el ejemplo de un juego con placa propia. Una traza nueva en su carpeta se toma en el
  siguiente build, y un cambio en la placa no recompila el código generado que sale igual.
- **Lo que no se encuentra suele ser una tabla mal leída, no falta de traza.** La métrica da la primera dirección que falta y una
  sonda con el intérprete, por dónde se llega. En CPS1 salieron registros de dos palabras, tablas que se cargan antes de una
  rama, punteros con entradas sin usar y una tabla vecina que se leía una entrada de más. Se arregla el análisis, sin
  direcciones fijas, y la prueba lleva el caso en el programa inventado (`nucleos/m68k_gen/pruebas/programa.py`).
- **Un juego puede ejecutar código que arma en RAM** (`sf2ce`: dos rutinas ofuscadas en la RAM de vídeo, con un salto
  calculado). Se ve en la métrica como «RAM». La placa reconoce el bucle que las arma (`copias`), se traducen y el despachador
  comprueba los bytes antes de usarlas; una semilla puede no llegar a todas, así que se prueba con varias.
- **Un salto fuera de rango es código de verdad:** en `sf2ce` un estado hace que el juego ejecute su propia tabla de saltos. El
  análisis no puede saberlo y lo cubre la traza.

### G4 en la práctica (lo que salió con TMNT2)

- **Cuando el hardware ya lo hizo otro juego, el vídeo se porta, no se escribe:** TMNT2 y Sunset comparten los chips y, en MAME, el
  dibujo (`tmnt2_state` hereda de `ssriders_state`). El vídeo de TMNT2 partió del `ss_video.c` de Sunset (mismo
  titular y licencia, con la procedencia en la ficha; hoy los dos usan `placas/konami-tmnt2/src/kt2_video.c`) y salió idéntico a MAME a la primera salvo dos cosas, que dieron las
  capturas: (1) **el origen de la imagen** (el área visible de TMNT2 empieza en la columna 8 del cuadro de la placa, la de Sunset
  en la 16: con el origen en la 16 salía 8 píxeles desplazada) y (2) **el muestreo de un sprite con zoom y volteo** (hay que contar
  el píxel de origen desde el otro extremo del destino, no como «15 menos el del sentido normal»; con una escala inexacta cambia
  un píxel del borde y solo se vio en una silueta de la introducción). Lo segundo también afecta a Sunset, que no lo tiene.
- **Lo nuevo de la placa fue la protección:** el 053990 de TMNT2 arma los sprites a partir de una entrada de la ROM y de las variables
  del objeto, en vez de dejar que el juego escriba los atributos. Se escribió de nuevo desde el comportamiento de MAME y se
  comprobó con la **RAM de sprites como región del oráculo**: que `spr` sea idéntica a la de MAME en 1500 cuadros prueba la protección
  sin mirar un solo píxel (la curva de zoom es una aproximación de MAME, así que se comprueba que salga lo mismo, no que sea la real).
  Una región nueva obliga a declararla en la ficha, en el emisor propio y en el script de MAME, en el mismo orden en la línea `H`.
- **Las capturas de MAME:** `mame/captura.lua` guarda una cada N fotogramas con la entrada de la ficha; MAME guarda capturas también
  con `-video none` (`-snapshot_directory CARPETA`; salen en `CARPETA/<set>/0000.png`...) y miden 304 x 224, el área visible, no el
  cuadro entero. `oraculo.py imagenes REF OTRA --cada N` las compara píxel a píxel con las del programa del juego
  (`tmnt2run --png CARPETA --cada N`: `cuadro_<k + 1>.png` es la captura k) y, con `--diff`, guarda REF | OTRA | diferencia x4. No
  necesita Pillow: lee los cinco filtros de PNG con la biblioteca estándar. Se miran muchas capturas, no doce: 60 con la entrada de la
  ficha (incluido un fundido con atenuación real), 40 con una entrada al azar (la partida, con enemigos y zoom) y las de los clones.
- **Sombras y atenuación:** en 6000 fotogramas de partida el juego solo usó la atenuación (los fundidos), nunca la sombra ni el
  resaltado, así que esas dos se comparan forzando los registros (`mame/variantes.lua` y `tmnt2run --variantes`: 36 combinaciones). Un
  tap de escritura sobre la RAM de sprites, como el de Sunset, no sirve para forzar la sombra en TMNT2, porque la protección escribe
  esa RAM sin pasar por el bus: el bit se pone en la RAM justo antes de que el juego pida la copia al búfer del K053245 (el tap está en
  0x5A000C).
- **Una captura cada tantos fotogramas no ve lo que cambia de un fotograma al siguiente:** las 60 y las 40 capturas salían idénticas
  y la prueba densa (una por fotograma, los 300 primeros) encontró 8 que no, todas en la autoprueba del arranque, donde la pantalla
  se redibuja casi a cada fotograma. Cuando una comparación difiere, se mide en este orden: (1) ¿las escrituras del 68000 son las
  mismas, en orden, dirección y dato, y a qué ciclo? (`mame/medir_escrituras.lua` y `tmnt2run --medir-escrituras`; MAME da el tiempo
  del principio de la instrucción y el emulador el del acceso, así que salen 10 ciclos de diferencia constante); (2) ¿es el estado
  igual al terminar el fotograma? (se vuelca la memoria en los dos y se compara); (3) ¿depende de cuándo se toma la foto? (se mueve
  por todo el cuadro). En TMNT2 las tres dieron «igual», y la diferencia, de la que no se encontró la causa, queda anotada y acotada
  en la ficha y en una prueba que fija qué fotogramas difieren.
- **Mirar antes de afirmar:** G3 dejó anotado, sin medirlo, que la entrada de prueba quizá no salía del modo de atracción. Las capturas
  mostraron lo contrario: el botón 1 de los fotogramas 800-809 arranca la partida (`tmnt2` no tiene Start), con el noticiero de April
  hacia el fotograma 900, «SCENE 1» hacia el 1250 y el nivel 1 desde el 1500.

### G4 en la práctica (lo que salió con CPS1)

- **Lo que cambia entre sets de una misma placa va en una tabla:** los 81 sets dibujan con el mismo código y una fila que dice
  dónde tiene el CPS-B el control de capas, las prioridades y la paleta, qué mapeador de tiles lleva y qué particularidad de
  pirata aplica. Una prueba exige que la tabla tenga exactamente los sets de las fichas.
- **Lo que G2 no ve, lo ve G4:** cinco piratas escriben registros de vídeo en direcciones que los demás no usan. El volcado
  de G2 salía igual porque esas escrituras no vuelven a leerse; sin atenderlas difieren de 23 a 29 de sus 30 capturas. Antes
  de dar G4 por hecha, repasa en MAME el mapa de memoria de **cada** set, no solo el del padre.
- **Primero el desfase, después los píxeles:** si las capturas difieren sobre todo en fundidos y fondos que se mueven, guarda
  todos los fotogramas propios y busca cuál es idéntico a cada captura de MAME. En CPS1 era siempre el siguiente: la captura
  `k` es el estado al terminar el fotograma `k` (MAME dibuja al empezar el vblank y copia la tabla de sprites después), así
  que basta dibujar tras correr el fotograma, sin meter la imagen en la placa. Con ese arreglo salieron idénticas sin más.
- **Las capturas necesitan el set que MAME pueda cargar:** los clones en formato «split» (cada uno en su carpeta, con solo lo
  suyo) los carga nuestro comprobador por SHA-1, pero MAME busca por nombre: para MAME, `MAME_ROMPATH` con un set «merged».
- **Di qué funciones usó de verdad la corrida:** en 18 000 fotogramas, `sf2` y `sf2ce` usaron el desplazamiento por línea en
  casi todos, bloques de sprites en la mayoría y de tres a cinco órdenes de capas. El volteo de pantalla no lo toca la entrada
  de prueba: se comparó aparte, con el interruptor puesto en MAME y en una copia temporal del corredor.

### G5 en la práctica (lo que salió con TMNT2)

- **Cuando la familia de hardware ya la hizo otro juego, el sonido se porta del que sigue a MAME:** el de TMNT2 partió
  del `ss_sonido.c` de Sunset Riders (hoy los dos usan `placas/konami-tmnt2/src/kt2_sonido.c`; en MAME, `tmnt2_state` y `ssriders_state` comparten el mapa del Z80 y los mismos chips) con lo que
  cambia en este arcade: la mezcla del K053260 (0,75 y no 0,70), la ROM de muestras (2 MB) y el programa del Z80. No hizo falta tocar el
  modelo de tiempo. El YM2151 pasó a un núcleo común, `nucleos/ym2151` (copia con procedencia del port de ymfm de Sunset, con su aviso
  BSD-3-Clause y una prueba que fija su salida); el Z80 y el K053260 ya estaban.
- **Todo se mide en ciclos del 68000** (el Z80 son 2 por T): tras cada instrucción del 68000, el Z80 corre hasta el ciclo actual y acaba
  la instrucción que cruza el límite (así lo hace MAME), y los chips generan su audio de forma perezosa, hasta el instante de cada
  escritura del Z80 y al final del cuadro. Los timers del YM2151 y el temporizador del NMI del K053260 viven en el módulo del juego y
  cuentan con la parte fraccionaria arrastrada: sin eso la deriva respecto de MAME llega a ~10 ppm (medido en Sunset).
- **La RAM del Z80 del oráculo es la del instante del vblank, no la de la lectura del vector** (`docs/ORACULO.md`): el volcado del
  emulador lleva el Z80 hasta el ciclo del vblank, guarda su RAM y sigue. La región nueva `zram` obliga a declararla en la ficha, en el
  emisor propio y en el script de MAME, en el mismo orden de la línea `H` (`ram spr pal zram` y las `_sin_pila`).
- **Qué se compara:** (1) lo que el Z80 escribe en los chips (los flujos `W audio`): el mismo orden y valor; (2) la RAM del Z80 en cada
  cuadro; (3) el audio, con `mame -wavwrite` (no puede ir con `-sound none`: sale en silencio; con `-video none -nothrottle` MAME corre
  unas 3,6 veces más rápido que el tiempo real) contra `tmnt2run --wav`. `oraculo.py audio` pide numpy; si no está instalado, sirve
  `tools/inventario/audio_cmp.c`, que usa solo la biblioteca estándar de C (se compila en las pruebas): da el cociente de niveles y la
  correlación del nivel por segundo y de la envolvente de 10 ms, que son las cifras con que se compara con Sunset.
- **`oraculo.py comparar` cuenta por posición:** un evento que cae en el cuadro contiguo cuenta como distinto (y en el vblank hay unos
  pocos, ±1 en un cuadro), y un evento de más o de menos en un lado **desplaza todo lo que sigue**: en TMNT2, una escritura de más en
  MAME (la 257 112 de 265 211 del K053260) dio «8053 distintos». Para separar «otro cuadro», «otro valor» y «uno de más» hay que
  alinear los flujos ignorando el cuadro (`test_tmnt2_sonido.py` compara así el orden y el valor), y mirar los eventos de alrededor.
- **Un experimento que salió negativo, y vale anotarlo:** la RAM del Z80 difiere de MAME en 1 byte de cada 55 cuadros. Si fuera un
  desfase constante del instante del corte, desplazarlo lo arreglaría: se probó de -16 a +16 ciclos del 68000 y la cifra no baja (de 104
  a 127 de 6000 cuadros, sin un mínimo), así que no lo es. Es la misma situación de G2 (el punto de la IRQ) y de G4 (el arranque): la
  causa exige mirar el planificador de MAME, y se anota acotada en vez de ajustar una constante hasta que salga.
- **Lo que este juego ejerce y Sunset no:** el ADPCM del K053260 (el registro 0x2A recibe 0x40, la voz 2 en ADPCM, 151 veces en 6000
  cuadros): el audio sale dentro de lo medido en Sunset con ese camino incluido, aunque no se separó cuánto aporta.

### G5 en la práctica (lo que salió con CPS1)

- **Núcleos:** el Z80 y el generador del YM2151 ya estaban; se añadieron `nucleos/okim6295` y `nucleos/remuestreo` (ports de MAME,
  BSD-3-Clause, porque no apareció ninguno MIT del chip) y los temporizadores del YM2151 (`nucleos/ym2151/opm_temporizadores.c`).
  La placa (`placas/cps1/src/cps1_sonido.c`) es común a los cuatro juegos.
- **Se puede pedir audio idéntico, no parecido.** Hace falta generar cada chip a la misma frecuencia que MAME (YM2151 a 55 930 Hz,
  entera; OKI a 7575 Hz), sacar sus muestras hasta el instante de cada acceso, inclusive, y mezclar en los mismos bloques de
  MAME (50 por segundo) con su remuestreador. Con eso el WAV sale muestra a muestra igual al de `mame -wavwrite` y no hacen falta
  correlaciones. En CPS1 con MAME 0.289 el WAV sale idéntico con y sin `-sound none` (medido).
- **El Z80 puede ir detrás del 68000** y alcanzarlo una vez por cuadro: basta con que cada escritura en los latches lleve su
  instante. El reloj del Z80 sale del del 68000 con enteros (ciclos × 3 579 545 / reloj).
- **La RAM del Z80 no se muestrea donde en TMNT2** (ver `docs/ORACULO.md`): aquí MAME junta las CPU al reconocer la IRQ. Se
  encontró barriendo el instante. El avance del Z80 en el vblank tiene que quedarse un poco antes, para que la instrucción que
  cruza ese instante se ejecute cuando ya se sabe cuál es; si no, alguna escritura suelta cae en el cuadro contiguo y
  `oraculo.py comparar` la cuenta.
- **Comparar el sonido en todos los sets, no solo en el padre.** Cuatro piratas (`sf2level`, `sf2m3`, `sf2m8`, `sf2re`) tienen
  los latches en 0x800190 y 0x800198: lo que escribe el 68000 salía igual que en MAME y solo divergía el Z80.

### G6 en la práctica (lo que salió con TMNT2)

- **Hay que jugar de verdad, no solo arrancar:** la entrada al azar se quedaba en la primera pantalla. Una que camina y ataca
  (`tmnt2run --avanzar`, repetida en el Lua de MAME como `MAME_ENTRADA=avanzar`, con `--jugadores N`) recorre el nivel 1 con su jefe y
  entra en el 2, y toda la partida se compara con MAME, región por región. Para afirmar «se pasa el nivel» sin mirar imágenes sirve una
  variable de la RAM: se busca volcándola cada 250 cuadros (`MAME_BINARIOS=1` con `MAME_CADA=250`) y quedándose con los bytes constantes en
  el nivel 1 y distintos en el 2 (en TMNT2, `0x104095`).
- **El fallo que solo aparece jugando:** a los 80 s de partida el audio moría. El Z80 se quedaba en `HALT` para siempre por una carrera en
  el NMI (ver «Corrección de G6» en la ficha). Las corridas de G5 eran de la demostración y escribían dos veces a 0xFC00: no lo podían ver.
  Antes de dar el sonido por hecho, **juega mucho rato y cuenta lo que se pierde**: las IRQ que pide el 68000 contra las que acepta el Z80
  (276 de 2090 aquí), y los accesos a los chips, que dejan de subir.
- **Lo que el recompilado no había visto aparece jugando:** la cobertura de G3 (una traza corta) dejaba miles de instrucciones al
  intérprete en el jefe y el nivel 2. La mayoría colgaban de un despachador que recibe la tabla de punteros en un registro
  (`LEA tabla,a6` + `JMP`, más de 300 sitios): el generador aprendió a reconocer el patrón, sin direcciones fijas. El resto se cubre
  trazando una partida (`--trace` con `--avanzar`) y validando **con otra semilla**, que es la prueba que vale: 0 instrucciones
  interpretadas. Hay que hacerlo con los 7 sets, no solo con el padre (G3 solo había compilado dos).
- **Los récords:** se comprueba si el juego escribe en la EEPROM, contando sus operaciones y comparando la que deja MAME al salir
  (`nvram/<set>/eeprom`) con la propia (`--nvram-salida`). TMNT2 solo la lee: no hay tabla que persistir.
- **Corridas largas en MAME:** `-seconds_to_run` de más de 120 se cuelga, así que no lo pongas y deja que el Lua salga con `MAME_IRQS`;
  30 000 cuadros tardan unos 9 minutos, y con `-wavwrite` graban el audio de la partida entera.

### G6 en la práctica (lo que salió con CPS1)

- **Los guiones de MAME del juego son cortos:** `mame/volcado_cuadros.lua` es una tabla, `mame/captura.lua` son dos líneas y
  `mame/entrada.lua` tiene sus reglas; lo demás está en [`placas/comun/mame`](../placas/comun/README.md#los-guiones-de-mame).
- **La entrada de juego va en un solo sitio de cada lado:** `<juego>run` (`--pelear` para los de lucha, `--avanzar` para los de
  caminar y pegar, las dos con `--jugadores N`) y `mame/entrada.lua` (`MAME_ENTRADA=pelear` o `avanzar`), que cargan el volcado y
  las capturas. `--seed` cambia sus tiempos, y con ellos la partida.
- **Mide el menú antes de escribir la entrada.** La selección de luchador aparece de 70 a 100 fotogramas después de Start: mover el
  cursor antes no hace nada (salía siempre Ryu) y caminar durante la selección lo mueve de más. La regla deja de pegar y de andar en
  ese tramo.
- **Para ganar combates sin escribir una IA** bastó elegir a E. Honda y pulsar el puñetazo flojo sin parar; la semilla que gana se
  busca barriendo. La variable que lo demuestra es el byte de combates ganados por P1 en la RAM de trabajo, hallado comparando
  partidas en las que gana con otras en las que no: `0xFF89CD` en `sf2`, `0xFF89DF` en `sf2ce` y `sf2hf`, `0xFF84B8` en `sfzch`.
  No es la misma dirección en todos los juegos de la familia.
- **No hay watchdog ni récords:** ningún set de CPS1 declara watchdog, EEPROM ni NVRAM en `mame -listxml`; la tabla de puntajes se
  pierde al apagar, como en la placa. No hay nada que persistir.
- **El fallo que solo aparece jugando:** el Z80 veía algún comando de sonido medio cuadro tarde. MAME pone el valor en el latch
  al *empezar* el ciclo de bus de la escritura, y el contador de la placa ya trae los 4 ciclos de ese acceso; una lectura del Z80 a
  menos de un ciclo de la escritura veía el valor viejo. El arranque y la demostración (G5) no caían nunca en esa ventana; las
  partidas de 10 minutos, sí (audio distinto en `sfzch` y `sf2hf`). Para hallarlo: comparar la partida, y en el primer evento
  distinto anotar en los dos lados el instante de cada escritura y lectura del latch **con fracción de ciclo**.
- **La entrada cambia justo en el vblank, no al terminar la instrucción:** la placa cierra el cuadro después de la instrucción que
  cruza el vblank, y una lectura de los controles cuyo ciclo de bus caía detrás todavía veía las del cuadro anterior. En una
  partida de `sf2hf` se notaba en 4 fotogramas de 36 000, siempre en el bit de un botón y corregido al siguiente. Ahora la
  lectura que cruza el fin del cuadro pide las entradas nuevas (`Cps1.al_cruzar_cuadro`).
- **Un puntero nuevo en `Cps1` se apunta también en `cps1_estado.c`** (con `ESTADO_APARTE`; en las demás placas es igual): el estado
  guardado copia la estructura y aparta los punteros uno por uno. Sin eso la dirección de una función acaba en el archivo y se
  restaura al cargar.
- **MAME cuenta el tiempo en attosegundos enteros por ciclo:** a 12 MHz el 68000 pierde 1/3 de attosegundo por ciclo, y a los
  pocos minutos la muestra de la RAM del Z80 que hace MAME cae unas milésimas de ciclo antes que la exacta. Si la exacta pasa de
  un ciclo entero por menos que eso, MAME está en el anterior (3 fotogramas de unas 144 000 en partidas largas). La foto del
  volcado hace la misma cuenta; la emulación no cambia. Antes de dar por acotada una diferencia «de un solo fotograma», mide
  **qué la separa del instante de la muestra**: aquí en las tres era una escritura empezada 1,00 ciclos antes.
- **Otras dos de esa misma foto**, también de un fotograma en 36 000: `LDI`, `LDIR` y compañía escriben en su ciclo 11 y no en los
  últimos tres, como se daba por hecho; y si entre el reconocimiento de la IRQ y la lectura del vector vence un temporizador del
  YM2151, MAME parte ahí su turno y lleva el Z80 hasta él. Con las tres, las partidas largas salen iguales en todas las regiones.
- **Los clones que copian código a la RAM también se recompilan:** `sf2koryu` y `sf2m6` llevan 4 KB de la ROM a la RAM de
  trabajo con un bucle de copia y saltan allí. El recompilador reconoce el bucle (solo si además el programa llama a lo copiado)
  y comprueba contra la memoria **cada función por separado**, porque dentro del bloque hay variables que cambian. Sin eso
  quedaban 12 385 instrucciones al intérprete en cada uno, que solo se ven recompilando **todos** los sets (`CPS1_CLONES=1`).

### G7 en la práctica (lo que salió con TMNT2)

- **El estado es la estructura de la placa:** si todo lo que cambia vive en una sola estructura sin punteros (salvo los del programa
  que la usa), guardarlo es copiarla sin las ROM y comprimir las rachas de ceros (de 20 a 60 KB en TMNT2). Antes, comprueba que no
  quede estado en variables de archivo de los núcleos o del juego. La cabecera lleva versión, tamaño, CRC del programa y CRC del
  contenido, y una carga que falla no toca la placa.
- **La prueba de «cargar da lo mismo que seguir»** no es comparar imágenes: se corre N cuadros de corrido y, aparte, hasta M, guardar,
  cargar y seguir hasta N, y se comparan byte a byte el estado final, la RAM y el audio (el de antes más el de después tiene que ser
  **justo** el entero; con «termina igual» se cuela audio atrasado). El estado se guarda sin `--wav` en esa prueba, para que traiga
  audio sin leer.
- **Sin ROM, la integración continua necesita un programa propio:** una imagen sintética del 68000 escrita a mano (`--imagen`) con su
  IRQ, su watchdog y una tabla de saltos prueba el generador, el intérprete, el volcado y el estado sin ningún archivo del juego.
  Lo que no cubre (chips de vídeo y sonido con datos reales) se sigue probando en local con las ROM.
- **La ventana se prueba sin tocar el teclado:** la [ventana común](../frontal/README.md) acepta `--guion`, que sustituye los
  controles por líneas «desde hasta acción», y `--cuadros N` sale sola; así se comprueban guardar, cargar y una partida sin mandar
  teclas al escritorio. En una ventana propia de Windows, sin declarar que respeta los DPI, el pixel art sale borroso.
- **Un juego sin launcher:** con la decisión de la fase 5 pendiente, la G7 de TMNT2 quedó con su propia ventana y **acotada** en ese
  punto. Después pasó a la ventana común.

### G7 en la práctica (lo que salió con CPS1)

- **Una entrada guionada puede pasar sin haber jugado.** La prueba del driver metía la moneda en el fotograma 100, con los
  juegos todavía arrancando, y ninguno llegaba a jugar: comprobaba guardar y cargar sobre la demostración. Se mira con una foto
  en qué pantalla queda. Además, los SF2 ignoran Start varios segundos después de la moneda (igual en MAME), y en `sfzch` un
  Start de más pone pausa.
- **El interruptor de prueba no siempre es de palanca** (campo `toggle` en MAME). En `ffight` lo es; en los SF2 es momentáneo:
  volver a pulsarlo no cierra el menú y se sale reiniciando. Por ser del gabinete, ni reiniciar la placa ni cargar un estado lo
  mueven. Una placa sin interruptor (el CPS Changer) no lo ofrece: su driver deja `servicio` en `NULL`.

### G2.1: mismo estado inicial (antes de comparar nada)

Es lo primero que se comprueba, como el issue 4 de Simpsons: EEPROM o NVRAM idénticas, interruptores DIP iguales, y las
lecturas de arranque iguales. Si el estado inicial difiere, el resto de la comparación no significa nada.

### G2.2: medir los ciclos contra MAME en cuanto arranca

Con un `install_read_tap` en una dirección que el juego lea mucho (el perro guardián, por ejemplo), se miden los ciclos
entre lecturas consecutivas en MAME y se comparan con la suma de lo que cuenta el modelo propio, bucle por bucle. Un
ciclo de más o de menos por instrucción en un bucle de 300 000 vueltas son 6 fotogramas de desfase (Simpsons, `TST`
extendido). El modelo de ciclos «aproximado» no se acepta sin esta medida.

## Oráculo: lo que cada juego debe emitir

Detalle en [`ORACULO.md`](ORACULO.md). Para que dos juegos nunca queden comparados con criterios distintos:

- **Cuadro** = entrada a la IRQ de la CPU principal, con la muestra tomada con el contexto ya apilado.
- **Una región sin la cima de la pila.** La IRQ entra en puntos distintos del bucle principal y la pila difiere aunque el
  juego esté igual; sin esa región, el hash de toda la RAM falla en cada cuadro (Simpsons: 0 de 3000 cuadros iguales con la
  RAM completa, 98,7 % sin la cima de la pila).
  Si la pila queda en medio de la RAM, se declara un tramo por cada lado, ambos con nombre terminado en `_sin_pila`, y la
  zona de las pilas queda fuera. Sunset tiene dos pilas de `0x200` bytes (la de usuario termina en `0x104C00` y la de
  supervisor en `0x104E00`), así que usa `ram_baja_sin_pila` (`0x104000`–`0x1049FF`) y `ram_alta_sin_pila`
  (`0x104E00`–`0x107FFF`): con la RAM completa solo coincidían 31 de 1500 cuadros, y la alta coincide en los 1500. Las pilas
  se ubican volcando la RAM en cada IRQ en MAME y en el recompilador y viendo qué bytes salen del patrón de relleno y
  cuáles difieren; el rango de cada pila se anota en la ficha, en «Regiones del oráculo».
- **Mismos nombres de opciones** en el programa de línea de comandos: `--dump-frames ARCHIVO`, `--dump-samples N`,
  `--set ID`, `--frames N`, `--wav ARCHIVO`, `--nvram ARCHIVO`, y `--mode interp|recomp|validate`. Las placas con 68000 los
  toman del `run` común ([`placas/comun`](../placas/comun/README.md)); `<id>run --ayuda` los dice todos.
- **Mismo orden de salida:** primero se compara el recompilador contra el intérprete del propio juego (debe dar lo mismo) y
  después contra MAME.
- **Determinismo:** dos corridas con la misma entrada dan el mismo archivo.

## Trampas que ya costaron tiempo

1. Un hash de referencia sin anotar sobre qué archivo se calculó (el SHA de Simpsons era del recompilador y con CRLF).
   Los volcados se escriben en binario, con LF, y la ficha guarda el SHA y el comando que lo reproduce.
2. Tomar la muestra en un punto distinto de MAME y del recompilador. El punto de muestra se define antes de escribir
   los emisores.
3. Intérprete y recompilado aceptando la IRQ en puntos distintos (por instrucción contra por bloque): las huellas no
   coinciden aunque el código sea correcto. Se decide en G3 y se prueba en los volcados.
4. Scripts de MAME: guarda los taps en una variable global (el recolector de basura los quita); el tap del vector también
   salta con lecturas de datos de la ROM, así que se filtra por máscara y por PC; con `-sound none` el WAV sale en
   silencio; MAME 0.289 se cuelga con `-seconds_to_run` mayor de 120.
5. Copiar código de MAME «por comodidad». El port de `k053260.cpp` de Sunset es una excepción aceptada y anotada en el plan (BSD-3-Clause con su aviso), no un precedente.
6. Cambiar el modelo de ciclos sin volver a fijar las huellas de referencia: se hace en un PR aparte y se anota.
7. Aplicar al leer lo que MAME aplica al actualizar las entradas. MAME muestrea los controles una vez por cuadro, en el vblank, y
   ahí decide también si el bloqueo de monedas deja ver la moneda. La placa CPS1 lo miraba al leer: en una partida larga de Final
   Fight la RAM difería unos 20 cuadros y luego volvía a coincidir. Una diferencia corta que se arregla sola puede ser el instante
   de un muestreo.

## Un juego nuevo en una placa que ya existe (lo que salió con Final Fight)

- **Antes de tocar `placas/`,** revisa los PR y las ramas abiertas. Si otra sesión trabaja en la misma placa, deja dicho qué
  archivos vas a cambiar; quien fusione después trae `main` a su rama y resuelve. Final Fight y los SF2 cambiaron a la vez
  `cps1run.c` y los scripts de MAME.
- **Cada cambio común se comprueba en todos los sets de los otros juegos,** comparando sus salidas antes y después, sin MAME: en
  CPS1, el WAV y el volcado de 3000 fotogramas de los 81 sets de los SF2 y `sfzch`.
- **Los scripts de MAME y el perfil de E/S de la placa pueden suponer los controles de los juegos que ya están.** En CPS1 daban por
  hechos seis botones y un interruptor de prueba que no es de palanca; `ffight` tiene tres botones y el interruptor de palanca.

## Un juego de una familia nueva de hardware (lo que salió con Snow Bros)

- **Los núcleos que faltan se piden en G0.** La ficha ya dice qué chips hay: en G0 se mira cuáles no están en `nucleos/`, se
  elige de dónde traerlos y, si hay que descargar, se pide permiso entonces. Snow Bros cerró G4 y se quedó parado en G5 por el
  núcleo del YM3812: la descarga es una parada de «De corrido» y detiene también G6 y G7.
- **Compuertas apiladas.** Mientras corre `tools/pruebas.py` se puede seguir en la compuerta siguiente sobre una rama encima de
  la anterior. Se cierran en orden: traer `main` a la rama, escribir su fila en `ESTADO.md`, PR y fusión. La fila se escribe al
  cerrar, no antes, para no chocar en `ESTADO.md` con las filas de las compuertas anteriores.
- **Un Z80 con puertos de E/S se calibra contra MAME.** MAME hace cada acceso a puerto 2 ciclos T antes de la marca de las
  SingleStepTests, enciende el Z80 con IX = IY = 0xFFFF y solo la bandera Z, y aplica la escritura del 68000 al latch al
  empezar su ciclo de bus (4 ciclos del 68000 antes de lo que lleva `g->cyc`, como en CPS1).
- **La RAM del Z80 puede quedar idéntica; no la des por «pila que no se puede igualar».** MAME para al Z80 en la hora exacta de
  la línea que pidió la IRQ, con su fracción y a media instrucción. La foto corre hasta ese ciclo del Z80 y deshace lo que la
  instrucción en curso escribe después (el dato cae un T después de empezar su ciclo M). En Snow Bros se pasó de 240 cuadros
  distintos de 6000 a ninguno. Para encontrarlo sirvió anotar las escrituras en RAM alrededor de cada muestra y buscar qué
  instante explica la RAM de MAME: si siempre hay uno, es cuestión de tiempos; si no lo hay, el Z80 ejecutó otra cosa.
- **`nucleos/z80` escribe `EX (SP),HL` al revés** (primero el byte bajo; el chip escribe primero el alto). Solo se nota en una
  foto a media instrucción, y Snow Bros lo corrige en su placa.
- **El audio puede salir igual muestra a muestra** también con un chip nuevo: se porta el núcleo que usa MAME, sus muestras se
  generan a la frecuencia entera de MAME hasta el instante de cada escritura y se mezclan en bloques, 50 por segundo, con
  `nucleos/remuestreo`. Si MAME usa un núcleo permisivo que no es MIT, conviene por esto sobre uno MIT distinto.
- **La paleta que el juego no ha escrito** se ve en MAME con su color inicial, no en negro. Solo lo delató comparar un fotograma
  tras otro durante el arranque; las capturas cada 100 salían idénticas.
- **Con varias IRQ por cuadro,** el inicio de cada línea se redondea hacia abajo al pasarlo a ciclos de la CPU. Hacia arriba,
  algunas IRQ entraban una instrucción más tarde que en MAME. Y cuando la línea cae en un ciclo exacto, es el ciclo anterior:
  MAME trunca el periodo del cuadro en attosegundos y queda una pizca antes. En Snow Bros pasa cada 23 fotogramas y solo se vio
  en una partida larga, en el fotograma 13524.
- **Lo que MAME arma tarde:** el perro guardián de esta placa no cuenta hasta el primer toque.
- **La partida larga encuentra lo que 6000 cuadros no.** En G6 se corrieron los 6 sets 30 000 fotogramas, con y sin
  invulnerabilidad: salieron el redondeo de la NMI del latch (cuadro 321), el del vblank (13524) y la deriva del audio (segundo
  431). Para hallar el primer instante distinto sirvió comparar, en orden, cada entrada a una interrupción de las dos CPU
  (ciclo y PC apilada) y los toques al perro guardián, con un script de MAME y un registro temporal en una copia.
- **MAME trunca los relojes a attosegundos enteros.** Un Z80 a 6 MHz tarda 166 666 666 666 as por ciclo y en 500 s una muestra
  de audio puede caer en la vecina. Se demuestra compilando una copia con ese reloj truncado (el WAV sale idéntico) y se
  conserva la emulación exacta.
- **No juntes la matriz de partidas con `tools/pruebas.py`** en un equipo de 16 GB: MAME terminó con `std::bad_alloc` y clang
  con `out of memory`, que parecen fallos del código y no lo son.
- **Qué no dice «De corrido» y salió aquí:** (1) otra sesión fusionó en `main` (PR 68) mientras corrían las pruebas de G6 y
  G7; la corrida sirvió porque en `nucleos/` solo cambiaban comentarios, y la fila lo dice. Si cambiara código que el juego
  compila, habría que repetirla. (2) Si la suite falla solo por falta de memoria, se repiten esas pruebas solas y la fila lo
  dice. (3) Una G6 que cumple su criterio pero deja diferencias medidas contra MAME se marcó `acotada` «por aceptar», para
  que entren en la revisión final.

## Juntar la placa de dos juegos que ya funcionan (lo que salió con TMNT2 y Sunset Riders)

- **El criterio es el de la mudanza:** antes de tocar nada, guarda las salidas de los dos desde `main` (volcados, imágenes, audio,
  estados y lo que imprimen los programas, con todos los sets) y compáralas byte a byte al final.
- **Primero se comparan los archivos equivalentes línea a línea.** Lo que difiere es un dato del juego (va a `kt2_juego.h` o a una
  tabla), una función que pone cada juego (su protección, sus formatos de archivo) o una diferencia de comportamiento, que se
  conserva con una opción y se anota como pendiente: juntar la placa no es el momento de cambiarla.
- **Los formatos que alguien ya guardó no cambian:** la cabecera del volcado queda por juego, y los programas, las bibliotecas, las
  opciones de CMake y las pruebas conservan su nombre. El estado guardado sí puede cambiar si el formato nuevo es mejor (lo decidió
  el usuario el 25 de diciembre de 2026): se sube su versión, para que uno viejo se rechace y diga por qué.
- **Mueve con `git mv` y edita las diferencias;** reescribir un archivo de memoria mete errores que las pruebas tardan en ver.

## Mudar un juego que ya funciona (lo que salió con Sunset Riders)

Un juego que ya corre en su propio repo no se da de alta desde cero: se muda, y lo que hay que demostrar es que **no cambió**.
El criterio son las mismas salidas, byte a byte, antes y después, con las mismas ROMs.

1. **Antes de mover nada, compila el repo viejo y guarda sus salidas** fuera de los dos repos: los volcados del intérprete y del
   recompilado, el audio en WAV y las capturas. Compáralas también contra MAME, para saber qué diferencias ya existían: no son
   de la mudanza y no se arreglan en ella.
2. **Trae el repo con su historial** (`git subtree add --prefix=juegos/<id> <ruta del clon> main`), en un commit sin cambios. Ese
   PR se fusiona con **commit de fusión, nunca con squash**, o el historial se pierde.
3. **Los cambios de carpetas van en un commit aparte, solo con rutas.** `git blame` sigue cada línea hasta su commit original;
   `git log --follow` se detiene en la fusión del subtree, así que para ver la historia de un archivo usa
   `git log --full-history -- <ruta vieja> <ruta nueva>`.
4. **La carpeta queda como la de cualquier juego** (`src/`, `tools/`, `tests/`, `mame/`), con `ficha.md` y `ESTADO.md`. La ficha se
   genera con la herramienta y se valida con las ROMs y con MAME.
5. **El juego compila `nucleos/` y sus copias se borran.** Antes de borrar cada una, comprueba que es idéntica
   (`git hash-object`); si no lo es, la diferencia se decide antes, en su propio cambio. Tampoco se conservan el arnés de pruebas
   duplicado, la `LICENSE` repetida ni los `.gitignore`, `.gitattributes`, `.editorconfig` y `.github/` del juego: valen los de la
   raíz. Revisa que el `.gitignore` de la raíz cubra lo que ignoraba el del juego (en Sunset, `ssplay_datos/`).
6. **La ruta por omisión de las ROMs no puede quedar dentro del repo:** si el `CMakeLists.txt` apuntaba a una carpeta junto al
   código, déjala vacía y pásala con la opción. La mudanza no copia las ROMs: si estaban en el clon viejo, ahí siguen, así que no
   lo borres sin moverlas.
7. **El juego compila sin ROMs, y `juegos/<id>/tests/` necesita al menos una prueba en Python:** las pruebas del repo corren
   `unittest discover` en cada carpeta, y desde Python 3.12 una carpeta sin ninguna prueba hace fallar el paso. La natural compara
   la tabla del cargador con `ficha.md`.
8. **Las compuertas no se heredan:** se cierran con lo que se vuelve a medir aquí. Lo que solo está anotado en el repo viejo se
   cita como tal y no cuenta como evidencia. Si una no se puede cerrar, las que dependen de ella quedan abiertas aunque ya tengan
   medidas.
9. **Al final, repite las salidas del punto 1 con el código movido y compáralas**, y corrige lo que decía que el juego vivía fuera
   (`README.md`, `docs/PLAN.md` y los `PROCEDENCIA.md` de `nucleos/`). El repo viejo se queda como está; archivarlo lo decides tú.

## ESTADO.md (plantilla)

Un archivo por juego, `juegos/<id>/ESTADO.md`. Una fila por compuerta.

```
| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | ... | | | |
| G1 CPU y ROM | en curso | | | | |
```

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada por ti o «por aceptar»
hasta la revisión final).

## Lo que este flujo todavía no tiene

- `nucleos/` existe desde el 20 de diciembre de 2026 (K053260, Z80 y 68000) y `juegos/` también, con `tmnt2` y, desde el 21,
  `ssriders`; la forma exacta de la carpeta de un juego (junto con el descriptor) se decide en las fases 3 a 5 del plan.
- Las herramientas de `tools/alta/` se probaron con un juego inventado, con las fichas de Simpsons y Sunset (generadas y
  comprobadas contra MAME 0.289 y las ROMs locales) y, en G0 y G1, con la de `tmnt2` (7 sets, 91 ROMs), que es la primera
  que vive en `juegos/`. Sunset y Simpsons ya tienen la suya allí (ver «Mudar un juego que ya funciona»).
- El validador no comprueba la evidencia de cada compuerta (no ejecuta los comandos que se anotan en `ESTADO.md`); solo
  que esté escrita y que las fechas, el PR y el orden sean coherentes.
- Una prueba real con un juego de otra familia de hardware.
