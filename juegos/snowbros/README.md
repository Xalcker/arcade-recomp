# Snow Bros. - Nick & Tom (arcade), recompilado

El juego de arcade de Toaplan sobre placa Kaneko (set `snowbros` de MAME 0.289 y sus 5 clones) con el 68000 recompilado a C y el
resto de la placa (Z80, YM3812 y el chip de sprites Pandora) emulado. **Necesitas tus propias ROM:** el repo no trae nada del juego,
y lo que sale de ellas (el código generado, las imágenes, el audio, los estados guardados) no se versiona.

## Jugar

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La carpeta
de ROM es la del set padre `snowbros`, con cada clon en una subcarpeta con su nombre. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/snowbros -B build/snowbros -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DSNOWBROS_ROMS=C:\ruta\a\roms\snowbros
```

```powershell
cmake --build build/snowbros
```

```powershell
.\build\snowbros\snowbros.exe C:\ruta\a\roms\snowbros
```

Con `SNOWBROS_ROMS`, el build escribe el C del programa del 68000 de tu set dentro de `build/` y `snowbros` lo usa. Sin esa opción,
o con otro set (`--set snowbrosa`), corre el intérprete, a la misma velocidad de juego. Para recompilar un clon:
`-DSNOWBROS_SET=snowbrosa`.

`snowbros` usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en
[`frontal/README.md`](../../frontal/README.md). Los datos van a `arcade_datos/snowbros/`. Juegan dos, con moneda y Start; el botón 1
dispara y el 2 salta. F2 pone o quita el interruptor de prueba de la placa. Los demás interruptores DIP quedan como de fábrica:
todavía no están en el menú (en `snowbrosrun`, `--dsw1` y `--dsw2`).

La placa no guarda nada al apagar: los récords se pierden, como en el arcade. El estado guardado sirve para la misma versión del
programa y el mismo set; si cambia cualquiera de los dos, se rechaza.

## Sin ventana: `snowbrosrun`

Corre el juego sin ventana y es lo que usan las comprobaciones contra MAME. Entre otras opciones: `--mode interp|recomp|validate`,
`--frames N`, `--avanzar`, `--jugadores N`, `--dsw2 BF` (invulnerable), `--png CARPETA --cada N` y `--wav ARCHIVO`. La lista
completa está al principio de [`tools/snowbrosrun.c`](tools/snowbrosrun.c).

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta, con lo que quedó acotado, en
[`ESTADO.md`](ESTADO.md). Lo que falta: todavía no hay launcher (`arcade`, ver el [estándar](../../docs/ESTANDAR.md)), la ventana no
se ha probado fuera de Windows y la partida automática no pasa de los primeros pisos, así que los jefes no se han comparado con MAME.
