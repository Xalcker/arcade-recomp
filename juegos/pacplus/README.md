# Pac-Man Plus (arcade), recompilado

El juego de arcade de Namco (Midway license) (set `pacplus` de MAME 0.289) con el Z80 recompilado a C y el resto de la placa
emulado. **Necesitas tus propias ROM:** el repo no trae nada del juego, y lo que sale de ellas (el código generado, las imágenes,
el audio, los estados guardados) no se versiona.

## Jugar

Lo más cómodo es [`arcade`](../../arcade/README.md), que lo prepara y lo abre: `arcade pacplus`. A mano:

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La carpeta
de ROM es la del set padre `pacplus`, con cada clon en una subcarpeta con su nombre. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/pacplus -B build/pacplus -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=C:\ruta\a\roms\pacplus
```

```powershell
cmake --build build/pacplus
```

```powershell
.\build\pacplus\pacplus.exe C:\ruta\a\roms\pacplus
```

Con `ARCADE_ROMS`, el build escribe el C del programa del Z80 de tu set dentro de `build/` y `pacplus` lo usa. Sin esa opción, o
con otro set (`--set`), corre el intérprete, a la misma velocidad de juego. Para recompilar un clon: `-DARCADE_SET=<clon>`.

Usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en
[`frontal/README.md`](../../frontal/README.md). Los datos van a `arcade_datos/pacplus/`.

Juegan dos por turnos, como en el mueble vertical: cualquiera de los dos mandos
mueve al que le toca. Se juega con la palanca, sin botones.
F2 pone o quita el interruptor de prueba. Los interruptores DIP se cambian en el menú (en el programa sin ventana, con `--dip`).

La placa no guarda nada al apagar: el récord se pierde, como en el arcade. El estado guardado sirve para la misma versión del
programa y el mismo set; si cambia cualquiera de los dos, se rechaza.

## Sin ventana: `pacplusrun`

Corre el juego sin ventana y es lo que usan las comprobaciones contra MAME. Entre otras opciones: `--mode interp|recomp|validate`,
`--frames N`, `--jugar`, `--jugadores N`, `--png CARPETA --cada N` y `--wav ARCHIVO`. La lista completa la da
`pacplusrun --ayuda`.

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta, con lo que quedó acotado, en
[`ESTADO.md`](ESTADO.md). Lo que falta: que alguien lo juegue en la ventana. Las comprobaciones ven que los mandos cambian la
partida y que es la de MAME, no si se puede terminar.
