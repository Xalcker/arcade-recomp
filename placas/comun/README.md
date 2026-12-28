# El chasis de las placas

Lo que toda placa necesita alrededor de sus chips y no tiene nada de ninguna: describir el juego, cargar las ROM, llevar el tiempo
del cuadro, escribir el volcado del oráculo, guardar el estado y correr sin ventana. La CPU principal puede ser un 68000, un Z80, la CPU Konami o un 6809.
Hecho el 24 y el 25 de diciembre de 2026 para sustituir las copias que tenían CPS1, `konami-tmnt2`, Snow Bros y X-Men (cuatro cargadores, cuatro bucles de cuadro, cuatro
oráculos, cuatro estados y cinco programas `run`).

| Archivo | Qué hace | Qué pone la placa |
|---|---|---|
| `src/arcade_maquina.{h,c}` | El juego descrito como tabla: la máquina, una fila `GAME()` por set y los interruptores DIP de cada uno. | Un `const ArcadeMaquina` |
| `src/roms.{h,c}` | Busca los archivos de un set, sueltos o en los `.zip` de MAME, comprueba tamaño, CRC-32 y SHA-1 y los coloca por regiones, como MAME | Dónde va cada región y cuánto mide |
| `tools/sets_desde_ficha.py` | Escribe la tabla de sets (`<id>_sets.c`) y `juego.json` desde `ficha.md` | Un `regiones.py`; el juego, un `rarezas.py` si le hace falta |
| `tools/dips_menu.py` | Qué interruptores DIP de la ficha salen en el menú de la ventana, y cómo se llaman en español | Dónde está el byte de cada banco (`interruptor`), en `run_placa` y en su driver |
| `src/planificador.{h,c}` | El tiempo: corre cada cuadro, pide las IRQ en su línea, decide cuál ve la CPU y vigila el perro guardián | Sus líneas y sus IRQ en la tabla, y un `const PlanPlaca plan_placa` |
| `src/cpu.h`, `src/cpu_68000.h`, `src/cpu_z80.h`, `src/cpu_konami.h` y `src/cpu_m6809.h` | Lo que el planificador y el run piden de la CPU principal. Es lo único del chasis que sabe cuál es. Las dos últimas comparten `src/cpu_familia6809.h` | Nada |
| `src/reparto.{h,c}` | El reparto del tiempo entre varias CPU que se esperan una a otra, con los mismos tramos que MAME | Una `RepartoPlaca`: cómo corre cada una y qué pasa cuando vence un reloj o cambia una línea |
| `src/planificador_recomp.{h,c}` | Lo mismo con el código recompilado, sea de [`m68k_gen`](../../nucleos/m68k_gen/PROCEDENCIA.md), de [`z80_gen`](../../nucleos/z80_gen/PROCEDENCIA.md), de [`konami_gen`](../../nucleos/konami_gen/PROCEDENCIA.md) o de [`m6809_gen`](../../nucleos/m6809_gen/PROCEDENCIA.md) | Un `<prefijo>_recomp.h` que incluye su placa y esta cabecera |
| `src/oraculo.{h,c}` | El volcado por cuadro ([formato v1](../../docs/ORACULO.md)): cabecera, línea `H`, sucesos y pie | Qué regiones vuelca y qué direcciones observa |
| `src/estado_placa.{h,c}` | El estado guardado, en memoria o en un archivo | Qué memoria lo forma y qué campos no entran |
| `src/run.{h,c}` | El programa sin ventana: el `main`, las opciones, las medidas y los modos `interp`, `recomp` y `validate` | Un `const RunPlaca run_placa` |
| `mame/volcar_programa.lua` | Lo que la CPU principal y las demás tienen en su espacio, para compararlo con lo que carga el juego | Sus regiones, en una tabla |
| `mame/medir_tiempos.lua` | En qué ciclo cae cada IRQ y cada toque del perro guardián, como `<id>run --medir-irq` y `--medir-wd` | Los niveles de sus IRQ (o la rutina, en un Z80) y la dirección del perro |
| `mame/volcado_cuadros.lua` | El mismo volcado, escrito por MAME. | La misma tabla, en Lua |
| `mame/captura.lua` | Las capturas de MAME que se comparan con las de `<id>run --png` | Nada |
| `mame/entrada.lua` | La regla de la ficha, la partida grabada y lo que comparten las entradas de prueba en MAME | Los puertos de sus controles y sus reglas |
| `mame/programa.lua` | Un programa inventado en lugar del que trae el set, como `<id>run --programa` | Nada |
| `comun.cmake` | `arcade_chasis`, `arcade_reparto`, `arcade_descripcion` y `arcade_run` | — |
| `placa_propia.cmake` | Todo el build de un juego con placa propia: sus programas, la ventana y el código recompilado | Una línea: `arcade_placa_propia(id núcleos…)` |
| `tests/compuertas.py` | Las pruebas de G0 a G7, que se activan cuando la compuerta se empieza en `ESTADO.md` | Una clase con sus números, y las pruebas que solo tenga ese juego |
| `tests/programa_al_azar.py` | Un programa del Z80 que escribe al azar en todo lo que se ve y se oye, comparado con MAME en G4 y G5 | Sus zonas, el perro guardián y la dirección que enciende el sonido |
| `tests/interruptores.py` | Las partidas con las que cada valor de cada interruptor DIP se compara con MAME, en G6 | Con qué partida (`CON_DIPS`), si no sirve la primera |
| `tests/test_driver.c` | Las comprobaciones de un `driver.c` contra el contrato de la ventana, y de sus interruptores DIP | Nada |
| `plantilla/`, `plantilla_68000/`, `plantilla_z80/` | El esqueleto de una placa propia, que escribe `tools/alta/nuevo_juego.py`: lo común y lo que cambia con su CPU principal | Lo que diga `POR COMPLETAR (Gn)` |

Todo es código propio con licencia **MIT**. No contiene código de MAME. Cada cabecera explica sus reglas.

## El juego como tabla

Cada juego se describe como en MAME, con datos y sin código:

```c
const ArcadeMaquina snowbros_maquina = {            /* a mano, una por placa: snowbros_maquina.c */
    .chip = { { "maincpu", "Motorola MC68000", SB_RELOJ }, … },
    .ancho = SB_ANCHO, .alto = SB_ALTO, .audio_hz = SB_AUD_HZ,
    .pantalla = { .pixel_hz = SB_LINEAS_POR_SEG, .pixeles = 1, .lineas = 262, .vblank = 240, .cuadro = 240 },
    .irq = { { 32, 4, ARCADE_ASSERT_LINE }, { 128, 3, ARCADE_ASSERT_LINE }, { 240, 2, ARCADE_ASSERT_LINE } },
    .perro_ms = 3000,
};

static const ArcadeSet sets[] = {                   /* generada desde ficha.md: snowbros_sets.c */
    GAME("1990", snowbros,  NULL,       snowbros_maquina, 2, 3, 0, "Toaplan", "Snow Bros. - Nick & Tom (set 1)", 0),
    GAME("1990", snowbrosa, "snowbros", snowbros_maquina, 2, 3, 0, "Toaplan", "Snow Bros. - Nick & Tom (set 2)", 0),
```

- **Cada dato está en un solo lugar.** La ventana común, `<id>run` y el cargador leen de aquí el tamaño de la imagen, los cuadros por
  segundo, el audio, los jugadores y los botones. La máquina se escribe con las constantes con las que corre la placa.
- **La máquina la da el set.** Dos sets de un juego pueden tener máquinas distintas; hoy ninguno lo necesita. CPS1 tiene dos,
  `cps1_10mhz` y `cps1_12mhz`, y el reloj de la ficha dice cuál es la de cada juego.
- `<id>run --describir` (y `<id> --describir` en la ventana) escribe la máquina y los sets, sin ROM.
- **Aquí solo hay lo que algún programa usa.** Los cuadros por segundo salen de la pantalla, y las IRQ y el perro guardián los corre
  el planificador.
- Donde la placa hace a propósito algo distinto de MAME, se anota: `JUGADORES` en `regiones.py` (`simpsons2p2`, al que MAME da cuatro
  jugadores y aquí tiene dos).

## El planificador

En MAME, la máquina dice qué IRQ sale en cada línea y un planificador común la corre. Aquí es igual: la placa no escribe su bucle de
cuadro.

- **La pantalla** va como en el `set_raw` de MAME: el reloj de los píxeles, los de una línea y las líneas de un cuadro. `vblank` es la
  línea en que empieza el vblank y `cuadro`, la línea en que empieza el cuadro que corre la placa. De ahí sale, en ciclos de la CPU
  principal, el principio de cada línea, contado siempre desde el encendido.
- **Cada IRQ** es una línea, un nivel y quién la suelta: `ARCADE_HOLD_LINE`, la CPU al atenderla; `ARCADE_ASSERT_LINE`, el juego, y
  entonces el bus de la placa llama a `plan_irq_soltar`. Si el juego puede apagarla en un chip, la placa pone `irq_abierta`.
  Si otra CPU comparte memoria con la principal, `atendida` le dice en qué ciclo termina cada reconocimiento, que es donde MAME corta el
  tramo.
- **El perro guardián** es `perro_ms`, un tiempo desde su primer toque, o `perro_cuadros`, unos vblanks desde el reset: son los dos que
  hay en MAME. El bus avisa cada toque con `plan_perro_tocar`, y al caducar se llama a `reiniciar`.
- **Los mandos** cambian justo al terminar el cuadro. El bus avisa con `plan_mandos` cada vez que el juego los lee: si a la instrucción que
  cruza el fin le tocaba leerlos después, ve ya los del cuadro siguiente, como en MAME. `run.c` los pone solo.
- **Lo que es de la placa** va en `plan_placa`: qué hace al empezar el vblank (guardar los sprites, por ejemplo), al empezar y al
  terminar el cuadro, y con un volcado abierto. Lo que no necesite queda en NULL. Si no tiene más CPU que la principal ni más IRQ que la del
  vblank, pone `una_cpu`.
- **La CPU principal** está aparte, en los `cpu_<nombre>.h`: cómo se corre, cuándo ve una IRQ y qué ciclo queda al atenderla. El
  planificador no la nombra. Para otra CPU se escribe otro `cpu_<nombre>.h` con las mismas funciones.
- **En el Z80** la línea INT es el nivel 1. En IM 2, el byte del vector lo da la placa con `Z80_INT_BUS(g)`, en su `z80_host.h`.
- **Los tiempos finos del 68000** ([`m68k_tiempo.h`](../../nucleos/m68k_placa/m68k_tiempo.h)) ya están puestos: cuándo ve la CPU
  una IRQ, la espera del reloj E y las instrucciones que duran distinto.
- **Es barato:** en casi todas las instrucciones hace una sola comparación, con el ciclo en que toca decidir algo.

El intérprete y el código recompilado pasan por la misma función, `plan_despues`, tras cada instrucción. Por eso las IRQ caen en el
mismo ciclo en los dos.

## Los guiones de MAME

Lo que se compara con MAME se escribe una vez en cada lado: `src/oraculo.c` en el recompilador y `mame/volcado_cuadros.lua` en MAME. En
la carpeta `mame/` del juego (o de la placa, si la comparten varios) quedan archivos cortos:

- **`volcado_cuadros.lua`** es una tabla: el nivel de la IRQ (con un Z80, su rutina), las regiones y los accesos que se anotan. El de `juegos/snowbros` es el
  ejemplo corto, y las opciones están al inicio del guion común. Una región que cae dentro de otra (las `*_sin_pila`) se saca de ella,
  y el hash de lo que no cambió de un cuadro a otro no se recalcula: el mismo volcado de X-Men bajó de 16 a 6 segundos, y el de `sf2`, de
  10 a 4.
- **`entrada.lua`** dice dónde están los controles y tiene las reglas de la entrada de prueba, las mismas que el programa `<id>run`. La
  usan el volcado, las capturas y las medidas, así que se cambia en un solo sitio de cada lado.
- **`captura.lua`** son dos líneas.
- **`volcar_programa.lua`** y **`medir_tiempos.lua`** son otras dos tablas: lo primero es de G1 (las ROM en su sitio) y lo segundo, de G2.

`MAME_ENTRADA` elige la entrada en todos; `MAME_JUGADORES` y `MAME_SEMILLA` son `--jugadores` y `--seed`. Los guiones que solo miden algo
de una placa (los demás `medir_*.lua`, `variantes.lua`, `volcar_paleta.lua`) siguen en cada una.

[`tests/mame_guardado.py`](tests/mame_guardado.py) corre MAME para todas las comparaciones y, con `MAME_GUARDADO`, guarda lo que deja para no repetirlo.
`tests/test_guiones_mame.py` corre el volcado común en MAME con una máquina inventada (basta `MAME_EXE`, sin ninguna ROM).

## Cómo lo usa una placa nueva

`juegos/snowbros/` es el ejemplo corto. `placas/cps1/` y `placas/konami-tmnt2/` son las placas que comparten varios juegos. No se empieza
de cero: `python tools/alta/nuevo_juego.py SET` escribe todo lo que sigue, compila desde el primer día y deja marcado lo que falta (el
flujo completo, en [`docs/ALTA-JUEGO.md`](../../docs/ALTA-JUEGO.md)). Lo que hay en cada parte:

1. **La máquina** (`<placa>_maquina.c`) y su nombre en `regiones.py` (`MAQUINA`, o `maquina(hz)` si la placa tiene varias).
2. **La tabla de sets.** Escribe `tools/regiones.py` en la placa, o en el juego si la placa es solo suya: a qué región va cada una de
   la ficha y de qué forma entran sus bytes. Lo que un set de una placa compartida carga distinto va en `juegos/<id>/tools/rarezas.py`
   (`sf2ce` es el ejemplo). Los juegos de una placa no se anotan: son los que incluyen su `.cmake`. Luego genera la tabla y el
   `juego.json`, que es lo que lee `arcade`:

   ```powershell
   python placas/comun/tools/sets_desde_ficha.py mijuego
   ```

   Con `--comprobar` no escribe y dice si algo no está al día. Los dos archivos se versionan y no se editan a mano.
3. **El cargador** (`<placa>_load.c`) arma sus `RomRegion` y llama a `roms_cargar`. Después hace lo que es de la placa: descifrar,
   decodificar gráficos o poner los interruptores de fábrica. Lo que un set tiene distinto va en los bits de `ArcadeSet.opciones`; si
   es mucho, como en CPS1, en un perfil que define cada juego (`placas/cps1/src/cps1_juego.h`).
4. **El tiempo** (`<placa>_placa.c`): la estructura de la placa lleva un campo `Planificador plan` y los que pide `planificador.h`; se
   define `plan_placa`, y encender y reiniciar llaman a `plan_encender` y a `plan_reiniciar`.
5. **El oráculo** (`<placa>_oraculo.c`) llena una `OraculoForma` y la abre. A qué cuadro pertenece lo que hace la CPU de sonido y
   cuándo se le mira la RAM lo sigue resolviendo la placa, porque depende de sus relojes. En `mame/`, los tres guiones de arriba.
6. **El estado** (`<placa>_estado.c`) es una función que describe la placa con `estado_tramo`, `ESTADO_APARTE`,
   `estado_del_gabinete` y `estado_anillo`. **Un puntero nuevo en la estructura de la placa se aparta aquí**, y también
   `g->plan.fijo`. Si cambia la estructura, se sube la versión: un estado de antes se rechaza y dice por qué.
7. **El run** (`tools/<placa>run.c`) define `run_placa`, sin `main`. Con `--comprobar` revisa las ROM de un set (o de `--todos`), el mapa
   de memoria y el arranque de la CPU, y escribe lo que ve cada CPU (`--volcar`) y lo que dan unas direcciones (`--leer`).
8. **CMake.** Un juego con placa propia:

   ```cmake
   include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/comun/placa_propia.cmake")
   arcade_placa_propia(mijuego bus m68k m68k_irq m68k_placa z80 ym2151)
   ```

   La lista dice también cuál es la CPU principal: el 68000 si lleva `m68k`, la CPU Konami si lleva `konami`, el 6809 si lleva `m6809_placa`
   y, si no, el Z80 (`bus_z80 z80 z80_placa`). Una placa que
   comparten varios juegos tiene su `.cmake` en `placas/`, con `arcade_chasis` (`arcade_chasis(x Z80)` si es un Z80, y lo mismo con `Konami` y `M6809`) y `arcade_run`.
9. **Las pruebas** (`tests/test_mijuego.py`): una clase sobre `Compuertas`, con las partidas de G6, las direcciones sin dispositivo y el mapa
   del programa inventado con el que se prueba el código recompilado sin ROM. Las que hay son `juegos/snowbros`, `juegos/xmen`,
   `juegos/puckman` y `juegos/simpsons`. Una prueba propia que recorre los sets sin MAME usa `self.a_la_vez(casos, trabajo)`, que corre
   varios a la vez y dice cuál falló (`juegos/tmnt2`). Con MAME, uno por uno: gasta demasiada memoria.

`run.c`, `planificador.c` y `planificador_recomp.c` se compilan con el tipo de cada placa (el `M68K_HOST` de su `m68k_host.h`, el
`Z80_HOST` de su `z80_host.h`, el `KONAMI_HOST` de su `konami_host.h` o el `M6809_HOST` de su `m6809_host.h`, que en el chasis se llama `PLACA`), como los núcleos de la CPU y del bus. Los demás no saben qué placa
los usa.

**Con un Z80**, la estructura de la placa lleva la ROM en `rom[]` tal como la ve la CPU: el byte de la dirección `a` está en `rom[a]`, y lo
que no es ROM se queda en 0.

**Con una CPU Konami,** `rom[]` es su programa con los bancos uno tras otro, y `konami_en_rom` dice qué lugar de ella ve la CPU en cada dirección. No
hay tabla del bus: la placa define `konami_leer` y `konami_escribir`. La línea IRQ es el nivel 1 y la FIRQ, el 2. Como `cyc` avanza con cada acceso,
lo que cambia en una línea de la pantalla puede caer a mitad de una instrucción: la placa pone `plan_placa.exacta` y su bus llama a
`PLAN_AL_DIA`. Todavía no hay esqueleto; el modelo es `juegos/simpsons`.

**Con un 6809** es igual: `m6809_en_rom`, `m6809_leer` y `m6809_escribir`. La NMI es el nivel 3 y se atiende por flanco: su línea la mueve la placa
con `m6809_linea_nmi`, no el planificador, que solo se entera cuando la CPU la atiende. Si el juego la usa, va en la tabla con
`ARCADE_DE_UN_CHIP`, y puede ser la que marca el cuadro del oráculo.

**Una IRQ que no sale en una línea fija** se declara con `ARCADE_DE_UN_CHIP`, y la placa la pide con `plan_alarma` y `plan_irq_pedir`.

## Varias CPU que se esperan

MAME no corre las CPU a la vez, sino en tramos: una hasta cierta hora, luego la otra, y así. Si comparten memoria, lo que ve cada una depende de
dónde se corta cada tramo, y para que el volcado salga idéntico hay que cortarlos igual. Eso hace [`reparto.h`](src/reparto.h): el plazo fijo que
pide la máquina, los relojes de los chips, los cambios de línea, que cortan el tramo donde está quien los pide, y las CPU detenidas.

La placa pone `plan_placa.exacta` y `plan_placa.reparto`, agrega la pieza con `arcade_reparto`, y dice en una `RepartoPlaca` cómo se corre cada CPU
que no es la principal. Con ese campo, las líneas del planificador caen en el ciclo en que termina el tramo que llega hasta ellas, contando los
attosegundos que MAME pierde al redondear. `test_reparto.c` comprueba los tramos con los de Double Dragon, sacados a mano.

Una CPU puede quedarse a media instrucción, y una que no es la principal tiene que guardar por dónde iba: con un Z80 lo hace
`nucleos/z80_placa/z80_tramos.h`. También puede pasarse del tramo, si se le acaba entre dos ciclos internos seguidos. La principal dice en qué ciclo paró de verdad
(`m6809_se_para_en`), y las demás, en lo que devuelve `correr`. Pasarse no mueve el final del tramo para las otras; quedarse corta, sí.

No hace falta si la segunda CPU solo recibe órdenes, como la del sonido de casi todas: esa va detrás de la principal y la alcanza cuando alguien
la mira.

## Dos CPU iguales

El núcleo de una CPU y el código recompilado usan siempre `g->cpu`, así que una placa solo puede llevar una de cada clase como principal. (Un
Z80 de sonido junto a un 68000 sí cabe: son dos núcleos.) Para la otra **se compila el núcleo otra vez, para otra estructura y con otros
nombres.** Double Dragon ya lo hace con el 6809, que lleva también en el sonido y ahí corre con el intérprete
(`juegos/ddragon/src/ddragon_sonido_cpu.c`). Con dos 68000 todavía no hay ningún juego, pero está medido y no toca `nucleos/m68k`, que es copia de
retrorecomp:

- La segunda CPU es una estructura aparte, `Segunda`, con los campos que pide el núcleo (`cpu`, `cyc`, `trace`, su RAM y su ROM) y un
  puntero a la placa. La placa la lleva dentro.
- `m68k.h` incluye primero el `m68k_host.h` de la placa. Con `-DSEGUNDA`, ese archivo pone `Segunda` en `M68K_HOST` y cambia de nombre con
  `#define` los 19 símbolos `m68k_*` del núcleo y los dos de la métrica (`metrica` y `metrica_de`).
- La segunda no corre a la par: se pone «al día», hasta el ciclo de la principal, solo cuando la principal toca la memoria común o le pide
  una IRQ. A los juegos con una sola CPU no les cuesta nada.

Se probó el 25 de diciembre de 2026 con dos programas inventados que se pasan un número por la RAM común: en 60 millones de ciclos de cada
una, 47 961 pedidos y 47 960 contestados (el último quedó en camino), igual en dos corridas y en 0,26 s.

**Lo que falta para un juego de verdad,** en este orden:

1. `nucleos/m68k_gen`: un prefijo para los nombres globales que escribe (`f_XXXXXX` y `recomp_lookup`), que chocarían entre los dos
   programas. Ese generador es nuestro.
2. Una cabecera común con los nombres de la segunda y su mapa del bus, para que cada placa no los repita.
3. En el chasis, el «ponerse al día» y la segunda en el estado, el volcado, `--mode validate` y la tabla de la máquina.
4. Medir contra MAME cuánto entrelaza las dos CPU en ese juego: es lo que decide si el volcado puede salir idéntico.

**Con dos Z80 que no son la principal no hace falta compilarlo dos veces.** Es el caso de Double Dragon II: `Z80_HOST` no es la placa sino una
estructura pequeña con un `Z80Tramos` (`nucleos/z80_placa/z80_tramos.h`), la placa lleva dos, y el bus mira de cuál se trata. Si uno de los
dos es la principal, para el otro el camino es el de arriba, por el `z80_host.h`.

## Qué queda fuera

- **`cps1check` y `sscheck`:** comprueban también cosas de su placa. Los demás juegos usan `<id>run --comprobar`.

## Lo que cambió respecto a los programas de antes

Volcados, audio, capturas, RAM y estados salieron idénticos byte a byte en los 131 sets. Lo que cambió a propósito está en
`<id>run`:

- Todos tienen las mismas opciones comunes, y `--ayuda` las dice junto con las de su placa. Una opción que la placa no tiene se
  rechaza.
- Los errores van a la salida de errores. Si la corrida falla, el mensaje empieza con «FALLA: » y el código de salida es 1; si la
  línea de comandos está mal, el código es 2.
- `--mode recomp` con un set distinto del recompilado se rechaza en todos los juegos. `--mode validate` lo corre y dice en qué se separa
  del intérprete.
- Todos terminan con la misma línea de resumen y dicen «fotograma» donde algunos decían «cuadro».
- `--trace` usa LF también en Windows (en CPS1, TMNT2 y Sunset Riders salía con CRLF).
- En CPS1, `--medir-irq` escribe el PC en mayúsculas, como los demás, y `--estado-cargar` sin `--wav` conserva el audio pendiente.
  Antes lo descartaba.
- El de Sunset Riders (`ssridersrun`; antes, `ssrun`) se compila también sin las ROM, con el intérprete.

Con la tabla de juegos (25 de diciembre de 2026) también salen idénticos, ahora en los 140 sets, y cambia esto:

- `--describir` es nuevo.
- `--jugadores` acepta hasta los que tiene el set, como ya hacían TMNT2 y Sunset Riders. En X-Men, los cuatro sets `xmen2p*`
  aceptaban cuatro.
- La ventana comprueba el nombre del set antes de abrir la placa y todos los juegos lo dicen igual.
- Simpsons nombra sus versiones con los títulos de MAME, en inglés. Antes tenía los suyos en español.

Con el planificador (25 de diciembre de 2026), los volcados, el audio, las capturas, la RAM y las medidas de las IRQ y del perro
guardián salen idénticos en los 140 sets, y cambia esto:

- **Los estados guardados de antes ya no cargan** en las placas con 68000: el programa los rechaza y dice que son de otra versión. El
  de Sunset Riders usa ya [`nucleos/estado`](../../nucleos/estado/estado.h), como los demás. Los de Simpsons siguen sirviendo.
- `--describir` dice también las líneas del cuadro, las IRQ y el perro guardián.
- `--pila` está en todas las placas; antes faltaba en TMNT2 y Sunset Riders.

## Pruebas

```powershell
python -m unittest discover -s placas/comun/tests -p "test_*.py"
```

No usan ROM. (`tests/compuertas.py` no está en esa lista: lo corren las pruebas de cada juego.) `tests/prueba/` es una placa inventada con la que se prueba el run entero (opciones, volcado, audio, capturas, estados y
los tres modos), una vez con un 68000 y otra con un Z80. `test_comun.py` comprueba además que las tablas estén al día con las fichas y que ninguna placa vuelva a escribir por
su cuenta lo que hace el chasis. `test_planificador.c` prueba el planificador con esa placa: en qué ciclo cae cada línea, el orden de
lo que pasa en el cuadro, quién suelta cada IRQ, cuándo la ve el 68000, el perro guardián y que el atajo dé lo mismo que mirar tras
cada instrucción. `test_planificador_z80.c` y `test_planificador_6809.c` prueban lo que cambia con un Z80 y con las dos CPU de la familia del 6809,
y `test_reparto.c`, el reparto del tiempo. `test_describir.py` compila la máquina y la tabla de cada juego del repo y compara lo que dicen con su ficha:
chips, relojes, pantalla, líneas y sets.
