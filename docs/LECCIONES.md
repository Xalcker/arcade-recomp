# Lecciones de los juegos anteriores

Lo que costó encontrar al dar de alta los juegos que ya están, por tema y en el orden de las compuertas. Es para leer la parte que toca
antes de empezar una compuerta y, sobre todo, **antes de dar por inevitable una diferencia con MAME**: casi todas las que parecían del
azar tenían una causa, y muchas están aquí. El flujo está en [`ALTA-JUEGO.md`](ALTA-JUEGO.md).

El nombre del principio es el juego donde se midió. Los nombres de programas y archivos son los de entonces; hoy todas las placas con
68000 usan `<id>run` y los guiones de [`placas/comun`](../placas/comun/README.md). Una lección nueva se agrega en su tema al cerrar la
compuerta donde salió.

## Comparar con MAME

Vale para todas las compuertas. El formato del volcado está en [`ORACULO.md`](ORACULO.md) y los guiones comunes de MAME, en
[`placas/comun`](../placas/comun/README.md#los-guiones-de-mame).

- **Una región sin la cima de la pila.** La IRQ entra en puntos distintos del bucle principal y la pila difiere aunque el juego esté
  igual; sin esa región, el hash de toda la RAM falla en cada cuadro (Simpsons: 0 de 3000 cuadros iguales con la RAM completa, 98,7
  % sin la cima de la pila). Si la pila queda en medio de la RAM, se declara un tramo por cada lado, ambos con nombre terminado en
  `_sin_pila`, y la zona de las pilas queda fuera. Las pilas se ubican volcando la RAM en cada IRQ en MAME y en el recompilador y
  viendo qué bytes salen del patrón de relleno y cuáles difieren; el rango de cada pila se anota en la ficha, en «Regiones del
  oráculo». Es una ayuda para el camino, no una meta: cuando la IRQ cae en la misma instrucción que en MAME, la RAM entera es igual y la
  región sobra (en Sunset Riders y TMNT2 solo coincidían 31 de 1500 cuadros, y con los tiempos de MAME, todos).
- *TMNT2.* **Un volcado de MAME y uno propio por regiones iguales:** `validar_juego.py --volcado` exige que las regiones del volcado
  sean exactamente las de la ficha (ni más ni menos). Cada compuerta declara solo lo que su intérprete ya tiene: en G2, la RAM
  principal, la paleta y la RAM sin contexto; la RAM de sprites va con G4 y la del Z80 con G5.
- *TMNT2.* **Cómo ubicar lo que depende del punto de la IRQ:** `MAME_BINARIOS=1` en el script de MAME y `--binarios` en el emulador
  escriben la RAM entera en cada entrada a la IRQ; un script de comparación dice qué bytes difieren y en cuántos cuadros. En TMNT2
  fueron cuatro rangos: la pila de supervisor, el fondo de la pila de usuario y los registros que el manejador de la IRQ guarda con
  su primer `MOVEM.L` (que no son una pila, pero dependen igual de dónde cae la IRQ). Conviene mirar el desensamblado del manejador.
- **El punto de la muestra se define antes de escribir los emisores,** y es el mismo en MAME y en el recompilador.
- **Scripts de MAME:** guarda los taps en una variable global (el recolector de basura los quita); el tap del vector también salta
  con lecturas de datos de la ROM, así que se filtra por máscara y por PC; con `-sound none` el WAV sale en silencio; MAME 0.289 se
  cuelga con `-seconds_to_run` mayor de 120.
- *TMNT2.* **Corridas largas en MAME:** `-seconds_to_run` de más de 120 se cuelga, así que no lo pongas y deja que el Lua salga con
  `MAME_IRQS`; 30 000 cuadros tardan unos 9 minutos, y con `-wavwrite` graban el audio de la partida entera.
- *TMNT2.* **MAME con los clones en subcarpetas:** `-rompath "CARPETA_DEL_PADRE;CARPETA_QUE_LA_CONTIENE"` encuentra los clones en
  `CARPETA_DEL_PADRE/<clon>/` y el padre en `CARPETA_QUE_LA_CONTIENE/<padre>/` (la carpeta del padre tiene que llamarse como el
  set).
- *CPS1.* **Las capturas necesitan el set que MAME pueda cargar:** los clones en formato «split» (cada uno en su carpeta, con solo
  lo suyo) los carga nuestro comprobador por SHA-1, pero MAME busca por nombre: para MAME, `MAME_ROMPATH` con un set «merged».
- *CPS1.* **Comparar todos los sets, no solo el padre:** correr los 81 contra MAME tarda unos minutos y es lo que mostró que los
  piratas con chips sin volcar difieren solo porque MAME rellena el hueco con bytes suyos. Para probarlo se ponen esos mismos bytes
  en nuestra ROM y se compara otra vez.
- *TMNT2.* **`oraculo.py comparar` cuenta por posición:** un evento que cae en el cuadro contiguo cuenta como distinto (y en el
  vblank hay unos pocos, ±1 en un cuadro), y un evento de más o de menos en un lado **desplaza todo lo que sigue**: en TMNT2, una
  escritura de más en MAME (la 257 112 de 265 211 del K053260) dio «8053 distintos». Para separar «otro cuadro», «otro valor» y «uno
  de más» hay que alinear los flujos ignorando el cuadro, y mirar los eventos de alrededor.
- *TMNT2.* **Pruebas de las pruebas:** se cambia a propósito una línea de la E/S, la placa o el núcleo en una copia y se comprueba
  que las pruebas fallan. Una prueba que usa la misma constante que el código (el watchdog con `TMNT2_CICLOS_WATCHDOG`) no detecta
  que la constante esté mal: hay que poner el valor a mano. Y al lanzar una sola prueba con `python -I -m unittest`, el módulo no se
  encuentra y da error, que parece un fallo detectado: usa `discover -s . -p test_x.py -k nombre`.
- **Un hash de referencia no sirve si no se anota sobre qué archivo se calculó** (el SHA de Simpsons era del recompilador y con
  CRLF). Los volcados se escriben en binario, con LF, y la ficha guarda el SHA y el comando que lo reproduce.
- **El modelo de ciclos no se cambia sin volver a fijar las huellas de referencia:** se hace en un PR aparte y se anota.
- **El código de MAME no se copia «por comodidad».** El port de `k053260.cpp` de Sunset es una excepción aceptada y anotada en el
  plan (BSD-3-Clause con su aviso), no un precedente.
- *Mr. TNT.* **La entrada de prueba no toca nada en el fotograma 0.** Un guion de MAME pulsa a partir del primer fin de cuadro, y `<id>run` ya
  pulsaba desde el encendido. Mr. TNT y Lizard Wizard leen los mandos antes de ese primer cuadro, así que todas sus comparaciones diferían en
  un evento, y nada más.
- *Warriors of Fate.* **Dos corridas de MAME en la misma carpeta no encienden igual.** MAME deja la EEPROM en `nvram/<set>/` de la carpeta desde la
  que corre, y la segunda la encuentra llena: el arranque es otro y todo lo que sigue también. Parecía un error de la placa (capturas distintas
  desde el arranque) y era de la prueba. Cada corrida va en una carpeta nueva o borra antes `nvram`. El segundo encendido, con la EEPROM que dejó el
  primero, se compara a propósito en su propia prueba.
- *Mr. TNT.* **Comparar volcados no puede cargarlos enteros.** Toca el perro guardián unas 300 veces por cuadro: su partida larga tiene millones
  de eventos, `oraculo.py` los guardaba como objetos y llegó a 8 GB, con el equipo sin memoria. Ahora empareja cada flujo al leerlo.
- *Neo Geo.* **El reloj de la placa arranca con la hora del equipo.** MAME la toma al encender, así que dos corridas no dan el mismo
  volcado. Reproducir una grabación de entradas vacía (`.inp`, solo la cabecera) la fija a la hora que dice; las pruebas la escriben
  (`placas/neogeo/tests/neogeo_compuertas.py`) y `<id>run` enciende a la misma.

## ROM, CPU y bus (G1)

- *TMNT2.* **«Conformidad de la CPU con este bus» se probó de tres maneras:** las SingleStepTests con la cabecera de la placa del
  juego (`m68k_sst.py --nucleo nucleos/m68k --host CARPETA_DE_SU_m68k_host.h`), la ROM de la CPU volcada de MAME (`mame/volcar_programa.lua`)
  contra la que carga el juego, byte a byte y en cada set, y unas lecturas de direcciones sin dispositivo en los dos lados. Las
  SingleStepTests no usan el bus del juego (cada prueba lleva su RAM): lo que prueban es que el núcleo y la cabecera de la placa son
  compatibles.
- *TMNT2.* **Lo medido en MAME antes de escribir el bus:** qué se lee donde no hay dispositivo (0 en esta placa), y cuánto de la
  ventana de ROM tiene datos. Sunset leía 0xFF y nadie lo había medido: lo corrigió una lista de direcciones leídas en los dos lados, que
  hoy es parte de las pruebas comunes (`LECTURAS`).
- *Sunset Riders.* **Una prueba que nunca corrió de verdad:** las SingleStepTests con la cabecera de la placa daban por buena la de la
  placa mínima, porque en Windows un `#include` entre comillas mira antes en las carpetas de quien lo incluye que en los `-I`. Pasaban
  mientras las dos estructuras se parecían, y al cambiar una se caían todas.
- *Double Dragon.* **Un programa inventado puede llegar tarde al arranque:** la familia del 6800 lee su vector al reiniciarse, antes de que
  corra el guion de Lua. El guion pone el programa y además el PC (`nucleos/hd6301/pruebas/programa_hd6301.lua`).
- *Todos.* **En un set «merged» los nombres no bastan:** los clones van en carpetas y algún archivo tiene otro nombre que el de la ficha (14
  en `sf2ce.zip` de MAME 0.289). Por tamaño y CRC-32 aparecen todos, y así los buscan los juegos, `arcade` y `validar_juego.py --roms`.
- *CPS1.* **`mame -listxml` no dice en qué orden de bytes entra una ROM.** Dos archivos con los mismos datos en la ficha pueden cargarse uno
  derecho y otro intercambiado (`ghouls` tiene de los dos), y su CRC-32 es correcto en ambos casos. Se deduce volcando la región de MAME y
  buscando en ella el SHA-1 de cada archivo, derecho e intercambiado: lo hace `medir_juego.py`, que lo anota en `tools/rarezas.py` del juego.
- *CPS1.* **Una región puede medir más que sus archivos.** En `willow`, los gráficos suman 3 MB y la región de MAME es de 4; en `ghouls`, la de
  voces no tiene ningún archivo y se lee 0xFF. El tamaño y el relleno se toman de la región de MAME, no de la suma.
- *Todos.* **Un AddressSanitizer que no estaba corriendo:** en Windows, clang compila con `-fsanitize=address` pero el programa no arranca,
  porque su DLL no está en el PATH, y la prueba usaba sin avisar la versión sin él. La carpeta la dice
  `clang -print-file-name=clang_rt.asan_dynamic-x86_64.dll` (`nucleos/zip/test_zip.py`).
- *Ponpoko.* **Las ROM con los cables cruzados no se descifran leyendo código.** Se compara cada archivo con lo que la CPU o el vídeo ven en MAME,
  de lo más simple a lo más raro: los datos cruzados siempre igual, las direcciones cruzadas dentro de grupos de 2 a 64 bytes, y los datos según
  unos bits de la dirección. Lo hace `placas/namco-pacman/tools/cables.py`, y solo vale lo que explica todos los bytes del tramo.
- *Birdiy.* **Para qué sirve cada salida de un latch se pregunta con un programa inventado,** no mirando el juego: Birdiy nunca escribe en la
  del sonido porque en su placa está siempre encendido, y de verlo correr no se sabe. El programa deja puestos un tono y una imagen, prueba las
  ocho salidas una por una y compara lo que MAME da en cada paso (`programa_del_latch`, en `placas/namco-pacman/tools/medir_juego.py`). Con otro
  igual se ve para dónde se mueven los sprites: los de esa placa van girados 180 grados.
- *Crush Roller.* **Una protección se busca en los espejos de los puertos.** Se leen todas las direcciones de cada puerto al encender: en casi todos
  los juegos dan lo mismo, y aquí los interruptores contestaban 0x1F en vez de 0. Sin eso, la medición salía bien y el fallo aparecía en G1.

## Arranque y tiempos (G2)

- **Los ciclos se miden en cuanto arranca.** Con un `install_read_tap` en una dirección que el juego lea mucho (el perro guardián,
  por ejemplo), se miden los ciclos
entre lecturas consecutivas en MAME y se comparan con la suma de lo que cuenta el modelo propio, bucle por bucle. Un
ciclo de más o de menos por instrucción en un bucle de 300 000 vueltas son 6 fotogramas de desfase (Simpsons, `TST`
extendido). El modelo de ciclos «aproximado» no se acepta sin esta medida.
- *CPS1.* **Tres cosas de tiempo del 68000 que el núcleo no cuenta y que separan de MAME en pocos cuadros:** (1) la IRQ por
  autovector espera al reloj E (dura de 49 a 58 ciclos, no 44); (2) el 68000 decide si la atiende antes de terminar la instrucción,
  casi siempre al pedir la palabra siguiente, y eso cambia de una instrucción a otra (`nucleos/m68k_irq`); (3) `ADDQ.L` y `SUBQ.L
  #,An` duran 8 ciclos en MAME y en el manual, y el núcleo cuenta 6. Con las tres, 3000 IRQ de cada juego caen en el mismo ciclo y
  PC que en MAME y los volcados salen idénticos, pila incluida. Otro juego con un 68000 debe probar las tres antes de dar por
  inevitable una diferencia en el punto de la IRQ. Ya están hechas en `nucleos/m68k_placa/m68k_tiempo.h` y las aplica el
  planificador común: la placa solo pone sus tres campos en su estructura (`juegos/snowbros/src/snowbros_placa.h` es el ejemplo).
- *Snow Bros.* **Con varias IRQ por cuadro,** el inicio de cada línea se redondea hacia abajo al pasarlo a ciclos de la CPU. Hacia
  arriba, algunas IRQ entraban una instrucción más tarde que en MAME. Y cuando la línea cae en un ciclo exacto, es el ciclo
  anterior: MAME trunca el periodo del cuadro en attosegundos y queda una pizca antes. En Snow Bros pasa cada 23 fotogramas y solo
  se vio en una partida larga, en el fotograma 13524.
- *Pengo.* **Con una sola CPU, esa pizca tarda en notarse.** En los primeros 41 cuadros, MAME detiene la CPU unas veces en el ciclo justo y
  otras en el anterior, y si una instrucción acaba ahí la IRQ entra una más tarde o no. No depende de la instrucción (se midieron las del
  Z80 una por una), sino de cómo redondea MAME el tramo que corre hasta el vblank. La cuenta está en `una_pizca_antes`
  (`placas/comun/src/planificador.c`) y la placa la pide con `una_cpu`. Pac-Man tiene los mismos relojes y nunca cayó en el empate.
- *Pengo.* **Una entrada mantenida no siempre es una entrada larga:** en MAME la moneda es un pulso de dos cuadros por mucho que se apriete
  (`PORT_IMPULSE`). El juego espera a que pase sin hacer nada más, y con la tecla mantenida se quedaba parado.
- *Snow Bros.* **Lo que MAME arma tarde:** el perro guardián de esta placa no cuenta hasta el primer toque.
- *Simpsons.* **Una CPU sin SingleStepTests se mide en MAME con un programa inventado:** uno que pasa por cada instrucción con cada modo, con
  registros y banderas al azar, puesto en lugar del programa del juego, y se comparan todos los accesos con su ciclo
  (`nucleos/konami/pruebas`). Salieron de ahí los ciclos de toda la CPU Konami, y la huella de lo que anotó MAME deja la prueba corriendo
  sin MAME ni ROM.
- *Simpsons.* **Si la CPU de MAME cuenta cada acceso en su ciclo, el núcleo también tiene que hacerlo.** Con los ciclos sumados al final de
  la instrucción, una que cruza el vblank ve los chips como estaban antes o después de lo debido. La placa pone `plan_placa.exacta` y su bus
  llama a `PLAN_AL_DIA`.
- *Simpsons.* **Los mandos se leen cuando MAME dibuja,** y con `VIDEO_UPDATE_AFTER_VBLANK` eso es al terminar el vblank y no al empezar.
  Leídos al empezar, en una partida de cuatro jugadores la RAM difería en 5 cuadros de 4000 y se volvía a igualar. El cuadro de la placa
  empieza donde MAME lee los mandos (`.cuadro` de su `ArcadeMaquina`).
- *TMNT2.* **El indicador de vblank de un puerto incluye el final:** el bit NVBLK de TMNT2 vale 0 desde la línea de inicio del
  vblank (`vbstart`) hasta la línea `vbend` del cuadro siguiente. Con solo la parte de arriba, 9 de las 64 primeras lecturas del
  arranque salían mal. Lo midió un volcado de las lecturas (`R main … primeras 64`) en el estado inicial.
- *TMNT2.* **Lo que se lee donde no hay lectura:** 0 (se midió con `read_u16` en MAME), también en las direcciones que solo tienen
  escritura.
- *TMNT2.* **G2.2 con el watchdog:** `medir_tiempos.lua`, `--medir-irq` y `--medir-watchdog` comparan el ciclo de cada IRQ y de cada
  toque. La diferencia tiene que ser siempre la misma: MAME anota el principio del acceso y aquí, el final. Que «no tenga deriva» no
  basta. TMNT2 se cerró con la IRQ entre 17 y 61 ciclos antes que en MAME, y de ahí salían las diferencias de la pila, de la RAM del Z80 y
  del audio que quedaron acotadas cuatro días: con los tiempos del 68000 (arriba) desaparecieron las tres.
- **Lo que MAME aplica al actualizar las entradas no se aplica al leerlas.** MAME muestrea los controles una vez por cuadro, en el
  vblank, y ahí decide también si el bloqueo de monedas deja ver la moneda. La placa CPS1 lo miraba al leer: en una partida larga de
  Final Fight la RAM difería unos 20 cuadros y luego volvía a coincidir. Una diferencia corta que se arregla sola puede ser el
  instante de un muestreo.
- *King of Dragons.* **Las monedas 3 y 4 de CPS1 tienen su propio bloqueo,** aparte del de las monedas 1 y 2 (0x800030): el byte bajo del
  registro 0x34 del CPS-B, con un bit por moneda que cambia de un juego a otro. Mientras el juego no lo escribe están abiertas, así que
  el perfil de la E/S, que se mide con el juego parado, salía igual sin él; la partida de tres jugadores se separaba de MAME en el cuadro
  2741. Lo que una entrada contesta puede depender de un registro que nadie ha escrito todavía: `perfil_es.lua` prueba ahora los 32.
- *TMNT2.* **El botón Start depende del set, no del juego** (medido en G6): `tmnt2` y `tmht24pe` no lo tienen (la partida se arranca
  con el botón 1) y los otros cinco sets sí. Antes de dar una entrada por buena, lee los puertos de cada set en MAME, no solo los
  del padre.
- *Final Fight.* **Los scripts de MAME y el perfil de E/S de la placa pueden suponer los controles de los juegos que ya están.** En
  CPS1 daban por hechos seis botones y un interruptor de prueba que no es de palanca; `ffight` tiene tres botones y el interruptor
  de palanca.
- *Double Dragon.* **Si dos CPU comparten memoria, se corren en los mismos tramos que MAME** (`placas/comun/src/reparto.h`). Para saber dónde los
  corta hacen falta todos los relojes de la máquina, también los de los chips que en G2 todavía no suenan: el YM2151 y los MSM5205 cortan tramos
  aunque nadie los oiga, y sin ellos las otras CPU ven la memoria común en otro momento.
- *Double Dragon.* **Al acabarse un tramo, la CPU de MAME no para en cualquier ciclo:** mira si le queda tiempo antes de cada acceso, pero no entre
  dos ciclos internos seguidos. Si se le acaba a la mitad de esos, los termina y se pasa. La que se pasa no alarga el tramo de las demás; la que se
  queda corta sí lo acorta. En 6000 cuadros solo cambiaba 2 interrupciones y 4 escrituras.
- *Double Dragon II.* **Un juego puede salir idéntico con una regla equivocada.** La de dónde se para el HD6309 estaba mal, y los 8 sets de Double
  Dragon daban lo mismo con ella y sin ella: su programa no pasa por ahí. El segundo juego de la placa la descubrió. Lo que un juego no distingue se
  escribe como «no medido», no como cierto.
- *Double Dragon II.* **Con varias CPU, lo primero que difiere no es la causa.** Un tramo que se corta en otro ciclo se vuelve a igualar en la
  siguiente línea, así que se rastrea hacia atrás hasta el último reloj en que todas iban iguales. Una interrupción que caía mal en un `MUL` venía
  de un `TFR` anterior, y la regla que parecía explicarla dejaba mal otras 236.
- *Double Dragon II.* **Una regla de tiempos se elige midiendo sus variantes,** no la primera que arregla el caso: cada una se corre contra los
  ciclos de todas las interrupciones de MAME (`medir_tiempos.lua` y `--medir-irq`; unas 100 000 por cada 6000 cuadros, 40 s para 15 variantes).
  Se queda la que da 0 cuando sus vecinas empeoran. Si dos dan lo mismo, falta una corrida que las distinga.
- *Double Dragon II.* **El orden de dos escrituras de una misma instrucción también cuenta,** si el tramo se acaba entre ellas: `EX (SP),HL` empieza
  por el byte alto, y eso cambiaba 1 cuadro de 84 000. La prueba de los accesos compara ahora ciclo, dirección y valor.
- *Double Dragon II.* **Un guion de MAME que pone la entrada con `emu.add_machine_frame_notifier` va un cuadro tarde.** Los del repo usan
  `emu.register_frame_done`; uno de un solo uso que no lo haga mide otra partida.
- *CPS1.* **MAME también se cae.** Con `pokonyan`, MAME 0.289 termina con una violación de acceso al leer el registro del CPS-B donde otros
  juegos tienen los botones 4 a 6, porque busca un puerto que ese set no declara. Un guion que recorre toda la E/S lo encuentra; el volcado
  marca esa palabra como no leída (`----`) y la prueba la salta en los dos lados.
- *Naughty Mouse.* **En qué vector entra una interrupción se ve en la pila, no en el bus.** Las lecturas de la página de `I` engañan: aquí es la
  0, y ahí también hay código. Al empezar una rutina de interrupción, lo último apilado es el PC de la instrucción que se cortó
  (`placas/namco-pacman/mame/medir_juego.lua`).
- *Ponpoko.* **Los mandos se piden por su nombre, no por su bit.** En la placa de Pac-Man hay juegos con las entradas activas altas y otros con las
  bajas, y el mismo botón en otro lado. Con `P1 Up` o `Coin 1`, un solo guion de MAME sirve para todos.
- *Birdiy.* **Un registro con espejos se vigila en todos ellos.** El juego borra 64 bytes desde 0x50C0, que son 64 toques al perro guardián, y el
  guion de MAME solo contaba el primero: parecía que sobraban 63 toques en el recompilado.
- *Warriors of Fate.* **Con RAM común entre dos CPU, importa dónde corta MAME cada tramo.** MAME corre una CPU hasta el fin del tramo y luego la
  otra; lo que una escribe, la otra lo ve en el tramo siguiente. Si los cortes son los mismos, el volcado sale idéntico sin correr las dos ciclo a
  ciclo. En las placas QSound de CPS1 son cuatro: cada IRQ del Z80 (250 por segundo), la línea 0, el fin del vblank y el fin del reconocimiento de
  la IRQ del 68000. Una IRQ del Z80 se pide en un corte y se atiende en el tramo siguiente. Los de cada placa se encuentran anotando en MAME, en
  cada acceso a la RAM común, el ciclo de las dos CPU.
- *The Punisher.* **Dos IRQ pueden ser una.** El juego tiene cerradas las interrupciones mientras lee su EEPROM y las abre, con la del cuadro
  anterior esperando, unos ciclos antes del vblank. En MAME la línea sigue puesta hasta que el 68000 termina de reconocerla, así que la nueva cae
  sobre la que ya estaba y se van las dos juntas. Aquí se atendían dos, y desde ahí todo iba un manejador más tarde (3314 ciclos). Se vio
  anotando en los dos lados cada acceso con su ciclo: un salto así, sin ninguna lectura distinta antes, es una interrupción de más o de menos. Lo
  hace el planificador para todas las placas (`irq_suelta`).
- *Cadillacs and Dinosaurs.* **Un CPS-B puede encender las tres capas con los mismos bits.** Lo que mida una capa sola no puede contar con apagar
  las otras: `medir_video.lua` pone SCROLL1 atrás de la que mide y apaga SCROLL3 en el CPS-A.
- *Warriors of Fate.* **La ROM de un dispositivo no está en el set.** La del QSound (`dl-1425.bin`) va en `qsound.zip`. En la ficha y en la tabla
  se llama `qsound/dl-1425.bin`, y el cargador y `arcade` buscan también en `qsound.zip` o en la carpeta `qsound/`, con las demás o junto a la del
  juego.
- *Neo Geo.* **Cada temporizador de MAME corta el tramo de las CPU,** no solo las IRQ: la línea, los del YM2610, los pulsos del reloj
  (la BIOS lo pone a 4096 Hz) y la mezcla de 50 Hz. Todos van en el reparto (`placas/comun/src/reparto.c`).
- *Neo Geo.* **El 68000 de MAME corta a media instrucción,** también dentro de la entrada a una IRQ, antes de leer el vector. Las demás
  CPU corren hasta ahí antes de que siga, y la muestra del volcado se toma en ese acceso. Con un latch hacia el Z80, además, el
  corte es el ciclo en que escribe (no 4 después) y le sigue un tramo de `perfect_quantum(50 us)`.
- *Neo Geo.* **La VRAM no se lee por el bus:** el chip de vídeo da la palabra que ya tenía guardada de la dirección.

## Recompilación (G3)

- *X-Men.* **El puntero puede estar en los datos de un nivel.** En `xmen2pu` y `xmenua`, la rutina de un enemigo solo aparece en un
  registro de datos con palabras sueltas a los lados: nada dice que sea código, y el análisis se la salta (7 instrucciones). Los
  clones se habían validado 3000 cuadros y salió al jugarlos 12 000. La cubre la traza de una partida (`CON_TRAZA` en su prueba).
- *CPS1.* **Lo que no se encuentra suele ser una tabla mal leída, no falta de traza.** La métrica da la primera dirección que falta
  y una sonda con el intérprete, por dónde se llega. En CPS1 salieron registros de dos palabras, tablas que se cargan antes de una
  rama, punteros con entradas sin usar y una tabla vecina que se leía una entrada de más. Se arregla el análisis, sin direcciones
  fijas, y la prueba lleva el caso en el programa inventado (`nucleos/m68k_gen/pruebas/programa.py`).
- *CPS1.* **Un destino partido en dos campos de un objeto:** en `ghouls` cada enemigo guarda la base de sus rutinas y, aparte, el
  desplazamiento de la que le toca, y otra rutina los suma y salta. Ninguna de las dos mitades apunta a código, y en `ghoulsu` quedaban 1239 de 176
  millones de instrucciones al intérprete, solo con una semilla. El recompilador saca del despachador qué campos son y suma lo que se escribe en ellos.
- *CPS1.* **Un salto fuera de rango es código de verdad:** en `sf2ce` un estado hace que el juego ejecute su propia tabla de saltos.
  El análisis no puede saberlo y lo cubre la traza.
- *CPS1.* **Un juego puede ejecutar código que arma en RAM** (`sf2ce`: dos rutinas ofuscadas en la RAM de vídeo, con un salto
  calculado). Se ve en la métrica como «RAM». La placa reconoce el bucle que las arma (`copias`), se traducen y el despachador
  comprueba los bytes antes de usarlas; una semilla puede no llegar a todas, así que se prueba con varias.
- *CPS1.* **Los clones que copian código a la RAM también se recompilan:** `sf2koryu` y `sf2m6` llevan 4 KB de la ROM a la RAM de
  trabajo con un bucle de copia y saltan allí. El recompilador reconoce el bucle (solo si además el programa llama a lo copiado) y
  comprueba contra la memoria **cada función por separado**, porque dentro del bloque hay variables que cambian. Sin eso quedaban 12
  385 instrucciones al intérprete en cada uno, que solo se ven recompilando **todos** los sets (`CPS1_CLONES=1`).
- *Cadillacs and Dinosaurs.* **Unos ceros en medio de una rutina no siempre son datos.** En `dinoj`, una versión tapó dos instrucciones con ceros,
  que son `ORI.B #0,D0` y no hacen nada. El generador los tomaba por datos y cortaba ahí la tabla de saltos: 18 instrucciones de 194 millones, solo
  en ese set y con una semilla. Ahora acepta hasta dos si van detrás de una llamada a código conocido.
- *Slam Masters.* **La traza de la prueba tapa lo que el análisis no ve.** G3 decía que faltaban unas pocas rutinas, pero la prueba recompila con la
  traza de varias partidas. Comparando lo que corre el intérprete con lo que se genera **sin** traza faltaban 1 200 instrucciones de 25 000, y quien
  recompila en su equipo no tiene ninguna traza. Eran cinco formas de saltar por una tabla, y arreglarlas en el análisis le dio rutinas a 101 de los
  176 sets de CPS1.
- *Slam Masters.* **El código que se arma en un objeto no tiene dirección fija.** Cada luchador lleva en su RAM una suma de comprobación que el
  programa descifra y llama ahí, y hay tres maneras de descifrarla. En vez de reconocer cada truco, la traza anota las rutinas que corren desde la RAM.
  Las llama con la dirección extendida con signo (`$FFFF92BE`): el bus es de 24 bits, pero el PC es de 32 y se apila entero, así que el código
  generado tiene que llevarlo completo. Sin eso el despachador no las encontraba.
- *TMNT2.* **Lo que el recompilado no había visto aparece jugando:** la cobertura de G3 (una traza corta) dejaba miles de
  instrucciones al intérprete en el jefe y el nivel 2. La mayoría colgaban de un despachador que recibe la tabla de punteros en un
  registro (`LEA tabla,a6` + `JMP`, más de 300 sitios): el generador aprendió a reconocer el patrón, sin direcciones fijas. El resto
  se cubre trazando una partida (`--trace` con `--avanzar`) y validando **con otra semilla**, que es la prueba que vale: 0
  instrucciones interpretadas. Hay que hacerlo con los 7 sets, no solo con el padre (G3 solo había compilado dos).
- *TMNT2.* **La regla de la IRQ ya estaba decidida en G2, y G3 solo la respeta:** `tmnt2_despues` (hoy `plan_despues`, del
  planificador común) corre tras cada instrucción en el intérprete (`m68k_run`) y en el código generado (la macro `AFTER`), y el
  código generado sale de su función en cuanto hay una IRQ que la máscara deja pasar; la entrada a la IRQ la hace el mismo bucle
  (`m68k_run_hybrid`). Se prueba comparando el ciclo y el PC de cada entrada (`--medir-irq`) en los dos caminos, y que la IRQ caiga
  en más de un punto del bucle de espera (si no, la prueba no distinguiría «por instrucción» de «por bloque»).
- **Intérprete y recompilado aceptan la IRQ en el mismo punto.** Si uno la mira por instrucción y el otro por bloque, las huellas no
  coinciden aunque el código sea correcto. Se prueba en los volcados.
- *TMNT2.* **Los modos de `tmnt2run`:** `--mode interp|recomp|validate`, los de todos los juegos. `--trace` solo en `interp` (el
  intérprete anota cada instrucción de ROM que ejecuta y `tmnt2recomp --trace` la suma al análisis); `--seed S` cambia la entrada de
  P1 (la semilla 1 es la de la ficha y la de MAME); `--forzar-wd K` hace caducar el watchdog en el cuadro K, que en una corrida
  normal no pasa y es la única forma de probar la salida del código generado por un reinicio.
- *TMNT2.* **El criterio se prueba también al revés:** con `--no-tables --no-spec` el análisis solo sigue el flujo desde los
  vectores (967 instrucciones) y el criterio sale PENDIENTE (12 millones de instrucciones interpretadas en 3000 cuadros); aun así
  `validate` da cero diferencias, así que el paso entre código generado e intérprete, función por función, también es exacto.
- *TMNT2.* **El código generado no se versiona y vale para un solo set:** las pruebas lo generan en una carpeta temporal y lo borran
  (compilarlo con `-O1` tarda unos 40 s con 8 hilos). Los seis clones cambian el programa del 68000: el código del padre con la ROM
  de `tmnt2a` da una diferencia en el cuadro 0, y `validate` la dice.
- *TMNT2.* **Lo que esta evidencia no cubre:** G3 anotó, sin haberlo mirado, que la entrada de la ficha quizá no salía de un tramo
  corto del juego (5 350 instrucciones de ROM ejecutadas en 3000 cuadros). Las capturas de G4 lo corrigen: esa entrada sí arranca la
  partida (el noticiero, «SCENE 1» y el nivel 1), y esas instrucciones incluyen su comienzo. Lo que sigue sin ejercitarse es lo que
  el nivel 1 no ejecuta (otros niveles, jefes y pantallas): el criterio se repite en G6. Las pruebas del generador necesitaban la
  ROM; la imagen sintética para correrlas sin ella llegó en G7.
- *Pengo.* **Código que se modifica solo:** el juego arma en la RAM un `BIT`, `SET` o `RES b,(HL)` y un `RET`, y salta ahí. Son 24 formas:
  la placa se las dice al generador (`copias`) y cada una se usa mientras la memoria tenga esos bytes. Y un salto por una tabla que se pasa
  en `DE` a una subrutina no se ve en la llamada: se le pregunta a la subrutina, como con los datos de detrás.
- *Pac-Man.* **Los datos que van detrás de una llamada** engañan al análisis de un Z80: la rutina los lee por la dirección de vuelta y
  regresa más allá. El generador corre un momento cada rutina llamada con el intérprete y mira a dónde vuelve
  (`nucleos/z80_gen`). Para saber si falta código no basta la partida del padre: se corrieron los 41 sets y se listó lo interpretado.
- *Double Dragon.* **Con bancos, seguir el código es saber qué hay en los registros.** Las formas que faltaban eran todas de esas: tablas con ceros
  entre sus entradas, tablas de tablas, una rutina corta que cambia el banco y vuelve, una rutina elegida entre varias ramas y una lista que se
  recorre hasta dar con la suya. El recorrido lleva ahora las constantes por las ramas y las llamadas (`nucleos/familia6809/familia6809_gen.h`), y no
  hizo falta ninguna traza. Las dos últimas solo salieron con la partida de G6: 3000 cuadros de la entrada al azar no pasaban por ahí.
- *Ponpoko.* **Una tabla de saltos leída de más puede tapar a otra.** El generador del Z80 lee una tabla hasta que sus entradas dejan de parecer
  código, y a veces se pasa: tomó por código el principio de la siguiente, que ya nadie leyó, y 995 instrucciones se quedaron para el intérprete.
  La primera solución fue dar esas direcciones a mano; la buena, que el generador lea también las tablas que otra tapó (`tablas_tapadas`, en
  `nucleos/z80_gen`). Si un juego pide direcciones a mano, antes se busca por qué no salieron solas.

## Vídeo (G4)

- *TMNT2.* **Cuando el hardware ya lo hizo otro juego, el vídeo se porta, no se escribe:** TMNT2 y Sunset comparten los chips y, en
  MAME, el dibujo (`tmnt2_state` hereda de `ssriders_state`). El vídeo de TMNT2 partió del `ss_video.c` de Sunset (mismo titular y
  licencia, con la procedencia en la ficha; hoy los dos usan `placas/konami-tmnt2/src/kt2_video.c`) y salió idéntico a MAME a la
  primera salvo dos cosas, que dieron las capturas: (1) **el origen de la imagen** (el área visible de TMNT2 empieza en la columna 8
  del cuadro de la placa, la de Sunset en la 16: con el origen en la 16 salía 8 píxeles desplazada) y (2) **el muestreo de un sprite
  con zoom y volteo** (hay que contar el píxel de origen desde el otro extremo del destino, no como «15 menos el del sentido
  normal»; con una escala inexacta cambia un píxel del borde y solo se vio en una silueta de la introducción).
- *CPS1.* **Lo que cambia entre sets de una misma placa va en una tabla:** los 81 sets dibujan con el mismo código y una fila que
  dice dónde tiene el CPS-B el control de capas, las prioridades y la paleta, qué mapeador de tiles lleva y qué particularidad de
  pirata aplica. Una prueba exige que la tabla tenga exactamente los sets de las fichas.
- *CPS1.* **Lo que G2 no ve, lo ve G4:** cinco piratas escriben registros de vídeo en direcciones que los demás no usan. El volcado
  de G2 salía igual porque esas escrituras no vuelven a leerse; sin atenderlas difieren de 23 a 29 de sus 30 capturas. Antes de dar
  G4 por hecha, repasa en MAME el mapa de memoria de **cada** set, no solo el del padre.
- *CPS1.* **Primero el desfase, después los píxeles:** si las capturas difieren sobre todo en fundidos y fondos que se mueven,
  guarda todos los fotogramas propios y busca cuál es idéntico a cada captura de MAME. En CPS1 era siempre el siguiente: la captura
  `k` es el estado al terminar el fotograma `k` (MAME dibuja al empezar el vblank y copia la tabla de sprites después), así que
  basta dibujar tras correr el fotograma, sin meter la imagen en la placa. Con ese arreglo salieron idénticas sin más.
- *TMNT2.* **Una captura cada tantos fotogramas no ve lo que cambia de un fotograma al siguiente:** las 60 y las 40 capturas salían
  idénticas y la prueba densa (una por fotograma, los 300 primeros) encontró 8 que no, todas en la autoprueba del arranque, donde la
  pantalla se redibuja casi a cada fotograma. Cuando una comparación difiere, se mide en este orden: (1) ¿las escrituras del 68000
  son las mismas, en orden, dirección y dato, y a qué ciclo?; (2) ¿es el estado igual al terminar el fotograma?; (3) ¿depende de cuándo se
  toma la foto? En TMNT2 las tres dieron «igual» y se dejó por imposible. Faltaba la cuarta: (4) ¿es la imagen de MAME una **mezcla de
  varios momentos**? Lo era: con cada escritura a los tiles, MAME dibuja antes las líneas que el haz ya terminó. Se ve comparando línea a
  línea la imagen de MAME con las fotos de antes y después de cada escritura. No todo sigue al haz: los sprites y las prioridades son
  los de ese dibujo, el scroll es el del principio del cuadro, y la paleta, la del vblank para toda la imagen.
- *TMNT2.* **Las sombras dependen del orden en que se dibujan los sprites,** y ninguna partida corta las junta. MAME los dibuja de adelante
  hacia atrás; el color de uno de detrás borra la sombra que tiene delante, salvo que él también dé sombra. Lo primero salió en 4 de 180
  capturas de una partida; lo segundo, solo en las 36 variantes que fuerzan la sombra en todos.
- *Snow Bros.* **La paleta que el juego no ha escrito** se ve en MAME con su color inicial, no en negro. Solo lo delató comparar un
  fotograma tras otro durante el arranque; las capturas cada 100 salían idénticas.
- *TMNT2.* **Las capturas de MAME:** `mame/captura.lua` guarda una cada N fotogramas con la entrada de la ficha; MAME guarda
  capturas también con `-video none` (`-snapshot_directory CARPETA`; salen en `CARPETA/<set>/0000.png`...) y miden 304 x 224, el
  área visible, no el cuadro entero. `oraculo.py imagenes REF OTRA --cada N` las compara píxel a píxel con las del programa del
  juego (`tmnt2run --png CARPETA --cada N`: `cuadro_<k + 1>.png` es la captura k) y, con `--diff`, guarda REF | OTRA | diferencia
  x4. No necesita Pillow: lee los cinco filtros de PNG con la biblioteca estándar. Se miran muchas capturas, no doce: 60 con la
  entrada de la ficha (incluido un fundido con atenuación real), 40 con una entrada al azar (la partida, con enemigos y zoom) y las
  de los clones.
- *TMNT2.* **Sombras y atenuación:** en 6000 fotogramas de partida el juego solo usó la atenuación (los fundidos), nunca la sombra
  ni el resaltado, así que esas dos se comparan forzando los registros (`mame/variantes.lua` y `tmnt2run --variantes`: 36
  combinaciones). Un tap de escritura sobre la RAM de sprites, como el de Sunset, no sirve para forzar la sombra en TMNT2, porque la
  protección escribe esa RAM sin pasar por el bus: el bit se pone en la RAM justo antes de que el juego pida la copia al búfer del
  K053245 (el tap está en 0x5A000C).
- *TMNT2.* **Lo nuevo de la placa fue la protección:** el 053990 de TMNT2 arma los sprites a partir de una entrada de la ROM y de
  las variables del objeto, en vez de dejar que el juego escriba los atributos. Se escribió de nuevo desde el comportamiento de MAME
  y se comprobó con la **RAM de sprites como región del oráculo**: que `spr` sea idéntica a la de MAME en 1500 cuadros prueba la
  protección sin mirar un solo píxel (la curva de zoom es una aproximación de MAME, así que se comprueba que salga lo mismo, no que
  sea la real). Una región nueva obliga a declararla en la ficha, en el emisor propio y en el script de MAME, en el mismo orden en
  la línea `H`.
- *CPS1.* **Di qué funciones usó de verdad la corrida:** en 18 000 fotogramas, `sf2` y `sf2ce` usaron el desplazamiento por línea en
  casi todos, bloques de sprites en la mayoría y de tres a cinco órdenes de capas. El volteo de pantalla no lo toca la entrada de
  prueba: se comparó aparte, con el interruptor puesto en MAME y en una copia temporal del corredor.
- *CPS1.* **Una regla que falla cada 16 cuadros va corrida uno.** El parpadeo de las estrellas de `strider` cambia de color cada 16 cuadros, y
  solo diferían las capturas en los múltiplos de 16: el cuadro que se dibuja ya está contado. Se midió con una paleta numerada, en la que el color
  de cada píxel dice su índice, y un modelo en Python que dio 668 capturas iguales antes de escribir el C.
- *CPS1.* **Con el monitor de pie, MAME gira también las capturas.** Se comparan con `-norotate`, porque la placa dibuja acostado y gira la
  ventana (`varth`, `1941` y `mercs`; antes, Pac-Man).
- *TMNT2.* **Mirar antes de afirmar:** G3 dejó anotado, sin medirlo, que la entrada de prueba quizá no salía del modo de atracción.
  Las capturas mostraron lo contrario: el botón 1 de los fotogramas 800-809 arranca la partida (`tmnt2` no tiene Start), con el
  noticiero de April hacia el fotograma 900, «SCENE 1» hacia el 1250 y el nivel 1 desde el 1500.
- *Pac-Man.* **MAME corta el cuadro a media instrucción,** y lo que esa instrucción escribe después no sale en su imagen. Se vio en 4
  píxeles de un cuadro de 600. Para encontrar el resto de los casos sin esperarlos en el juego, un programa inventado escribe al azar
  en todo lo que se ve, con todas las instrucciones que escriben, y corre en los dos lados. Ya es parte del chasis: la clase `AlAzar` de
  `placas/comun/tests/programa_al_azar.py`, para cualquier juego con un Z80.

## Sonido (G5)

- *CPS1.* **Se puede pedir audio idéntico, no parecido.** Hace falta generar cada chip a la misma frecuencia que MAME (YM2151 a 55
  930 Hz, entera; OKI a 7575 Hz), sacar sus muestras hasta el instante de cada acceso, inclusive, y mezclar en los mismos bloques de
  MAME (50 por segundo) con su remuestreador. Con eso el WAV sale muestra a muestra igual al de `mame -wavwrite` y no hacen falta
  correlaciones. En CPS1 con MAME 0.289 el WAV sale idéntico con y sin `-sound none` (medido).
- *Snow Bros.* **El audio puede salir igual muestra a muestra** también con un chip nuevo: se porta el núcleo que usa MAME, sus
  muestras se generan a la frecuencia entera de MAME hasta el instante de cada escritura y se mezclan en bloques, 50 por segundo,
  con `nucleos/remuestreo`. Si MAME usa un núcleo permisivo que no es MIT, conviene por esto sobre uno MIT distinto.
- *CPS1.* **Núcleos:** el Z80 y el generador del YM2151 ya estaban; se añadieron `nucleos/okim6295` y `nucleos/remuestreo` (ports de
  MAME, BSD-3-Clause, porque no apareció ninguno MIT del chip) y los temporizadores del YM2151
  (`nucleos/ym2151/opm_temporizadores.c`). La placa (`placas/cps1/src/cps1_sonido.c`) es común a los cuatro juegos.
- *TMNT2.* **Cuando la familia de hardware ya la hizo otro juego, el sonido se porta del que sigue a MAME:** el de TMNT2 partió del
  `ss_sonido.c` de Sunset Riders (hoy los dos, y Simpsons, usan `nucleos/konami_sonido`; en MAME, `tmnt2_state` y `ssriders_state`
  comparten el mapa del Z80 y los mismos chips) con lo que cambia en este arcade: la mezcla del K053260 (0,75 y no 0,70), la ROM de
  muestras (2 MB) y el programa del Z80. No hizo falta tocar el modelo de tiempo. El YM2151 pasó a un núcleo común, `nucleos/ym2151`
  (copia con procedencia del port de ymfm de Sunset, con su aviso BSD-3-Clause y una prueba que fija su salida); el Z80 y el K053260
  ya estaban.
- *TMNT2.* **Las CPU se reparten el tiempo en franjas, como en MAME.** Una franja acaba en el vblank o cuando vence un temporizador (aquí, cada
  disparo del K053260); en ella corre primero el 68000 y luego el Z80, y los dos acaban la instrucción que cruza el límite. Con el Z80 al
  día tras cada instrucción del 68000, que parece más fiel, una lectura de más o de menos de un latch cambiaba el orden de las notas en las
  partidas largas. Los chips generan su audio de forma perezosa, hasta el instante de cada acceso del Z80, inclusive. Todo se mide en
  ciclos del 68000 (el Z80 son 2 por T). Los timers del YM2151 y el temporizador del NMI del K053260 viven en el
  módulo del juego y cuentan con la parte fraccionaria arrastrada: sin eso la deriva respecto de MAME llega a ~10 ppm (medido en
  Sunset).
- *CPS1.* **El Z80 puede ir detrás del 68000** y alcanzarlo una vez por cuadro: basta con que cada escritura en los latches lleve su
  instante. El reloj del Z80 sale del del 68000 con enteros (ciclos × 3 579 545 / reloj).
- *Snow Bros.* **Un Z80 con puertos de E/S se calibra contra MAME.** MAME hace cada acceso a puerto 2 ciclos T antes de la marca de
  las SingleStepTests, enciende el Z80 con IX = IY = 0xFFFF y solo la bandera Z, y aplica la escritura del 68000 al latch al empezar
  su ciclo de bus (4 ciclos del 68000 antes de lo que lleva `g->cyc`, como en CPS1).
- *Snow Bros.* **`nucleos/z80` escribe `EX (SP),HL` al revés** (primero el byte bajo; el chip escribe primero el alto). Solo se nota
  en una foto a media instrucción, y Snow Bros lo corrige en su placa.
- *TMNT2.* **La RAM del Z80 del oráculo es la que deja la última franja que corrió,** no la del instante en que se lee el vector
  (`docs/ORACULO.md`), a media instrucción si la franja acaba ahí. La región nueva `zram` obliga a declararla en la ficha, en el emisor
  propio y en el script de MAME, en el mismo orden de la línea `H`.
- *CPS1.* **La RAM del Z80 no se muestrea donde en TMNT2** (ver `docs/ORACULO.md`): aquí MAME junta las CPU al reconocer la IRQ. Se
  encontró barriendo el instante. El avance del Z80 en el vblank tiene que quedarse un poco antes, para que la instrucción que cruza
  ese instante se ejecute cuando ya se sabe cuál es; si no, alguna escritura suelta cae en el cuadro contiguo y `oraculo.py
  comparar` la cuenta.
- *Snow Bros.* **La RAM del Z80 puede quedar idéntica; no la des por «pila que no se puede igualar».** MAME para al Z80 en la hora
  exacta de la línea que pidió la IRQ, con su fracción y a media instrucción. La foto corre hasta ese ciclo del Z80 y deshace lo que
  la instrucción en curso escribe después (el dato cae un T después de empezar su ciclo M). En Snow Bros se pasó de 240 cuadros
  distintos de 6000 a ninguno. Para encontrarlo sirvió anotar las escrituras en RAM alrededor de cada muestra y buscar qué instante
  explica la RAM de MAME: si siempre hay uno, es cuestión de tiempos; si no lo hay, el Z80 ejecutó otra cosa.
- *TMNT2.* **Qué se compara:** (1) lo que el Z80 escribe en los chips (los flujos `W audio`): el mismo orden y valor; (2) la RAM del
  Z80 en cada cuadro; (3) el audio, con `mame -wavwrite` (no puede ir con `-sound none`: sale en silencio; con `-video none
  -nothrottle` MAME corre unas 3,6 veces más rápido que el tiempo real) contra `tmnt2run --wav`. `oraculo.py audio` pide numpy; si
  no está instalado, sirve `tools/inventario/audio_cmp.c`, que usa solo la biblioteca estándar de C (se compila en las pruebas): da
  el cociente de niveles y la correlación del nivel por segundo y de la envolvente de 10 ms, que son las cifras con que se compara
  con Sunset.
- *CPS1.* **Comparar el sonido en todos los sets, no solo en el padre.** Cuatro piratas (`sf2level`, `sf2m3`, `sf2m8`, `sf2re`)
  tienen los latches en 0x800190 y 0x800198: lo que escribe el 68000 salía igual que en MAME y solo divergía el Z80.
- *TMNT2.* **Un experimento que salió negativo, y vale anotarlo:** la RAM del Z80 difería de MAME en 1 byte de cada 55 cuadros. Si
  fuera un desfase constante del instante del corte, desplazarlo lo arreglaría: se probó de -16 a +16 ciclos del 68000 y la cifra no
  bajaba, así que no lo era. Se anotó acotado en vez de ajustar una constante hasta que saliera, y fue lo correcto: la causa eran dos
  cosas a la vez, los tiempos del 68000 y las franjas. Lo que queda acotado se vuelve a mirar cuando otro juego aprende algo nuevo.
- *TMNT2.* **`-march=native` cambia el audio en ±1:** las instrucciones FMA redondean una vez donde MAME redondea dos. Se compila sin él.
- *TMNT2.* **Lo que este juego ejerce y Sunset no:** el ADPCM del K053260 (el registro 0x2A recibe 0x40, la voz 2 en ADPCM, 151
  veces en 6000 cuadros): el audio sale dentro de lo medido en Sunset con ese camino incluido, aunque no se separó cuánto aporta.
- *CPS1.* **El fallo que solo aparece jugando:** el Z80 veía algún comando de sonido medio cuadro tarde. MAME pone el valor en el
  latch al *empezar* el ciclo de bus de la escritura, y el contador de la placa ya trae los 4 ciclos de ese acceso; una lectura del
  Z80 a menos de un ciclo de la escritura veía el valor viejo. El arranque y la demostración (G5) no caían nunca en esa ventana; las
  partidas de 10 minutos, sí (audio distinto en `sfzch` y `sf2hf`). Para hallarlo: comparar la partida, y en el primer evento
  distinto anotar en los dos lados el instante de cada escritura y lectura del latch **con fracción de ciclo**.
- *CPS1.* **Otras dos de esa misma foto**, también de un fotograma en 36 000: `LDI`, `LDIR` y compañía escriben en su ciclo 11 y no
  en los últimos tres, como se daba por hecho; y si entre el reconocimiento de la IRQ y la lectura del vector vence un temporizador
  del YM2151, MAME parte ahí su turno y lleva el Z80 hasta él. Con las tres, las partidas largas salen iguales en todas las
  regiones.
- *CPS1.* **MAME cuenta el tiempo en attosegundos enteros por ciclo:** a 12 MHz el 68000 pierde 1/3 de attosegundo por ciclo, y a
  los pocos minutos la muestra de la RAM del Z80 que hace MAME cae unas milésimas de ciclo antes que la exacta. Si la exacta pasa de
  un ciclo entero por menos que eso, MAME está en el anterior (3 fotogramas de unas 144 000 en partidas largas). La foto del volcado
  hace la misma cuenta; la emulación no cambia. Antes de dar por acotada una diferencia «de un solo fotograma», mide **qué la separa
  del instante de la muestra**: aquí en las tres era una escritura empezada 1,00 ciclos antes.
- *Willow.* **Un límite medido en un solo caso puede quedar corto por uno.** El temporizador del YM2151 partía el turno de MAME «hasta 17
  ciclos» después del reconocimiento de la IRQ, por lo visto en `sf2`; en `willow` lo parte a 17,998 (un cuadro de 35 885). Antes de mover
  un número así, busca en las partidas que ya salen iguales los cuadros que distinguen un valor de otro: a 19,37 y a 21,36 ya no lo parte.
- *Snow Bros.* **MAME trunca los relojes a attosegundos enteros.** Un Z80 a 6 MHz tarda 166 666 666 666 as por ciclo y en 500 s una
  muestra de audio puede caer en la vecina. Se demuestra compilando una copia con ese reloj truncado (el WAV sale idéntico). Al
  principio se acotó; hoy la hora de cada escritura se cuenta como MAME (`plan_muestra`, en `placas/comun/src/planificador.h`) y no hace
  falta: con otros interruptores salía ya a los 46 s.
- *Knights of the Round.* **En esa cuenta solo se trunca el ciclo de la CPU, no la muestra:** MAME multiplica la hora por la frecuencia.
  Truncando los dos, los errores se anulan, el WAV sale igual de mal y parece que la causa es otra (7 muestras de 29 millones, por una
  escritura al YM2151 a 1,4 millonésimas del borde). La cuenta de `plan_muestra` es esa, así que ese audio no necesita acotarse.
- *Pac-Man.* **Para medir un chip de sonido en MAME,** se graba con `-samplerate` a la frecuencia del propio chip: sin el remuestreador de
  por medio, cada muestra del WAV es una del chip, y se ve en qué ciclo vale cada escritura.
- *Pac-Man.* **La última mezcla de la grabación no se compara:** al cerrarse, MAME la hace con lo que lleva, aunque le falte emular su
  final. Se nota solo si el último cuadro del volcado acaba justo después de empezar una (4 de 41 sets).
- *Double Dragon.* **Un clon puede tardar más en sonar:** los sets japoneses no tocan nada hasta el cuadro 786, y con los 600 cuadros de costumbre la
  prueba comparaba silencio con silencio. Por eso falla si MAME no grabó nada; se alarga la corrida de los clones (`CUADROS_CLON`).
- *Double Dragon.* **Para saber en qué muestra cae una hora hay que usar todos sus dígitos.** Al multiplicar los attosegundos por la frecuencia se
  tiraban los nueve últimos para que cupiera en 64 bits, y una escritura al YM2151 que caía a 6 millonésimas del borde iba a la muestra anterior:
  908 muestras distintas en casi 9 minutos, todas en el segundo 485. Se multiplica en dos partes y se suma lo que lleva la segunda. Las partidas de
  12 000 cuadros no lo veían.
- *Double Dragon II.* **Una CPU puede ir hasta un ciclo detrás de la última mezcla.** Lo que escribe entonces tiene una hora anterior, y restar sin
  signo daba la vuelta: el YM2151 sacaba un millón de muestras de más y luego se quedaba mudo. Pasó en el segundo 48 justo, donde el ciclo del Z80 y
  la mezcla coinciden salvo por 2,5 billonésimas de segundo.
- *Neo Geo.* **El YM2610 no usa el AY8910 de MAME:** su SSG es el de ymfm, con fidelidad media (9 pasos promediados en 2 muestras),
  en `ymfm_mame.h` y `ymfm_opn.cpp`. Los ADPCM, la FM y el SSG salen así idénticos muestra a muestra (`nucleos/ym2610`).
- *Neo Geo.* **La frecuencia entera del flujo mueve el temporizador B** (55 555 Hz del YM2610): se cuenta en muestras generadas, no en
  ciclos del chip.
- *Neo Geo.* **El bit de ocupado sobrevive al reset del chip:** en MAME lo guarda el dispositivo, no ymfm.
- **Un chip nuevo se compara también con su original, sin juego:** la misma secuencia de escrituras al azar en los dos, muestra a
  muestra, con los puertos y la IRQ (`nucleos/ym2610/cmp_ym2610.cpp`). Encuentra lo que un juego no toca en 3000 cuadros.

## Partida (G6)

- *TMNT2.* **Hay que jugar de verdad, no solo arrancar:** la entrada al azar se quedaba en la primera pantalla. Una que camina y
  ataca (`tmnt2run --avanzar`, repetida en el Lua de MAME como `MAME_ENTRADA=avanzar`, con `--jugadores N`) recorre el nivel 1 con
  su jefe y entra en el 2, y toda la partida se compara con MAME, región por región. Para afirmar «se pasa el nivel» sin mirar
  imágenes sirve una variable de la RAM: se busca volcándola cada 250 cuadros (`MAME_BINARIOS=1` con `MAME_CADA=250`) y quedándose
  con los bytes constantes en el nivel 1 y distintos en el 2 (en TMNT2, `0x104095`).
- *CPS1.* **La entrada de juego va en un solo sitio de cada lado:** `<juego>run` (`--pelear` para los de lucha, `--avanzar` para los
  de caminar y pegar, las dos con `--jugadores N`) y `mame/entrada.lua` (`MAME_ENTRADA=pelear` o `avanzar`), que cargan el volcado y
  las capturas. `--seed` cambia sus tiempos, y con ellos la partida.
- *CPS1.* **Mide el menú antes de escribir la entrada.** La selección de luchador aparece de 70 a 100 fotogramas después de Start:
  mover el cursor antes no hace nada (salía siempre Ryu) y caminar durante la selección lo mueve de más. La regla deja de pegar y de
  andar en ese tramo.
- *CPS1.* **Para ganar combates sin escribir una IA** bastó elegir a E. Honda y pulsar el puñetazo flojo sin parar; la semilla que
  gana se busca barriendo. La variable que lo demuestra es el byte de combates ganados por P1 en la RAM de trabajo, hallado
  comparando partidas en las que gana con otras en las que no: `0xFF89CD` en `sf2`, `0xFF89DF` en `sf2ce` y `sf2hf`, `0xFF84B8` en
  `sfzch`. No es la misma dirección en todos los juegos de la familia.
- *Snow Bros.* **La partida larga encuentra lo que 6000 cuadros no.** En G6 se corrieron los 6 sets 30 000 fotogramas, con y sin
  invulnerabilidad: salieron el redondeo de la NMI del latch (cuadro 321), el del vblank (13524) y la deriva del audio (segundo
  431). Para hallar el primer instante distinto sirvió comparar, en orden, cada entrada a una interrupción de las dos CPU (ciclo y
  PC apilada) y los toques al perro guardián, con un script de MAME y un registro temporal en una copia.
- *TMNT2.* **El fallo que solo aparece jugando:** a los 80 s de partida el audio moría. El Z80 se quedaba en `HALT` para siempre por
  una carrera en el NMI (ver «Corrección de G6» en la ficha). Las corridas de G5 eran de la demostración y escribían dos veces a
  0xFC00: no lo podían ver. Antes de dar el sonido por hecho, **juega mucho rato y cuenta lo que se pierde**: las IRQ que pide el
  68000 contra las que acepta el Z80 (276 de 2090 aquí), y los accesos a los chips, que dejan de subir.
- *CPS1.* **La entrada cambia justo en el vblank, no al terminar la instrucción:** la placa cierra el cuadro después de la
  instrucción que cruza el vblank, y una lectura de los controles cuyo ciclo de bus caía detrás todavía veía las del cuadro
  anterior. En una partida de `sf2hf` se notaba en 4 fotogramas de 36 000, siempre en el bit de un botón y corregido al siguiente.
  Ahora la lectura que cruza el fin del cuadro pide las entradas nuevas. *Pengo* espera la moneda en un bucle que casi no hace otra
  cosa, y ahí le tocó a los 46 s: `plan_mandos` (`placas/comun/src/planificador.h`) sirve a cualquier placa.
- *TMNT2.* **Los récords:** se comprueba si el juego escribe en la EEPROM, contando sus operaciones y comparando la que deja MAME al
  salir (`nvram/<set>/eeprom`) con la propia (`--nvram-salida`). TMNT2 solo la lee: no hay tabla que persistir.
- *CPS1.* **No hay watchdog ni récords:** ningún set de CPS1 sin QSound declara watchdog, EEPROM ni NVRAM en `mame -listxml`; la tabla de
  puntajes se pierde al apagar, como en la placa. No hay nada que persistir. Los de QSound sí llevan una EEPROM (93C46), que se guarda, y para
  darla por buena no basta comparar lo que deja: se enciende otra vez con ella, en MAME y en el recompilado, y se comparan los dos volcados.
- *Pac-Man.* **Una partida grabada, sin escribir una IA a los dos lados:** si el juego es determinista, basta un archivo con lo que hace
  la palanca (`tests/partida.txt`, una letra cada 8 fotogramas). Lo lee el chasis de los dos lados: `RunPlaca.letras` y `run_letra` en
  `<id>run --partida`, y `E.partida` en el Lua de MAME; el juego solo dice qué pulsa cada letra. La encontró un
  programa de un solo uso que corre la placa: prueba cada dirección desde una copia de la máquina, se queda con la que come más sin
  morir y, si con todas muere, vuelve unos segundos atrás. Pasó el primer nivel en 20 segundos de búsqueda.
- *Pac-Man.* **Los interruptores del operador también prueban:** con la prueba de tableros se recorren los 256 niveles sin jugarlos, y
  con el mueble de mesa, la pantalla volteada del jugador 2.
- *Pengo.* **Un interruptor puesto desde un guion de MAME llega tarde:** se ve desde el cuadro 1, y este juego los lee en el 0. Las pruebas
  lo ponen en el `cfg` de MAME antes de encender (`MAME_DIP`, en `placas/comun/tests/compuertas.py`).
- *Todos.* **Los valores de un interruptor pueden depender de otro** (`<condition>` en `-listxml`): en Snow Bros las monedas dan una cosa
  u otra según la región, y en Ghouls'n Ghosts la dificultad solo existe fuera del modo de prueba. En la ficha son filas distintas con su
  «Solo si». Para probarlos todos no hace falta una partida por valor: `placas/comun/tests/interruptores.py` los mezcla y bastan tantas como
  valores tenga el que más tiene; los que dejan el juego quieto (congelar la imagen, el modo de prueba) van solos. Un interruptor que deja
  de valer se lee como 0 en MAME, aunque en la placa siga puesto donde estaba: para comparar, se pone en 0 en los dos lados.
- *CPS1 con QSound.* **MAME solo nombra los bancos que tienen interruptores.** Estos juegos listan uno, del `DSWC`, y al quedar solo en la tabla
  la placa lo tomaba por el `DSWA`: «Freeze» movía otro byte, también en el menú. Con los valores de fábrica no se ve, y en los juegos que
  no leen los interruptores (`wof`) la prueba pasa igual. La tabla lleva todos los bancos desde el `DSWA`.
- *Willow.* **Un interruptor inocente puede encender trucos.** Con «Game Mode» en prueba, los bits de las vidas y la vitalidad pasan a ser el
  turbo y la cámara lenta, y con los valores de fábrica se encienden los dos. Donde MAME lista ayudas que solo valen en ese modo, el modo no
  sale en el menú.
- *1941.* **Si el juego se cae solo aquí, mira si en MAME también.** Con juego libre y las monedas A en 3 por 1 lo hace en los dos lados,
  pero en MAME sigue corriendo y parece que no. Lo delata comparar las excepciones de la CPU, no la imagen.
- *1941.* **Las SingleStepTests no son la placa.** En el error de dirección esperan un PC que ni MAME ni el manual de Motorola dan (va de 2 a 10
  bytes por delante de la instrucción), y el núcleo pasaba el 100 % con el PC mal. Donde discrepan, se mide en MAME con un programa al azar
  que solo haga eso, y a las SingleStepTests se les da lo suyo con una opción (`M68K_ERROR_COMO_SST`).
- *Double Dragon.* **La regla de la entrada se busca barriendo.** Caminar y pegar no bastaba: un programa de un solo uso probó 200 combinaciones de
  golpes, ritmos y subidas y bajadas, y se quedó con la que llega antes al segundo nivel. Lo que se versiona es solo la regla, igual en los dos lados.
- *Double Dragon II.* **Medir hasta dónde llega la cámara** ahorra ver capturas: el programa del barrido escribe el scroll cada 250 fotogramas, y el
  cambio de nivel se ve en que vuelve a cero con otra altura. Una hoja con las capturas dice por qué se atora: aquí, contra un helicóptero.
- *Ponpoko.* **Pasar un nivel de plataformas se busca con un haz de estados,** no con una regla. Un programa de un solo uso guarda la máquina cada 8
  cuadros, prueba las 8 entradas posibles y sigue desde los estados distintos. Dos cosas lo atoraban: repartir el cupo según cuántos premios quedan y
  no según **cuáles** quedan, con lo que se perdían los caminos que empiezan por los difíciles; y escoger al azar entre lo alcanzado, en vez de los
  lugares menos visitados. Con eso pasó de media hora sin resultado a 7 minutos. Y antes de buscar, mira el tablero: una de las nueve zanahorias que
  contaba era un dibujo del marcador.

## Cierre (G7)

- *TMNT2.* **El estado es la estructura de la placa:** si todo lo que cambia vive en una sola estructura sin punteros (salvo los del
  programa que la usa), guardarlo es copiarla sin las ROM y comprimir las rachas de ceros (de 20 a 60 KB en TMNT2). Antes, comprueba
  que no quede estado en variables de archivo de los núcleos o del juego. La cabecera lleva versión, tamaño, CRC del programa y CRC
  del contenido, y una carga que falla no toca la placa.
- *CPS1.* **Un puntero nuevo en `Cps1` se apunta también en `cps1_estado.c`** (con `ESTADO_APARTE`; en las demás placas es igual):
  el estado guardado copia la estructura y aparta los punteros uno por uno. Sin eso la dirección de una función acaba en el archivo
  y se restaura al cargar.
- *TMNT2.* **La prueba de «cargar da lo mismo que seguir»** no es comparar imágenes: se corre N cuadros de corrido y, aparte, hasta
  M, guardar, cargar y seguir hasta N, y se comparan byte a byte el estado final, la RAM y el audio (el de antes más el de después
  tiene que ser **justo** el entero; con «termina igual» se cuela audio atrasado). El estado se guarda sin `--wav` en esa prueba,
  para que traiga audio sin leer.
- *CPS1.* **Una entrada guionada puede pasar sin haber jugado.** La prueba del driver metía la moneda en el fotograma 100, con los
  juegos todavía arrancando, y ninguno llegaba a jugar: comprobaba guardar y cargar sobre la demostración. Se mira con una foto en
  qué pantalla queda. Además, los SF2 ignoran Start varios segundos después de la moneda (igual en MAME), y en `sfzch` un Start de
  más pone pausa.
- *CPS1.* **El interruptor de prueba no siempre es de palanca** (campo `toggle` en MAME). En `ffight` lo es; en los SF2 es
  momentáneo: volver a pulsarlo no cierra el menú y se sale reiniciando. Por ser del gabinete, ni reiniciar la placa ni cargar un
  estado lo mueven. Una placa sin interruptor (el CPS Changer) no lo ofrece: su driver deja `servicio` en `NULL`.
- *TMNT2.* **La ventana se prueba sin tocar el teclado:** la [ventana común](../frontal/README.md) acepta `--guion`, que sustituye
  los controles por líneas «desde hasta acción», y `--cuadros N` sale sola; así se comprueban guardar, cargar y una partida sin
  mandar teclas al escritorio. En una ventana propia de Windows, sin declarar que respeta los DPI, el pixel art sale borroso.
- *TMNT2.* **Sin ROM, la integración continua necesita un programa propio:** una imagen sintética del 68000 escrita a mano
  (`--imagen`) con su IRQ, su watchdog y una tabla de saltos prueba el generador, el intérprete, el volcado y el estado sin ningún
  archivo del juego. Lo que no cubre (chips de vídeo y sonido con datos reales) se sigue probando en local con las ROM.

## Organizar el trabajo

- *Snow Bros.* **Los núcleos que faltan se piden en G0.** La ficha ya dice qué chips hay: en G0 se mira cuáles no están en
  `nucleos/`, se elige de dónde traerlos y, si hay que descargar, se pide permiso entonces. Snow Bros cerró G4 y se quedó parado en
  G5 por el núcleo del YM3812: la descarga es una parada de «De corrido» y detiene también G6 y G7.
- *Final Fight.* **Antes de tocar `placas/`,** revisa los PR y las ramas abiertas. Si otra sesión trabaja en la misma placa, deja
  dicho qué archivos vas a cambiar; quien fusione después trae `main` a su rama y resuelve. Final Fight y los SF2 cambiaron a la vez
  `cps1run.c` y los scripts de MAME.
- *Final Fight.* **Cada cambio común se comprueba en todos los sets de los otros juegos,** comparando sus salidas antes y después,
  sin MAME: en CPS1, el WAV y el volcado de 3000 fotogramas de los 81 sets de los SF2 y `sfzch`. (Desde el 27 de diciembre de 2026 basta un juego de
  cada placa, contra MAME; esto queda para un cambio que no debería alterar nada y del que se duda.)
- *Snow Bros.* **Compuertas apiladas.** Mientras corre `tools/pruebas.py` se puede seguir en la compuerta siguiente sobre una rama
  encima de la anterior. Se cierran en orden: traer `main` a la rama, escribir su fila en `ESTADO.md`, PR y fusión. La fila se
  escribe al cerrar, no antes, para no chocar en `ESTADO.md` con las filas de las compuertas anteriores.
- *Double Dragon.* **En qué se va la batería** (26 de diciembre de 2026, 66 carpetas, 14 600 s de trabajo; con tres a la vez, hora y media): el
  95 % son las comparaciones con MAME de los 13 juegos, y el juego nuevo es el 7 %. En una de 6000 cuadros, MAME tarda 13 s, el nuestro 8 y
  compararlos 6. Por eso `tools/pruebas.py` corre solo los juegos que cambiaron y, por lo que comparten varios, uno de cada placa; la batería entera
  es `--todo`.
- *Double Dragon II.* **Mira cuánto pesa el volcado antes de alargar la partida.** El juego espera soltando la NMI unas 900 veces por cuadro: 18
  millones de sucesos, 380 MB por lado y más de diez minutos para compararlos. Con las primeras 20 000 (`primeras`, en `DD_OBSERVA_CONTROL`), los 4
  sets se comparan en minuto y medio; que las interrupciones caen en su ciclo se mide aparte.
- *Double Dragon.* **Unas ramas apiladas que ya llevan `main` dentro chocan en GitHub** aunque en local se fusionen solas: quedan dos ancestros
  comunes y GitHub no los junta. Antes del PR se trae `main` a la rama y se comprueba que `git rev-parse HEAD^{tree}` no cambió.
- *Snow Bros.* **No juntes la matriz de partidas con `tools/pruebas.py`** en un equipo de 16 GB: MAME terminó con `std::bad_alloc` y
  clang con `out of memory`, que parecen fallos del código y no lo son.
- *Snow Bros.* **Qué no dice «De corrido» y salió aquí:** (1) otra sesión fusionó en `main` (PR 68) mientras corrían las pruebas de
  G6 y G7; la corrida sirvió porque en `nucleos/` solo cambiaban comentarios, y la fila lo dice. Si cambiara código que el juego
  compila, habría que repetirla. (2) Si la suite falla solo por falta de memoria, se repiten esas pruebas solas y la fila lo dice.
  (3) Una G6 que cumple su criterio pero deja diferencias medidas contra MAME se marcó `acotada` «por aceptar», para que entren en
  la revisión final.
