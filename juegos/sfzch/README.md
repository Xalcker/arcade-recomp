# Street Fighter Alpha / Zero (CPS Changer), recompilado

La versión de Capcom para la consola CPS Changer (set `sfzch` de MAME 0.289 y sus clones `sfach` y `sfzbch`, placa CPS1) con el
68000 recompilado a C y el resto de la placa emulado. **Necesitas tus propias ROM:** el repo no trae nada del juego, y lo que
sale de ellas (el código generado, las imágenes, el audio, los estados guardados) no se versiona.

## Jugar

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La
carpeta de ROM que se le pasa al juego es la del set padre `sfzch`, con cada clon en una subcarpeta con su nombre; a CMake se le
da la carpeta que contiene `sfzch/`. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/sfzch -B build/sfzch -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DCPS1_ROMS=C:\ruta\a\roms
```

```powershell
cmake --build build/sfzch
```

```powershell
.\build\sfzch\sfzch.exe C:\ruta\a\roms\sfzch
```

Con `CPS1_ROMS`, el build escribe el C del programa del 68000 de tu set dentro de `build/` (con `-DCPS1_SET=sfach`, el de un
clon) y el juego lo usa. Sin esa opción, o con otro set (`--set`), corre el intérprete, a velocidad completa.

## Controles

Usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en
[`frontal/README.md`](../../frontal/README.md). Los datos van a `arcade_datos/sfzch/`. Son dos jugadores y seis botones:

| | Débil | Medio | Fuerte |
|---|---|---|---|
| Puñetazo (botones 1 a 3): teclado del jugador 1 / mando | Z / X | X / Y | C / RB |
| Patada (botones 4 a 6): teclado del jugador 1 / mando | Q / A | W / B | E / RT |

Con el teclado, el jugador 2 solo trae de fábrica los dos primeros botones (A y S): los otros se asignan en el menú
(**Controles**).

Es una consola, así que **no hay monedas**: se juega con Start (1 o 2). Durante una pelea, Start pone pausa. La tecla de moneda
(5 o 6, Back en el mando) es el botón Select de la consola. Tampoco hay interruptor de prueba: F2 no hace nada.

La placa no tiene memoria no volátil: los récords se pierden al cerrar. El estado guardado sirve para la misma versión del
programa y el mismo set; si cambia cualquiera de los dos, se rechaza.

## Sin ventana: `sfzchrun`

Es lo que usan las comprobaciones contra MAME (`--pelear` juega de verdad, `--mode validate` compara el intérprete con el código
recompilado, `--trace` ayuda a que no quede nada al intérprete). Cómo se usa está en la sección de CPS1 del
[README de la raíz](../../README.md) y al principio de [`placas/cps1/tools/cps1run.c`](../../placas/cps1/tools/cps1run.c).
`sfzchcheck RUTA/roms/sfzch --todos` comprueba tus ROM.

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta, con lo que quedó acotado, en
[`ESTADO.md`](ESTADO.md). Lo más visible que falta: todavía no hay launcher (`arcade`, ver el
[estándar](../../docs/ESTANDAR.md)) y la ventana se probó con guiones en Windows, no jugando a mano ni en macOS.
