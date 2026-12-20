# The Simpsons (Konami, 1991) — recompilación estática

Recompilador estático del arcade *The Simpsons* (set `simpsons` de MAME y sus 8 clones) a C99
portable, con el hardware de la placa reimplementado y un launcher para Windows.

El programa de la CPU principal (Konami 053248, derivado del 6809) se traduce
a funciones C en tiempo de compilación. El juego corre con ese código nativo;
el intérprete solo existe para descubrir código que falte y para validar, y se
puede quitar del binario.

## Requisitos

- CMake 3.20 o posterior y un compilador C99/C++17 (probado con clang 23 y Ninja en Windows).
- Las ROMs de MAME (no se incluyen), como mínimo el set `simpsons`. Por omisión se buscan en `simpsons/`.
  Las demás versiones son opcionales (ver «Versiones del juego»).

## Compilar

```powershell
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
```

```powershell
cmake --build build
```

La compilación ejecuta primero `simpsons-recomp`. Este analiza las ROMs y genera
`build/generated/kgen_*.c` (un archivo por banco), además del intérprete de
referencia `konami_interp.c`. Después compila todo junto.

Opciones de CMake:

| Opción | Valor por omisión | Efecto |
|---|---|---|
| `SIMPSONS_WITH_INTERP` | `ON` | Incluye el intérprete. Con `OFF`, el binario contiene solo código recompilado. |
| `SIMPSONS_BUILD_GUI` | `ON` | Construye `simpsons.exe` (ventana y launcher). |
| `SIMPSONS_ROM_DIR` | `simpsons/` | Carpeta de ROMs para la recompilación y la ruta inicial del launcher. |
| `SIMPSONS_COVERAGE` | `coverage/simpsons_cov.txt` | Cobertura del set principal; la de cada clon es `coverage/<set>_cov.txt`, en la misma carpeta. |
| `SIMPSONS_SETS` | `auto` | Versiones que se recompilan: `auto` (todas las que tengan sus ROMs completas en `SIMPSONS_ROM_DIR`) o una lista separada por `;`, por ejemplo `simpsons;simpsons2pj`. |

### Sin Visual Studio (LLVM-MinGW)

Con LLVM-MinGW no hace falta Visual Studio ni el SDK de Windows: clang, lld y las bibliotecas de mingw-w64
vienen en un solo zip. Descárgalo con `winget download --id MartinStorsjo.LLVM-MinGW.UCRT --exact` o desde su página de
releases, extráelo y compila con el toolchain del repo (CMake y Ninja también hacen falta):

```powershell
$env:LLVM_MINGW = "C:\ruta\llvm-mingw-20261202-ucrt-x86_64"
```

```powershell
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/llvm-mingw-toolchain.cmake -DCMAKE_BUILD_TYPE=Release
```

```powershell
cmake --build build
```

Los ejecutables resultantes solo importan DLL del sistema y las API de UCRT de Windows 10 y 11. El
generador `simpsons-recomp` se enlaza de forma estática para que no necesite las DLL de LLVM.

## Versiones del juego

El programa trae recompiladas varias versiones de MAME y, al arrancar, el launcher lista solo las que
de verdad puedes jugar: las que están recompiladas en este ejecutable **y** cuyas ROMs están completas
en la carpeta (se comprueba el nombre y el tamaño de cada archivo; si un CRC no coincide se avisa,
pero se permite jugar).

| Set de MAME | Nombre en el launcher | Jugadores |
|---|---|---|
| `simpsons` (principal) | The Simpsons (4 jugadores, Mundo, versión 1) | 4 |
| `simpsons4pe` | 4 jugadores, Mundo, versión 2 | 4 |
| `simpsons4pe2` | 4 jugadores, Mundo, versión 3 | 4 |
| `simpsons4pa` | 4 jugadores, Asia | 4 |
| `simpsons2p` | 2 jugadores, Mundo, versión 1 | 2 |
| `simpsons2p2` | 2 jugadores, Mundo, versión 2 | 2 |
| `simpsons2p3` | 2 jugadores, Mundo, versión 3 | 2 |
| `simpsons2pa` | 2 jugadores, Asia | 2 |
| `simpsons2pj` | 2 jugadores, Japón | 2 |

La lista vive en `src/machine/romsets.def` (nombres de archivo y CRC de MAME); la leen tanto el código C
como CMake.

**Carpetas.** `simpsons/` es el set principal y contiene los programas, el Z80, los gráficos y los
sonidos compartidos. Cada clon va en una subcarpeta con su nombre (`simpsons/simpsons2pj/`) y solo
necesita los archivos que cambian; el resto se busca en la carpeta del principal y en las de los demás
sets, primero por nombre y después por CRC (así sirven los archivos con otro nombre pero el mismo
contenido, por ejemplo `072-v02.16c` y `072-g02.16c`). También sirven los sets completos de MAME.

**Qué se recompila.** Cada versión tiene su propio código recompilado, porque el programa de la CPU
cambia entre versiones. Los bloques idénticos byte a byte se comparten, así que el binario crece mucho
menos que 9 veces. El Z80 de sonido no se recompila: corre interpretado con el núcleo común (ver más
abajo), cada versión con su ROM de audio (`072-e03.6g` o `072-g03.6g`). CMake decide qué versiones se
construyen al configurar:

```powershell
cmake -S . -B build -DSIMPSONS_SETS=simpsons;simpsons2pj
```

Con `auto` (el valor por omisión) se recompilan todas las que tengan sus ROMs completas en ese momento;
si agregas ROMs después, vuelve a configurar con `cmake -S . -B build`. Al configurar, CMake imprime
`Versiones que se recompilan: ...`. Si no hay ninguna completa, falla con un mensaje claro.

**Qué cambia al jugar otra versión.**

- La EEPROM es una por versión: `nvram/<set>.nv`. Si no existe, se crea con los valores de fábrica de
  esa versión (los de 2 jugadores traen otros valores que los de 4). «Ajustes del juego» del launcher
  y del menú del juego editan la EEPROM de la versión que tengas elegida.
- Los estados guardados llevan anotada la versión. Cargar uno de otra versión se rechaza con un mensaje
  («la ranura N es de otra versión del juego (...)»); los estados viejos, sin anotación, se toman como
  del set principal. La ranura (`states/simpsons_N.sst`) es compartida, así que guardar en una versión
  sobrescribe la ranura de otra.
- Los **mods** solo existen para el set principal, porque sus ganchos son direcciones de ese programa.
  En las demás versiones el botón «Mods» del launcher aparece desactivado, la página «Mods» del menú
  del juego avisa que no está disponible y el modo Validación tampoco admite mods.
- Las versiones de 2 jugadores solo tienen los controles y las monedas de los jugadores 1 y 2.
- Las partidas suspendidas son de una versión: si cambias de versión en el launcher, «Jugar» empieza
  una partida nueva.

**Línea de comandos.** `simpsons-cli --set simpsons2pj` y `simpsons.exe --play` con `set=simpsons2pj` en
`simpsons.ini` eligen la versión (si la guardada no está disponible se usa la principal o, si tampoco, la
primera que haya). `simpsons-cli --list-sets` muestra qué ROMs hay y qué está recompilado. El antiguo
`--set I=V` para los ajustes de la EEPROM ahora se llama `--setting I=V` (`--set I=V` se sigue aceptando).

## Jugar

Ejecuta `build/simpsons.exe`. El launcher te deja elegir:

- la carpeta de ROMs;
- la versión del juego (solo aparecen las jugables; se guarda como `set=` en `simpsons.ini`);
- la escala, la pantalla completa y el suavizado;
- la pantalla ancha 16:9 (ver más abajo);
- el sonido y el volumen;
- el modo de la CPU;
- las teclas de los 4 jugadores;
- la prueba de sonido: reproduce las 46 piezas de música y los efectos sin arrancar
  el juego, solo con el Z80 y los chips de sonido;
- los ajustes del juego (dificultad, jugadores, monedas…; ver más abajo).

Los mandos XInput se asignan solos: el mando 1 es el jugador 1, y así sucesivamente.
Con el mando, X o B ataca, A o Y salta, Start empieza y Back inserta moneda.

| Tecla | Jugador 1 | Jugador 2 | Jugador 3 | Jugador 4 |
|---|---|---|---|---|
| Movimiento | Flechas | R F D G | I K J L | Num8 Num5 Num4 Num6 |
| Ataque / salto | Z / X | A / S | N / M | Num1 / Num2 |
| Start / moneda | 1 / 5 | 2 / 6 | 3 / 7 | 4 / 8 |

En el juego:

| Tecla | Acción |
|---|---|
| Esc (mando: LB+RB) | Abrir / cerrar el menú del juego (ver abajo); la partida queda en pausa mientras está abierto |
| F5 | Guardar estado en la ranura actual |
| F8 | Cargar el estado de la ranura actual |
| F6 / Mayús+F6 | Siguiente / anterior ranura (0-9) |
| P | Pausa |
| F2 | Interruptor de prueba (menú de servicio) |
| F3 | Reiniciar |
| Retroceso (mantener) | Rebobinar: la partida va hacia atrás, a unas 2x, y sigue desde donde sueltes (guarda unos 30 s o más; sin sonido mientras rebobinas) |
| Tab (mantener) | Avance rápido |
| F11 o Alt+Enter | Pantalla completa |

**Menú del juego** (Esc): Continuar, Guardar estado, Cargar estado, Reiniciar partida,
Volumen, Pantalla completa, Volver al launcher (suspende la partida; «Continuar» en el
launcher la retoma) y Salir del juego. Se navega con ↑/↓, Enter o Espacio acepta, ←/→
cambian la ranura, el volumen o la pantalla completa, y Esc lo cierra. Con mando: cruceta,
A acepta, B cierra, LB+RB abre y cierra (Start se queda para el juego). Mientras el menú
está abierto el juego y el sonido se detienen. El menú usa la tipografía del propio
juego, que se lee en tiempo de ejecución de la ROM de tiles que ya tienes (no se incluye
ninguna fuente en el programa); si no hay ROM, cae en una fuente de 8x8 incorporada.

Los estados se guardan en `states/simpsons_N.sst`, junto al ejecutable, y no
dependen del modo de CPU: puedes guardar en modo Recompilado y cargar en Intérprete,
o al revés. Si cambia la versión del programa, los estados viejos se rechazan en vez
de cargarse mal. La máquina no tiene DIP switches: la dificultad, los jugadores y las
monedas viven en la EEPROM (ver «Ajustes del juego»). Los estados incluyen la EEPROM,
así que cargar uno también restaura los ajustes que tenía al guardarse.

**Ajustes del juego** (los del modo de prueba del arcade: dificultad, número de jugadores,
monedas por crédito, moneda extra para iniciar, sonido en la atracción, pantalla volteada,
salida mono/estéreo y botones Start). Hay dos formas de cambiarlos:

- En el launcher, «Ajustes del juego…» abre una ventana con un desplegable por ajuste,
  «Restablecer valores de fábrica», «Aceptar» y «Cancelar». Edita `nvram/<set>.nv`
  de la versión elegida (lo crea con los valores de fábrica de esa versión si no existe) y se usan en la próxima partida
  nueva. Si hay una partida suspendida y cambias algo, esa partida se descarta (el
  botón pasa a «Jugar»): su EEPROM vieja no se mezcla con los ajustes nuevos ni
  sobrescribe tu edición al terminar.
- En el juego, Esc > «Ajustes del juego»: ←/→ cambian cada valor, «Guardar y reiniciar»
  escribe la EEPROM (con su suma de verificación), guarda el archivo, reinicia la máquina
  y borra el historial de rebobinado, porque el juego solo lee los ajustes al arrancar;
  «Volver» (o Esc) descarta los cambios.

El diseño de la EEPROM está documentado en `src/machine/settings.c`. Entrar al modo de
prueba del propio juego (F2) también funciona, pero su pantalla de opciones usa código
que quizá no esté recompilado (hace falta el modo Descubrimiento).

`simpsons.exe --play` salta el launcher. La configuración se guarda en
`simpsons.ini` y la EEPROM en `nvram/<set>.nv` (`nvram/simpsons.nv` para el principal), ambas junto al ejecutable.

## Cómo funciona

1. `src/cpu/konami_isa.c` describe cada opcode del 053248 con una plantilla de
   C. Esa tabla es la única fuente de la semántica: de ella salen tanto el
   intérprete como el código recompilado.
2. `tools/recomp/recomp.cpp` recorre el código desde los vectores de reset e
   interrupción y desde los puntos de `coverage/simpsons_cov.txt` (o `coverage/<set>_cov.txt`). Sigue los
   cambios de banco (`SETLN`) y genera una función C por bloque básico.
3. `src/cpu/kruntime.c` despacha los bloques por (banco, PC) y tiene cuatro modos:
   - **Recompilado**: solo código nativo. Si falta un bloque, se detiene.
   - **Descubrimiento**: interpreta lo que falte y lo anota en el archivo de cobertura.
   - **Intérprete**: referencia.
   - **Validación**: cada bloque se ejecuta recompilado y luego en el
     intérprete, con los mismos accesos a memoria. Se comparan registros y ciclos.
4. El Z80 de sonido no se recompila: corre interpretado con el núcleo común de
   [arcade-recomp](https://github.com/Xalcker/arcade-recomp) (`src/nucleos/z80`, una copia sin cambios del Z80 de
   retrorecomp, MIT; ver su `PROCEDENCIA.md`). La placa (`src/machine/simpsons.c`) le pone el bus, el reloj, la
   INT que pide la CPU principal al leer `0x1FC4` y el NMI del K053260. Hasta el 20 de diciembre de 2026 el Z80
   también se recompilaba (`tools/recomp/zrecomp.cpp`, `src/cpu/zruntime.c`) y llevaba su propio intérprete; el
   cambio quitó eso, y con él las entradas `Z:PPPP` de los archivos de cobertura. Los cuatro modos de arriba son
   de la CPU principal.
5. El resto de la placa está en C:
   - tilemaps K052109;
   - sprites K053246/K053247 y mezclador K053251;
   - EEPROM ER5911;
   - YM2151 (síntesis en `src/sound/opm.c`, port de ymfm, BSD-3-Clause) y K053260 (voces en `src/nucleos/k053260`, el núcleo
     común de arcade-recomp, port de MAME con licencia BSD-3-Clause; los puertos con la CPU principal, en `src/sound/k053260.c`).

### Completar la cobertura

Los saltos indirectos solo se resuelven en ejecución. Para que el modo
Recompilado no encuentre código faltante, juega en modo Descubrimiento y vuelve
a compilar. Para automatizarlo con partidas simuladas de 1 a 4 jugadores y con el
modo de prueba (`--service-at N --test-walk SEMILLA`: enciende el interruptor de
prueba y recorre sus menús al azar), usa este script:

```powershell
bash tools/discover.sh build
```

Itera hasta que no aparezca código nuevo. Cada versión tiene su cobertura en `coverage/<set>_cov.txt`
(la del principal es `simpsons_cov.txt`). Para descubrir otras versiones:

```powershell
bash tools/discover.sh --set simpsons2pj,simpsons4pa build
bash tools/discover.sh --set all build
```

Los escenarios de cada versión (los de 2 jugadores omiten los de 3 y 4) corren en paralelo, con
cobertura temporal que se anexa al archivo de la versión. Para una versión nueva conviene sembrar su
cobertura desde la del principal: `simpsons-recomp --rom-dir simpsons --seed simpsons <set> --cov coverage/simpsons_cov.txt --seed-out coverage/<set>_cov.txt`
copia solo las entradas donde el código es idéntico en las dos ROMs.

### Herramienta de línea de comandos

`simpsons-cli` ejecuta el juego sin ventana:

```powershell
build/simpsons-cli.exe --mode validate --frames 3000 --autoplay --shot captura.png --wav audio.wav
```

Para medir cada comando de sonido (inicio, fin y volumen máximo) entre dos códigos
hexadecimales, durante N cuadros:

```powershell
build/simpsons-cli.exe --sound-scan 00 EF 900
```

### Comparar con MAME

`--dump-frames` del recompilador y `tools/mame_frames.lua` (MAME 0.289, set `simpsons`) escriben el **formato v1 del
oráculo**, que se define en `docs/ORACULO.md` del repo `arcade-recomp` y es el mismo que usa Sunset Riders. Es un archivo
de texto, una línea por evento (LF en todas las plataformas):

- `H cuadro ram zram ram_sin_pila`: hash FNV-1a de 32 bits de la RAM de trabajo (`0x4000`–`0x5FFF`), de la RAM del Z80
  (`0xF000`–`0xF7FF`) y de la RAM de trabajo sin la cima de la pila (`0x4000`–`0x5DAF`), al entrar en la IRQ.
- `W cuadro main dir valor`: escritura de la CPU principal en `0x1FC6` o `0x1FC7` (comandos del K053260).
- `R cuadro main 1fc4 valor`: lectura de `0x1FC4`, que pide la IRQ al Z80.
- `R cuadro main 1f81 valor` y `R cuadro main 1fca valor`: las primeras 128 lecturas de cada una (estado inicial: EEPROM
  y vigilancia).
- `W cuadro audio dir valor`: solo con `--dump-chips` (o `SIMPSONS_CHIPS=1` en MAME), escrituras del Z80 al YM2151
  (`F800`–`F801`) y al K053260 (`FC00`–`FC2F`).

El «cuadro» no es un cuadro de vídeo: cuenta las entradas a la IRQ de la CPU principal. El volcado del recompilador se
corta al llegar a `--dump-samples` entradas. `--dump-reads N` cambia cuántas lecturas de `1F81` y `1FCA` se anotan.

Genera el del recompilador desde la raíz del repo:

```powershell
build\simpsons-cli.exe --rom-dir simpsons --dump-frames build\recomp_frames.txt --dump-samples 3600 --frames 100000
```

Para MAME necesitas MAME 0.289 y el set `simpsons` en la carpeta `simpsons\`. Antes, crea las carpetas de
configuración (fuera del código fuente):

```powershell
New-Item -ItemType Directory -Force build\mame\cfg, build\mame\nvram | Out-Null
```

Luego ejecuta MAME desde la raíz del repo, sustituyendo la ruta de `mame.exe`:

```powershell
$env:SIMPSONS_DUMP = "build\mame_frames.txt"; $env:SIMPSONS_FRAMES = "3600"; & "C:\ruta\a\mame0289\mame.exe" simpsons -rompath "$PWD" -video none -sound none -nothrottle -str 120 -keyboardprovider none -mouseprovider none -joystickprovider none -lightgunprovider none -cfg_directory build\mame\cfg -nvram_directory build\mame\nvram -autoboot_script tools\mame_frames.lua
```

Compara los dos archivos con el comparador único de `arcade-recomp` (solo Python 3, sin dependencias; dice el primer
cuadro y la primera región que difieren):

```powershell
python ..\arcade-recomp\tools\oraculo\oraculo.py comparar build\mame_frames.txt build\recomp_frames.txt
```

Los volcados anteriores (`# simpsons…`, líneas `H`, `W` e `I` sin `main`) se pasan con `oraculo.py importar`, y
`oraculo.py legado --crlf` reproduce el formato anterior byte a byte: el volcado de referencia de 3600 entradas del
recompilador tenía SHA-256 `6b70328efff88c78be25aa94f60139da0c1903fc4020b277e4b8676c80407ff7` en ese formato con CRLF
(el modo texto de Windows), y el de MAME `6d736d971f5cb23d9fb19a75e653211c4cd1eaa2fd9397c3a420f90c66c81606`.

Los dos volcados son deterministas (dos corridas dan el mismo archivo), pero **todavía no coinciden**. En
3600 entradas, las líneas de sonido (`W` e `R 1fc4`) difieren en 3 de 135 y ningún hash de `ram` ni de `zram` es igual;
las lecturas de `1F81` y `1FCA` (estado inicial) sí coinciden, y `ram_sin_pila` difiere solo en 38 cuadros (el primero,
el 6). La explicación completa, con las mediciones, está en `docs/SIMPSONS-DIVERGENCIA.md` del repo `arcade-recomp`:
`TST` con direccionamiento extendido cuesta un ciclo más en MAME que en `k_cycles` (issue 2) y la IRQ entra en otro punto
del bucle principal, lo que cambia la cima de la pila (issues 1 y 3). Los issues:

- [La RAM no coincide con MAME desde el primer cuadro](https://github.com/Xalcker/simpsons-arcade-recomp/issues/1)
- [El recompilador entra en la primera IRQ antes que MAME](https://github.com/Xalcker/simpsons-arcade-recomp/issues/2)
- [Interp y recomp terminan con huellas de estado distintas](https://github.com/Xalcker/simpsons-arcade-recomp/issues/3)
- [Verificar que MAME y el recompilador arrancan con el mismo estado](https://github.com/Xalcker/simpsons-arcade-recomp/issues/4)
- [Ampliar el volcado por cuadro para localizar divergencias](https://github.com/Xalcker/simpsons-arcade-recomp/issues/5)

### Pantalla ancha 16:9

La casilla «Pantalla ancha 16:9» del launcher (`wide=1` en `simpsons.ini`) muestra 48
columnas más a cada lado: 384x224, que se ve a 16:9 (la imagen original, 288x224, se ve a
4:3 con píxeles no cuadrados). Los márgenes salen de lo que ya está en la memoria de video:
las capas de fondo del K052109 miden 512 píxeles de ancho y los sprites se dibujan también
fuera del área original. La capa fija (marcador y textos) solo se dibuja sobre las 288
columnas originales, porque fuera de ellas tiene basura.

Es solo presentación: el juego no cambia. El cuadro original (las columnas centrales) es
idéntico bit a bit con la opción encendida o apagada, así que los estados, el rebobinado y la
validación no se ven afectados. Lo que se puede ver en los márgenes:

- al empezar algunos niveles (Krustyland, Springfield Butte, Channel 6) el juego todavía no
  escribió las columnas de los márgenes y ahí quedan tiles de la escena anterior. Para taparlos,
  el renderizador anota qué tiles de las capas de fondo se escribieron desde que empezó la escena
  (una escena nueva empieza cuando el juego reescribe por completo una capa en un cuadro) y en los
  márgenes no dibuja los demás, así que se ven vacíos (negro o el color de fondo) hasta que el
  juego escribe esas columnas. Esa anotación es solo de presentación y no se guarda en los estados:
  al cargar un estado o rebobinar se da todo por válido, y los restos pueden volver a verse hasta
  la siguiente escena;
- en el nivel 4 (el del elevador), márgenes negros;
- posiblemente, personajes que el juego ya colocó fuera del área original, o que desaparecen
  al salir de ella.

Con la pantalla volteada (ajuste de la EEPROM) se muestra la imagen original con bordes negros.
En `simpsons-cli`, `--wide 48` hace que `--shot` guarde el cuadro ancho.

### Mods

Tres mods de juego, apagados de forma predeterminada:

| Mod | `--mod` / `simpsons.ini` | Qué hace |
|---|---|---|
| Vidas infinitas | `vidas` | Los jugadores nunca pierden una vida (se omite el `DECW [$1848]` de la rutina de muerte, banco 1C:705E). |
| Invencibilidad | `invencible` | Los golpes y el daño por tiempo ya no restan energía a los jugadores (se omiten los `STA 27,X/U` que guardan la energía en FF:C27D, FF:C2B3, FF:C2E9, FF:C317, 1C:6E8D y 1C:76AC); el golpe, la animación y el empuje siguen igual, así que no hay bloqueos. |
| Empezar en un nivel | `nivel=N` (1 a 8) | Al empezar la partida se salta al nivel elegido, con los jugadores ya iniciados. |

En el juego se cambian con Esc > «Mods» (actúan desde el siguiente cuadro; el nivel inicial cuenta
al empezar una partida nueva) y en el launcher con el botón «Mods…». La barra de título muestra
«— mods» mientras haya alguno encendido. En `simpsons-cli` se activan con
`--mod vidas,invencible,nivel=3`, y en el archivo de configuración con la línea
`mods=vidas,invencible,nivel=3` de `simpsons.ini`. Son un ajuste del usuario: no se guardan en los
estados ni en el rebobinado, y se pueden encender o apagar en cualquier momento sin corromper nada.
Los estados guardados y el rebobinado funcionan igual con y sin mods.

#### Garantía: con los mods apagados el juego es idéntico al original

Cada gancho es una dirección (`banco:PC`) de `src/mods/hooks.txt`. El recompilador (`--hooks`) emite
antes de esa instrucción una sola comprobación `if (g_mods & MASCARA)`; con `g_mods == 0` no se
llama a nada ni cambia ningún registro, ciclo ni cuenta de instrucciones. El intérprete usa la misma
tabla y solo la consulta cuando `g_mods != 0`. Los parches de RAM por cuadro (`mods_frame`) tampoco
se ejecutan con `g_mods == 0`. `-DSIMPSONS_WITH_MODS=OFF` genera el código sin ganchos.
La validación (`--mode validate`) solo se admite con los mods apagados.

Cómo se comprueba: `--hash-frames` calcula por cada cuadro una huella del video, del audio y del
estado completo de la máquina, y las encadena (`--hash-every N` imprime puntos de control,
`--hash-log archivo` guarda una línea por cuadro). Se compara la compilación con ganchos
contra una compilación sin ellos (`SIMPSONS_WITH_MODS=OFF`) y contra la huella del ejecutable
anterior a los mods, durante 20000 cuadros o más con 2 y 4 jugadores. Para los mods activos,
`--mod-stats` sigue las vidas y la energía de la RAM del juego durante una partida automática.
`--mod-at N:ESPEC` cambia los mods en un cuadro dado (por ejemplo `--mod-at 5000:vidas --mod-at 9000:ninguno`).

### Extractor de sprites

`simpsons-sprites` saca los gráficos de la ROM para poder reemplazarlos por versiones en HD o
redibujadas. Los archivos se generan a partir de tus ROMs; no los incluyas en el repositorio.

```powershell
cmake --build build --target simpsons-sprites
build/simpsons-sprites.exe --rom-dir simpsons --out sprites_out --static --live --frames 6000 --players 4
```

| Opción | Efecto |
|---|---|
| `--rom-dir DIR`, `--out DIR` | ROMs de entrada y carpeta de salida |
| `--static` | Vuelca todos los tiles de la ROM (sprites de 16x16 y fondo de 8x8) |
| `--live` | Corre el juego sin ventana (partida automática) y guarda cada sprite que se dibuja |
| `--frames N`, `--players K` | Cuadros (3000 por omisión) y jugadores 1 a 4 (2 por omisión) |
| `--state ARCHIVO --load-at N` | Carga un estado guardado en el cuadro N antes de capturar |
| `--no-bg` | No captura los tiles de fondo |

Salida:

- `static/manifest_static.json` y `static/sprites_sheet_NN.png`, `static/bg_sheet_NN.png`: hojas
  indexadas (plumas 0 a 15 en gris, la 0 transparente). La posición depende solo del código:
  en sprites, hoja = código / 4096, x = (código % 64) * 16, y = ((código % 4096) / 64) * 16.
  Los tiles vacíos y los repetidos se dejan en blanco; `duplicate_of` da pares `[código, primero]`.
- `manifest.json` (captura en vivo) y las carpetas `sprites/rgba`, `sprites/indexed`, `bg/rgba`, `bg/indexed`.

**Clave de un sprite**: `spr_<código en 4 hex>_<ancho>x<alto>`, con el ancho y el alto en tiles de 16x16
(1, 2, 4 u 8). El código es la palabra 1 de la entrada de sprite del K053247, tal como la lee el
hardware. Es la misma clave que ve el renderizador, así que un reemplazo se asocia con ella. Los tiles
de fondo usan `bgt_<código en 4 hex>` (8x8, código ya con banco).

Archivos por clave:

- `sprites/indexed/<clave>.png`: números de pluma (0 a 15), sin voltear ni escalar. Es la base para
  recolorear. Su paleta incrustada es la primera vista; la pluma 0 es transparente.
- `sprites/rgba/<clave>.png`: color real con transparencia (pluma 0). Las demás paletas vistas son
  `<clave>_palNN.png`; `NN` es el índice en la lista `palettes` del manifiesto. Si hay más de 32
  variantes, el resto solo se cuenta en `palettes_dropped`.
- Si dos claves tienen los mismos píxeles, solo la primera tiene archivos y la otra indica
  `same_as`.

Cada entrada de `manifest.json` lleva: `code`, `tiles_w`, `tiles_h`, `tile_codes` (códigos de los tiles de
ROM, fila por fila), `first_frame`, `frames_seen`, `draws`, los volteos usados (`flip_x`, `flip_y`,
`mirror_x`, `mirror_y`), el rango del zoom crudo (`zoom_raw`, 64 = 100 %), `has_pen15`,
`shadow_modes_seen` y `palettes`. Cada paleta trae `color` (índice de 16 colores, 0 a 127), `shadow`,
`draws`, `first_frame`, `file` y los 16 colores `colors` en RGB hex.

Composición: el sprite se guarda en su orientación natural (sin volteo ni zoom); el hardware lo voltea y
lo escala al dibujar. La pluma 15 con sombra activa (bits 10-11 del atributo) no es un color: el
renderizador oscurece lo que hay debajo, y en el PNG RGBA se muestra como negro al 40 %. Un cargador de
reemplazos puede buscar `hd/<clave>.png` (por ejemplo a 2x o 4x del tamaño de `px_w` x `px_h`) y usarlo en
lugar del sprite de 16 colores respetando los volteos y el zoom del objeto.

El gancho `g_video_hook` (`src/video/video.c`) permite a la herramienta ver el estado exacto de video
de cada cuadro; vale NULL salvo mientras captura.

## Portar a otro sistema

Todo es C99 portable salvo dos archivos:

- `src/platform/platform_win32.c`: video, audio, entrada y tiempo.
- `src/app/launcher_win32.c`: el launcher.

La interfaz que hay que implementar está en `src/platform/platform.h`.

## Licencia

MIT. Ver [LICENSE](LICENSE). La licencia cubre el código de este repo, no el juego.

El YM2151 (`src/sound/opm.c` y `opm_tablas.h`) es un port de ymfm (Aaron Giles, BSD-3-Clause) y conserva su aviso
en esos archivos.

Las voces del K053260 (`src/nucleos/k053260/k260.c` y `k260.h`) son un port de `k053260.cpp` de MAME 0.289 (Ernesto Corvi
y Alex W. Jackson, BSD-3-Clause), copiado sin cambios del núcleo común de [arcade-recomp](https://github.com/Xalcker/arcade-recomp);
conserva su aviso en esos archivos y su procedencia está en `src/nucleos/k053260/PROCEDENCIA.md`.

## Créditos

El comportamiento del hardware se tomó como referencia del código de MAME y de su documentación. MAME en conjunto
se distribuye con GPL-2.0 y cada archivo fuente indica su propia licencia en su encabezado (ymfm es BSD-3-Clause).
*The Simpsons* es © Konami y © 20th Century Studios; este proyecto no incluye ROMs.
