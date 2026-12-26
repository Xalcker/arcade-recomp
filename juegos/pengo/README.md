# Pengo (arcade), recompilado

El juego de arcade de Sega (set `pengo` de MAME 0.289 y su clon) con el Z80 recompilado a C y el resto de la placa
emulado. **Necesitas tus propias ROM:** el repo no trae nada del juego, y lo que sale de ellas (el código generado, las imágenes,
el audio, los estados guardados) no se versiona.

## Jugar

Lo más cómodo es [`arcade`](../../arcade/README.md), que lo prepara y lo abre: `arcade pengo`. A mano:

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La carpeta
de ROM es la del set padre `pengo`, con cada clon en una subcarpeta con su nombre. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/pengo -B build/pengo -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=C:\ruta\a\roms\pengo
```

```powershell
cmake --build build/pengo
```

```powershell
.\build\pengo\pengo.exe C:\ruta\a\roms\pengo
```

Con `ARCADE_ROMS`, el build escribe el C del programa del Z80 de tu set dentro de `build/` y `pengo` lo usa. Sin esa opción, o
con otro set (`--set`), corre el intérprete, a la misma velocidad de juego. Para recompilar un clon: `-DARCADE_SET=<clon>`.

Usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en
[`frontal/README.md`](../../frontal/README.md). Los datos van a `arcade_datos/pengo/`.

Juegan dos por turnos, como en el mueble vertical: cualquiera de los dos mandos mueve al que le toca. La palanca mueve a Pengo y el
primer botón empuja el bloque que tiene delante o, si no se puede mover, lo rompe. F2 pone o quita el interruptor de prueba, que comprueba la
RAM y las ROM. Los interruptores DIP quedan como de fábrica: todavía no están en el menú (en `pengorun`, `--dsw1` y `--dsw2`).

La placa no guarda nada al apagar: el récord se pierde, como en el arcade. El estado guardado sirve para la misma versión del
programa y el mismo set; si cambia cualquiera de los dos, se rechaza.

## Sin ventana: `pengorun`

Corre el juego sin ventana y es lo que usan las comprobaciones contra MAME. Entre otras opciones: `--mode interp|recomp|validate`,
`--frames N`, `--jugar`, `--partida ARCHIVO`, `--jugadores 2 --mesa` (el mueble de mesa, con la pantalla volteada para el jugador 2),
`--tableros` (pasa de nivel en nivel), `--png CARPETA --cada N` y `--wav ARCHIVO`. La lista completa la da `pengorun --ayuda`.

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta en [`ESTADO.md`](ESTADO.md).
