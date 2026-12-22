# Teenage Mutant Ninja Turtles: Turtles in Time (arcade), recompilado

El juego de arcade de Konami (set `tmnt2` de MAME 0.289) con el 68000 recompilado a C y el resto de la placa emulado. **Necesitas tus
propias ROM:** el repo no trae nada del juego, y lo que sale de ellas (el código generado, las imágenes, el audio, los estados
guardados) no se versiona.

## Jugar (Windows)

Hacen falta CMake 3.20 o más reciente, Ninja y clang (LLVM). La carpeta de ROM es la del set padre `tmnt2`, con cada clon en una
subcarpeta con su nombre. Desde la raíz del repo:

```powershell
cmake -S juegos/tmnt2 -B build/tmnt2 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DTMNT2_ROMS=C:\ruta\a\roms\tmnt2
```

```powershell
cmake --build build/tmnt2
```

```powershell
.\build\tmnt2\tmnt2play.exe C:\ruta\a\roms\tmnt2
```

Con `TMNT2_ROMS`, el build escribe el C del programa del 68000 de tu set dentro de `build/` y `tmnt2play` lo usa. Sin esa opción, o
con otro set, corre el intérprete (a la misma velocidad: 59 cuadros por segundo en el equipo de prueba).

Opciones de `tmnt2play`: `--set NOMBRE` (un clon), `--escala N` (tamaño de la ventana, 3 por omisión), `--datos CARPETA`,
`--interprete`, `--sin-sonido`.

La EEPROM y el estado guardado van a la carpeta `tmnt2play_datos` (en la carpeta desde la que lo ejecutes), un archivo por set.

### Teclas

| | Jugador 1 | Jugador 2 | Jugador 3 (teclado numérico) | Jugador 4 |
|---|---|---|---|---|
| Moverse | flechas | I J K L | 8 4 5 6 | T F G H |
| Atacar | Z | N | 0 | V |
| Saltar | X | M | . | B |
| Start | 1 | 2 | * | 4 |
| Moneda | 5 | 6 | 7 | 8 |

**F5** guarda el estado, **F7** lo carga, **F3** reinicia la placa, **P** pausa, **F8** silencia y **Esc** sale.

No todos los sets tienen lo mismo. En `tmnt2` y `tmht24pe` no hay Start: se mete una moneda y se arranca con atacar. En `tmht22pe` y
`tmnt22pu` solo juegan dos. Las teclas que el set no tiene no hacen nada.

El estado guardado sirve para la misma versión del programa y el mismo set; si cambia cualquiera de los dos, se rechaza.

## Sin ventana: `tmnt2run`

Corre el juego sin ventana (en Windows y Linux; en macOS no se ha probado) y es lo que usan las comprobaciones contra MAME. Entre
otras opciones: `--mode interp|recomp|validate`, `--frames N`, `--avanzar`, `--jugadores N`, `--png CARPETA --cada N`,
`--wav ARCHIVO`, `--estado-guardar ARCHIVO` y `--estado-cargar ARCHIVO`. La lista completa está al principio de
[`tools/tmnt2run.c`](tools/tmnt2run.c).

### Que no quede nada al intérprete

El análisis del recompilador no ve todo el programa por sí solo: en una partida quedan unas pocas instrucciones que ejecuta el
intérprete (mismo resultado, solo más lentas). Para cubrirlas, graba trazas de partida y vuelve a generar:

```powershell
New-Item -ItemType Directory -Force build\tmnt2\trazas
```

```powershell
.\build\tmnt2\tmnt2run.exe C:\ruta\a\roms\tmnt2 --frames 30000 --avanzar --jugadores 4 --trace build\tmnt2\trazas\partida.trace
```

```powershell
cmake -S juegos/tmnt2 -B build/tmnt2
```

```powershell
cmake --build build/tmnt2
```

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta, con lo que quedó acotado, en
[`ESTADO.md`](ESTADO.md). Lo más visible que falta: no está en ningún launcher (se diseña en la fase 5 del plan), la ventana es solo
de Windows y la partida comparada con MAME llega hasta el principio del nivel 2.
