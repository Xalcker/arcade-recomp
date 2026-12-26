# Double Dragon (arcade), recompilado

El juego de arcade de Technos Japan (set `ddragon` de MAME 0.289 y sus 7 clones) con el programa de su CPU principal, un HD6309, recompilado a C, y
el resto de la placa emulado: la segunda CPU (HD63701Y0), la del sonido (MC6809), el YM2151, los dos MSM5205 y el vídeo. **Necesitas tus propias
ROM:** el repo no trae nada del juego, y lo que sale de ellas (el código generado, las imágenes, el audio, los estados guardados) no se versiona.

## Jugar

Lo más cómodo es [`arcade`](../../arcade/README.md), que lo prepara y lo abre: `arcade ddragon`. A mano:

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La carpeta de ROM es la del
set padre `ddragon`, con cada clon en una subcarpeta con su nombre. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/ddragon -B build/ddragon -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=C:\ruta\a\roms\ddragon
```

```powershell
cmake --build build/ddragon
```

```powershell
.\build\ddragon\ddragon.exe C:\ruta\a\roms\ddragon
```

Con `ARCADE_ROMS`, el build escribe el C del programa de tu set dentro de `build/` y `ddragon` lo usa. Sin esa opción, o con otro set
(`--set ddragonj`), corre el intérprete, a la misma velocidad de juego. Para recompilar un clon: `-DARCADE_SET=ddragonj`.

`ddragon` usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en [`frontal/README.md`](../../frontal/README.md). Los datos van
a `arcade_datos/ddragon/`. Juegan dos, con moneda y Start, y tres botones: el 1 patea, el 2 salta y el 3 da puñetazos. Los interruptores DIP quedan como de
fábrica: todavía no están en el menú (en `ddragonrun`, `--dsw0` y `--dsw1`).

La placa no guarda nada al apagar: los récords se pierden, como en el arcade. El estado guardado sirve para la misma versión del programa y el
mismo set; si cambia cualquiera de los dos, se rechaza.

## Sin ventana: `ddragonrun`

Corre el juego sin ventana y es lo que usan las comprobaciones contra MAME. Entre otras opciones: `--mode interp|recomp|validate`, `--frames N`,
`--avanzar`, `--jugadores N`, `--png CARPETA --cada N` y `--wav ARCHIVO`. La lista completa la da `ddragonrun --ayuda`.

## Dónde está cada cosa

- [`placas/technos-ddragon`](../../placas/technos-ddragon/): la placa, que es la misma de Double Dragon II. La CPU principal, el mapa, el vídeo y el
  reparto del tiempo entre las tres CPU.
- `src/`: lo que solo tiene este juego. La segunda CPU, el sonido y la tabla de sets.

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta, en [`ESTADO.md`](ESTADO.md). Lo que falta: la ventana no se ha
probado fuera de Windows, y la partida automática pasa el primer nivel y se queda en el segundo, así que los siguientes no se han comparado con MAME.
