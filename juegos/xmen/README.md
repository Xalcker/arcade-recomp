# X-Men (arcade), recompilado

El juego de arcade de Konami (1992, GX065; set `xmen` de MAME 0.289 y 10 de sus clones) con el 68000 recompilado a C y el resto de
la placa (Z80, YM2151, K054539, K054321 y los chips de vídeo de Konami) emulado. **Necesitas tus propias ROM:** el repo no trae
nada del juego, y lo que sale de ellas (el código generado, las imágenes, el audio, los estados guardados) no se versiona.

## Jugar

Lo más cómodo es [`arcade`](../../arcade/README.md), que lo prepara y lo abre: `arcade xmen`. A mano:

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La carpeta
de ROM es la del set padre `xmen`, con cada clon en una subcarpeta con su nombre. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/xmen -B build/xmen -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=C:\ruta\a\roms\xmen
```

```powershell
cmake --build build/xmen
```

```powershell
.\build\xmen\xmen.exe C:\ruta\a\roms\xmen
```

Con `ARCADE_ROMS`, el build escribe el C del programa del 68000 de tu set dentro de `build/` y `xmen` lo usa. Sin esa opción, o con
otro set (`--set xmenj`), corre el intérprete, a la misma velocidad de juego. Para recompilar un clon: `-DARCADE_SET=xmenj`.

En `xmen2pu` y `xmenua` el recompilador no encuentra solo la rutina de un enemigo y la corre el intérprete, con el mismo resultado.
Para cubrirla, graba la traza de una partida en `build/xmen/trazas` (crea la carpeta) y repite los dos pasos del build:

```powershell
.\build\xmen\xmenrun.exe C:\ruta\a\roms\xmen --set xmenua --avanzar --frames 12000 --trace build\xmen\trazas\partida.trace
```

`xmen` usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en
[`frontal/README.md`](../../frontal/README.md). Los datos van a `arcade_datos/xmen/`. Juegan hasta cuatro (dos en los sets
`xmen2p*`), cada uno con su moneda y su Start; los botones son los tres de MAME, en su orden. F2 pone o quita el interruptor de
prueba de la placa, con el que se entra a su menú. La EEPROM del juego (sus ajustes) se guarda al cambiar, en
`arcade_datos/xmen/<set>.nv`. El estado guardado sirve para la misma versión del programa y el mismo set; si cambia cualquiera de
los dos, se rechaza.

No se soportan `xmen6p` y `xmen6pu` (seis jugadores en dos pantallas: la ventana común tiene cuatro jugadores y una imagen) ni
`xmenabl` (una copia pirata con otro hardware).

## Sin ventana: `xmenrun`

Corre el juego sin ventana y es lo que usan las comprobaciones contra MAME. Entre otras opciones: `--mode interp|recomp|validate`,
`--set NOMBRE`, `--frames N`, `--avanzar`, `--jugadores N`, `--png CARPETA --cada N` y `--wav ARCHIVO`. La lista completa la da
`xmenrun --ayuda`.

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta, con lo que quedó acotado, en
[`ESTADO.md`](ESTADO.md). Lo que falta: la ventana no
se ha probado fuera de Windows y la partida automática no termina el juego, así que no todos los jefes se han comparado con MAME.
