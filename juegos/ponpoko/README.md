# Ponpoko (arcade), recompilado

El juego de arcade de Sigma Enterprises Inc. (set `ponpoko` de MAME 0.289 y sus 2 clones) con el Z80 recompilado a C y el resto de la placa
emulado. **Necesitas tus propias ROM:** el repo no trae nada del juego, y lo que sale de ellas (el código generado, las imágenes,
el audio, los estados guardados) no se versiona.

## Jugar

Lo más cómodo es [`arcade`](../../arcade/README.md), que lo prepara y lo abre: `arcade ponpoko`. A mano:

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La carpeta
de ROM es la del set padre `ponpoko`, con cada clon en una subcarpeta con su nombre. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/ponpoko -B build/ponpoko -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=C:\ruta\a\roms\ponpoko
```

```powershell
cmake --build build/ponpoko
```

```powershell
.\build\ponpoko\ponpoko.exe C:\ruta\a\roms\ponpoko
```

Con `ARCADE_ROMS`, el build escribe el C del programa del Z80 de tu set dentro de `build/` y `ponpoko` lo usa. Sin esa opción, o
con otro set (`--set`), corre el intérprete, a la misma velocidad de juego. Para recompilar un clon: `-DARCADE_SET=<clon>`.

Usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en
[`frontal/README.md`](../../frontal/README.md). Los datos van a `arcade_datos/ponpoko/`.

Eres un tanuki que sube por escaleras y plataformas: el nivel se pasa al comerse todas las zanahorias. Se juega con la palanca y el
botón 1, que salta. Juegan dos por turnos, y cualquiera de los dos mandos mueve al que le toca. A diferencia de Pac-Man, su monitor va
acostado.
F2 no hace nada: el juego no tiene interruptor de prueba en sus mandos. Los interruptores DIP se cambian en el menú (en el programa sin ventana, con `--dip`).

La placa no guarda nada al apagar: el récord se pierde, como en el arcade. El estado guardado sirve para la misma versión del
programa y el mismo set; si cambia cualquiera de los dos, se rechaza.

## Sin ventana: `ponpokorun`

Corre el juego sin ventana y es lo que usan las comprobaciones contra MAME. Entre otras opciones: `--mode interp|recomp|validate`,
`--frames N`, `--jugar`, `--jugadores N`, `--png CARPETA --cada N` y `--wav ARCHIVO`. La lista completa la da
`ponpokorun --ayuda`.

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta, con lo que quedó acotado, en
[`ESTADO.md`](ESTADO.md). Una partida grabada pasa el primer nivel, y las partidas de casi nueve minutos son las de MAME en los tres
sets. Lo que falta: que alguien lo juegue en la ventana.
