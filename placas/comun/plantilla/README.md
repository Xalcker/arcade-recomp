# @TITULO@ (arcade), recompilado

El juego de arcade de @FABRICANTE@ (set `mijuego` de MAME 0.289@CLONES@) con el @CPU@ recompilado a C y el resto de la placa
emulado. **Necesitas tus propias ROM:** el repo no trae nada del juego, y lo que sale de ellas (el código generado, las imágenes,
el audio, los estados guardados) no se versiona.

## Jugar

Lo más cómodo es [`arcade`](../../arcade/README.md), que lo prepara y lo abre: `arcade mijuego`. A mano:

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La carpeta
de ROM es la del set padre `mijuego`, con cada clon en una subcarpeta con su nombre. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/mijuego -B build/mijuego -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=C:\ruta\a\roms\mijuego
```

```powershell
cmake --build build/mijuego
```

```powershell
.\build\mijuego\mijuego.exe C:\ruta\a\roms\mijuego
```

Con `ARCADE_ROMS`, el build escribe el C del programa del @CPU@ de tu set dentro de `build/` y `mijuego` lo usa. Sin esa opción, o
con otro set (`--set`), corre el intérprete, a la misma velocidad de juego. Para recompilar un clon: `-DARCADE_SET=<clon>`.

Usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en
[`frontal/README.md`](../../frontal/README.md). Los datos van a `arcade_datos/mijuego/`.

POR COMPLETAR (G7): cuántos juegan y qué hace cada botón, qué guarda la placa al apagarse y qué hace F2 (el interruptor de prueba).

## Sin ventana: `mijuegorun`

Corre el juego sin ventana y es lo que usan las comprobaciones contra MAME. Entre otras opciones: `--mode interp|recomp|validate`,
`--frames N`, `--avanzar`, `--jugadores N`, `--png CARPETA --cada N` y `--wav ARCHIVO`. La lista completa la da
`mijuegorun --ayuda`.

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta, con lo que quedó acotado, en
[`ESTADO.md`](ESTADO.md). Lo que falta: POR COMPLETAR (G7).
