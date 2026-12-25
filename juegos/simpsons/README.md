# The Simpsons (Konami, arcade 1991): recompilación estática

Recompilador estático del arcade *The Simpsons* (set `simpsons` de MAME y sus 8 clones) a C99 portable, con el hardware de la placa reimplementado. El programa de la CPU principal (Konami 053248, derivado del 6809) se traduce a funciones C al compilar y el juego corre con ese código; el intérprete sirve para descubrir código que falte, para validar y para correr sin código generado, y se puede quitar del binario.

Este juego tenía su propio repo (`simpsons-arcade-recomp`) y entró al monorepo el 22 de diciembre de 2026, con su historial. El Z80, el YM2151 y el K053260 son los de [`nucleos/`](../../nucleos); aquí queda lo de la placa. Sus compuertas están en [ESTADO.md](ESTADO.md) y la ficha en [ficha.md](ficha.md). Todos los comandos de este documento se corren desde la raíz del monorepo.

## Lo que no incluye

El repo no trae ROMs, código generado a partir del juego ni arte del juego. Para correrlo necesitas tus propias ROMs (set `simpsons` de MAME).

## Cómo poner las ROMs

La carpeta del set `simpsons` contiene sus programas, el del Z80, la EEPROM y los gráficos y sonidos, que comparten todas las versiones. Cada clon va en una subcarpeta con su nombre (por ejemplo `simpsons\simpsons2pj\`) y solo necesita los archivos que cambian; el resto se busca en la carpeta del principal y en las de los demás sets, primero por nombre y después por CRC-32. También sirven los sets completos de MAME. La carpeta puede estar donde quieras; si la pones dentro del monorepo, usa `roms\simpsons\`, que está en `.gitignore`.

## Compilar y probar

Hacen falta CMake 3.20 o más reciente, Ninja y clang con clang++ (LLVM) y, para jugar, SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)):

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/simpsons -B build/simpsons -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=C:\ruta\roms\simpsons
```

```powershell
cmake --build build/simpsons
```

```powershell
ctest --test-dir build/simpsons
```

Con `ARCADE_ROMS`, `simpsons-recomp` genera el C de la CPU principal durante el build (un archivo por banco) y después compila todo junto. Sin `ARCADE_ROMS` compila igual, con el intérprete, y corre la prueba que no necesita ROM. Sin SDL3 no se arma `simpsons`.

| Opción de CMake | Valor por omisión | Efecto |
|---|---|---|
| `ARCADE_ROMS` | vacía | Carpeta de ROMs de la que se recompila. |
| `ARCADE_SET` | `auto` | Versiones que se recompilan: `auto` (todas las que estén completas) o una lista separada por `;`, por ejemplo `simpsons;simpsons2pj`. |
| `SIMPSONS_WITH_INTERP` | `ON` | Incluye el intérprete. Con `OFF`, el binario solo tiene código recompilado. |
| `SIMPSONS_WITH_MODS` | `ON` | Incluye los ganchos de los mods. |
| `SIMPSONS_COVERAGE` | `coverage/simpsons_cov.txt` de este juego | Cobertura del set principal; la de cada clon es `<set>_cov.txt`, en la misma carpeta. |

Con `auto`, si agregas ROMs después vuelve a configurar. Al configurar, CMake dice qué versiones recompila.

Las pruebas en Python (las tablas del cargador contra `ficha.md`) son:

```powershell
python -m unittest discover -s juegos/simpsons/tests -p "test_*.py"
```

Sin Visual Studio se puede compilar con LLVM-MinGW y [`cmake/llvm-mingw-toolchain.cmake`](cmake/llvm-mingw-toolchain.cmake) (pon su carpeta en `LLVM_MINGW`). Ese camino no se volvió a probar desde que el juego entró al monorepo.

## Jugar

Lo más cómodo es [`arcade`](../../arcade/README.md), que lo prepara y lo abre: `arcade simpsons`. Si lo compilaste a mano:

```powershell
.\build\simpsons\simpsons.exe C:\ruta\roms\simpsons
```

`simpsons` usa la ventana común a todos los juegos: sus opciones, teclas, mandos, ranuras de estado, rebobinado y avance rápido están en [`frontal/README.md`](../../frontal/README.md). El botón 1 ataca y el 2 salta. La EEPROM (récords y ajustes) y los estados van a `arcade_datos/simpsons/`. Si jugabas con la ventana anterior, ese documento dice cómo traer tus récords y estados.

Lo propio de este juego está en el menú (Esc):

| Fila | Qué hace | Para `--opcion` |
|---|---|---|
| Panorámico | Pantalla ancha 16:9, al momento | `panoramico` |
| Ajustes del juego | Dificultad, jugadores, monedas, inicio premium, sonido en la atracción, pantalla volteada, salida de sonido y botones Start; se aplican con «Guardar y reiniciar» | `dificultad`, `jugadores`, `monedas`, `inicio_premium`, `sonido_atraccion`, `pantalla_volteada`, `salida_sonido`, `boton_start` |
| Mods | Vidas infinitas, invencibilidad y empezar en un nivel; al momento | `vidas`, `invencible`, `nivel` |

`--opcion` acepta el valor como sale en el menú o su posición desde 0: `--opcion dificultad=Difícil`, `--opcion dificultad=2`, `--opcion vidas=1`.

El interruptor de prueba del arcade es F2. Su pantalla de opciones usa código que quizá no esté recompilado; si la placa se detiene por eso, el programa lo dice y puedes arrancar con `--interprete`.

### Versiones del juego

| Set de MAME | Versión | Jugadores |
|---|---|---|
| `simpsons` (principal) | Mundo, versión 1 | 4 |
| `simpsons4pe` | Mundo, versión 2 | 4 |
| `simpsons4pe2` | Mundo, versión 3 | 4 |
| `simpsons4pa` | Asia | 4 |
| `simpsons2p` | Mundo, versión 1 | 2 |
| `simpsons2p2` | Mundo, versión 2 | 2 |
| `simpsons2p3` | Mundo, versión 3 | 2 |
| `simpsons2pa` | Asia | 2 |
| `simpsons2pj` | Japón | 2 |

Se elige con `--set`, por ejemplo `--set simpsons2pj`. `--describir` las lista con sus títulos de MAME. Los archivos de cada una, con sus nombres y CRC, están en [`src/machine/romsets.def`](src/machine/romsets.def).

- Cada versión tiene su código recompilado, porque el programa de la CPU cambia; los bloques idénticos se comparten. Una que no se recompiló corre con el intérprete.
- La EEPROM y los estados son de una versión: cargar un estado de otra se rechaza con un mensaje.
- Los mods solo existen para el set principal, porque sus ganchos son direcciones de ese programa.
- Las de 2 jugadores solo tienen los controles y las monedas de los jugadores 1 y 2.

### Pantalla ancha 16:9

Muestra 48 columnas más a cada lado: 384x224, que se ve a 16:9 (la imagen original, 288x224, se ve a 4:3). Los márgenes salen de lo que ya está en la memoria de vídeo: las capas de fondo del K052109 miden 512 píxeles de ancho y los sprites se dibujan también fuera del área original. La capa fija (marcador y textos) solo se dibuja sobre las 288 columnas originales.

Es solo presentación: el juego no cambia y las columnas centrales son idénticas con la opción puesta o quitada. Lo que se puede ver en los márgenes:

- al empezar algunos niveles (Krustyland, Springfield Butte, Channel 6) el juego todavía no escribió esas columnas; en vez de los restos de la escena anterior se ven vacías hasta que las escribe. Al cargar un estado o rebobinar, los restos pueden volver a verse hasta la siguiente escena;
- en el nivel 4 (el del elevador), márgenes negros;
- posiblemente, personajes que el juego ya colocó fuera del área original, o que desaparecen al salir de ella.

Con la pantalla volteada (ajuste de la EEPROM) se muestra la imagen original con bordes negros.

### Mods

| Mod | `--mod` de `simpsons-cli` | Qué hace |
|---|---|---|
| Vidas infinitas | `vidas` | Los jugadores nunca pierden una vida (se omite el `DECW [$1848]` de la rutina de muerte, banco 1C:705E). |
| Invencibilidad | `invencible` | Los golpes y el daño por tiempo ya no restan energía (se omiten los `STA 27,X/U` que la guardan); el golpe, la animación y el empuje siguen igual. |
| Empezar en un nivel | `nivel=N` (1 a 8) | Al empezar la partida se salta al nivel elegido, con los jugadores ya iniciados. |

Son un ajuste tuyo: no se guardan en los estados ni en el rebobinado y se pueden cambiar en cualquier momento. Cada gancho es una dirección (`banco:PC`) de [`src/mods/hooks.txt`](src/mods/hooks.txt); el recompilador emite antes de esa instrucción una sola comprobación `if (g_mods & MASCARA)`, así que con los mods apagados no cambia ningún registro, ciclo ni cuenta de instrucciones. `-DSIMPSONS_WITH_MODS=OFF` genera el código sin ganchos.

## Cómo funciona

1. `src/cpu/konami_isa.c` describe cada opcode del 053248 con una plantilla de C. Esa tabla es la única fuente de la semántica: de ella salen el intérprete y el código recompilado.
2. `tools/recomp/recomp.cpp` recorre el código desde los vectores de reinicio e interrupción y desde los puntos de `coverage/<set>_cov.txt`, sigue los cambios de banco (`SETLN`) y genera una función C por bloque básico.
3. `src/cpu/kruntime.c` despacha los bloques por (banco, PC) y tiene cuatro modos: **recompilado** (solo código nativo; si falta un bloque, se detiene), **descubrimiento** (interpreta lo que falte y lo anota), **intérprete** (referencia) y **validación** (cada bloque se ejecuta recompilado y después en el intérprete, con los mismos accesos, y se comparan registros y ciclos).
4. El Z80 de sonido no se recompila: corre interpretado con [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md). La placa (`src/machine/simpsons.c`) le pone el bus, el reloj, la INT que pide la CPU principal al leer `0x1FC4` y el NMI del K053260.
5. El resto de la placa está en C: tilemaps K052109, sprites K053246/K053247 y mezclador K053251 (`src/video/`), EEPROM ER5911 (`src/machine/eeprom.c`) y los adaptadores del YM2151 y del K053260 (`src/sound/`).
6. [`driver.c`](driver.c) es lo que el juego le da a la ventana común: no abre ventanas, no define teclas ni guarda archivos.

## Herramientas

### Completar la cobertura

Los saltos indirectos solo se resuelven en ejecución. Para que el modo recompilado no encuentre código faltante, este script juega en modo descubrimiento (partidas automáticas de 1 a 4 jugadores y recorridos al azar del modo de prueba), recompila y repite hasta que no aparezca código nuevo. Necesita un build con `-DARCADE_ROMS`:

```powershell
bash juegos/simpsons/tools/discover.sh --rom-dir C:\ruta\roms\simpsons --set all build/simpsons
```

Cada versión tiene su cobertura en `coverage/`. Para una versión nueva conviene sembrarla desde la principal: `simpsons-recomp --rom-dir DIR --seed simpsons <set> --cov juegos/simpsons/coverage/simpsons_cov.txt --seed-out juegos/simpsons/coverage/<set>_cov.txt` copia solo las entradas donde el código es idéntico en las dos ROM.

### Sin ventana: `simpsons-cli`

```powershell
.\build\simpsons\simpsons-cli.exe --rom-dir C:\ruta\roms\simpsons --mode validate --frames 3000 --autoplay --shot captura.png --wav audio.wav
```

`--list-sets` dice qué ROM hay y qué está recompilado; `--set ID` elige la versión, `--setting I=V` un ajuste de la EEPROM, `--mod vidas,invencible,nivel=3` los mods, `--wide 48` la captura ancha y `--sound-scan 00 EF 900` mide cada comando de sonido. Las capturas, los WAV y los estados llevan contenido del juego: no se versionan.

### Comparar con MAME

`--dump-frames` de `simpsons-cli` y [`mame/volcado_cuadros.lua`](mame/volcado_cuadros.lua) (MAME 0.289, set `simpsons`) escriben el formato v1 del oráculo ([docs/ORACULO.md](../../docs/ORACULO.md)). El «cuadro» cuenta las entradas a la IRQ de la CPU principal, no los fotogramas de vídeo; las regiones son las de la [ficha](ficha.md).

```powershell
.\build\simpsons\simpsons-cli.exe --rom-dir C:\ruta\roms\simpsons --dump-frames build\simpsons-recomp.txt --dump-samples 3000 --frames 100000
```

```powershell
$env:MAME_VOLCADO = "build\simpsons-mame.txt"; $env:MAME_IRQS = "3000"; & "C:\ruta\a\mame.exe" simpsons -rompath C:\ruta\roms -video none -sound none -nothrottle -str 120 -cfg_directory build\mame\cfg -nvram_directory build\mame\nvram -autoboot_script juegos\simpsons\mame\volcado_cuadros.lua
```

```powershell
python tools/oraculo/oraculo.py comparar build\simpsons-mame.txt build\simpsons-recomp.txt
```

Los dos volcados son deterministas, pero **no coinciden del todo**: la IRQ cae en otro punto del bucle principal y eso cambia la cima de la pila. La explicación, con las mediciones, está en [`docs/SIMPSONS-DIVERGENCIA.md`](../../docs/SIMPSONS-DIVERGENCIA.md), y las cifras medidas en este repo, en [ESTADO.md](ESTADO.md). Los issues abiertos siguen en el repo anterior: [1](https://github.com/Xalcker/simpsons-arcade-recomp/issues/1) y [3](https://github.com/Xalcker/simpsons-arcade-recomp/issues/3).

### Extractor de sprites

`simpsons-sprites` saca los gráficos de tu ROM para poder reemplazarlos por versiones redibujadas. Lo que genera es arte del juego: no lo versiones (`sprites_out/` está en `.gitignore`).

```powershell
.\build\simpsons\simpsons-sprites.exe --rom-dir C:\ruta\roms\simpsons --out sprites_out --static --live --frames 6000 --players 4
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

- `static/manifest_static.json` y las hojas `static/sprites_sheet_NN.png` y `static/bg_sheet_NN.png`, indexadas (plumas 0 a 15 en gris, la 0 transparente). La posición depende solo del código: en sprites, hoja = código / 4096, x = (código % 64) * 16, y = ((código % 4096) / 64) * 16. Los tiles vacíos y los repetidos se dejan en blanco; `duplicate_of` da pares `[código, primero]`.
- `manifest.json` (captura en vivo) y las carpetas `sprites/rgba`, `sprites/indexed`, `bg/rgba` y `bg/indexed`.

La clave de un sprite es `spr_<código en 4 hex>_<ancho>x<alto>`, con el ancho y el alto en tiles de 16x16 (1, 2, 4 u 8); el código es la palabra 1 de la entrada de sprite del K053247, la misma que ve el dibujante. Los tiles de fondo usan `bgt_<código en 4 hex>`.

- `sprites/indexed/<clave>.png`: números de pluma, sin voltear ni escalar; es la base para recolorear.
- `sprites/rgba/<clave>.png`: color real con transparencia. Las demás paletas vistas son `<clave>_palNN.png` (índice en `palettes` del manifiesto; con más de 32 variantes, el resto se cuenta en `palettes_dropped`).
- Si dos claves tienen los mismos píxeles, solo la primera tiene archivos y la otra indica `same_as`.

Cada entrada de `manifest.json` lleva `code`, `tiles_w`, `tiles_h`, `tile_codes`, `first_frame`, `frames_seen`, `draws`, los volteos usados (`flip_x`, `flip_y`, `mirror_x`, `mirror_y`), el rango del zoom (`zoom_raw`, 64 = 100 %), `has_pen15`, `shadow_modes_seen` y `palettes` (con `color`, `shadow`, `draws`, `first_frame`, `file` y los 16 colores). La pluma 15 con sombra activa no es un color: el dibujante oscurece lo que hay debajo, y en el PNG se muestra como negro al 40 %.

## Lo que la ventana anterior tenía y esta no

- La prueba de sonido y música (reproducía las 46 piezas y los efectos sin arrancar el juego).
- Del launcher: la escala, el modo de la CPU y «Volver al launcher». Las dos primeras son opciones de la línea de órdenes; la carpeta de ROMs y la versión se eligen en [`arcade`](../../arcade/README.md).
- El menú con la tipografía del propio juego y el aviso «— mods» en la barra de título.

## Licencia

MIT, la del monorepo ([LICENSE](../../LICENSE)). La licencia cubre el código, no el juego.

El YM2151 ([`nucleos/ym2151`](../../nucleos/ym2151/PROCEDENCIA.md), port de ymfm de Aaron Giles) y las voces del K053260 ([`nucleos/k053260`](../../nucleos/k053260/PROCEDENCIA.md), port de `k053260.cpp` de MAME 0.289, de Ernesto Corvi y Alex W. Jackson) son BSD-3-Clause y llevan su aviso completo. MAME en conjunto es GPL-2.0 y cada archivo indica su licencia en su encabezado; para el resto del código, MAME solo es referencia de datos y comportamiento.

*The Simpsons* es © Konami y © 20th Century Studios; este proyecto no incluye ROMs.
