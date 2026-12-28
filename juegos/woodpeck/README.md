# Woodpecker (arcade), recompilado

El juego de arcade de Amenip (Palcom Queen River) (set `woodpeck` de MAME 0.289 y su clon) con el Z80 recompilado a C y el resto de la placa
emulado. **Necesitas tus propias ROM:** el repo no trae nada del juego, y lo que sale de ellas (el código generado, las imágenes,
el audio, los estados guardados) no se versiona.

## Jugar

Lo más cómodo es [`arcade`](../../arcade/README.md), que lo prepara y lo abre: `arcade woodpeck`. A mano:

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La carpeta
de ROM es la del set padre `woodpeck`, con cada clon en una subcarpeta con su nombre. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/woodpeck -B build/woodpeck -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=C:\ruta\a\roms\woodpeck
```

```powershell
cmake --build build/woodpeck
```

```powershell
.\build\woodpeck\woodpeck.exe C:\ruta\a\roms\woodpeck
```

Con `ARCADE_ROMS`, el build escribe el C del programa del Z80 de tu set dentro de `build/` y `woodpeck` lo usa. Sin esa opción, o
con otro set (`--set`), corre el intérprete, a la misma velocidad de juego. Para recompilar un clon: `-DARCADE_SET=<clon>`.

Usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en
[`frontal/README.md`](../../frontal/README.md). Los datos van a `arcade_datos/woodpeck/`.

Juegan dos por turnos, como en el mueble vertical: cualquiera de los dos mandos
mueve al que le toca. Se juega con la palanca y el botón 1. Qué hace el botón no está anotado.
F2 no hace nada: el juego no tiene interruptor de prueba en sus mandos. Los interruptores DIP se cambian en el menú (en el programa sin ventana, con `--dip`).

La placa no guarda nada al apagar: el récord se pierde, como en el arcade. El estado guardado sirve para la misma versión del
programa y el mismo set; si cambia cualquiera de los dos, se rechaza.

## Sin ventana: `woodpeckrun`

Corre el juego sin ventana y es lo que usan las comprobaciones contra MAME. Entre otras opciones: `--mode interp|recomp|validate`,
`--frames N`, `--jugar`, `--jugadores N`, `--png CARPETA --cada N` y `--wav ARCHIVO`. La lista completa la da
`woodpeckrun --ayuda`.

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta, con lo que quedó acotado, en
[`ESTADO.md`](ESTADO.md). Lo que falta: que alguien lo juegue en la ventana. Las comprobaciones ven que los mandos cambian la
partida y que es la de MAME, no si se puede terminar.
