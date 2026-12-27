# Captain Commando (arcade), recompilado

El juego de arcade de Capcom (set `captcomm` de MAME 0.289 y sus 4 clones) con el 68000 recompilado a C y el resto de la placa
emulado. **Necesitas tus propias ROM:** el repo no trae nada del juego, y lo que sale de ellas (el código generado, las imágenes,
el audio, los estados guardados) no se versiona.

## Jugar

Lo más cómodo es [`arcade`](../../arcade/README.md), que lo prepara y lo abre: `arcade captcomm`. A mano:

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La carpeta
de ROM es la del set padre `captcomm`, con cada clon en una subcarpeta con su nombre. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/captcomm -B build/captcomm -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=C:\ruta\a\roms\captcomm
```

```powershell
cmake --build build/captcomm
```

```powershell
.\build\captcomm\captcomm.exe C:\ruta\a\roms\captcomm
```

Con `ARCADE_ROMS`, el build escribe el C del programa del 68000 de tu set dentro de `build/` y `captcomm` lo usa. Sin esa opción, o
con otro set (`--set`), corre el intérprete, a la misma velocidad de juego. Para recompilar un clon: `-DARCADE_SET=<clon>`.

Usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en
[`frontal/README.md`](../../frontal/README.md). Los datos van a `arcade_datos/captcomm/`.

Son 4 jugadores y 2 botones por jugador. Qué hace cada botón no está anotado: el juego se dio de alta solo (`tools/alta/auto.py`). F2 es el
interruptor de prueba, que abre el menú de servicio del arcade si el juego lo tiene.

**De fábrica juegan dos.** La placa admite cuatro, pero el juego lo decide con uno de sus interruptores. Para jugar de tres o de cuatro, en el
menú (Esc): **Interruptores (DIP)**, **Jugadores**, y **Guardar y reiniciar**. Se queda guardado; para una sola vez, `--opcion jugadores=4`.

La placa no tiene memoria no volátil: los récords se pierden al cerrar, como en el arcade al apagarlo. El estado guardado sirve
para la misma versión del programa y el mismo set; si cambia cualquiera de los dos, se rechaza.

## Sin ventana: `captcommrun`

Corre el juego sin ventana y es lo que usan las comprobaciones contra MAME. Entre otras opciones: `--mode interp|recomp|validate`,
`--frames N`, `--avanzar`, `--jugadores N`, `--png CARPETA --cada N` y `--wav ARCHIVO`. La lista completa la da
`captcommrun --ayuda`.

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta, con lo que quedó acotado, en
[`ESTADO.md`](ESTADO.md). Lo que falta: que alguien lo juegue en la ventana. Las comprobaciones ven que los mandos cambian la
partida y que es la de MAME, no si se puede terminar.
