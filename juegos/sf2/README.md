# Street Fighter II: The World Warrior (arcade), recompilado

El juego de arcade de Capcom (set `sf2` de MAME 0.289 y sus 35 clones, placa CPS1) con el 68000 recompilado a C y el resto de la
placa emulado. **Necesitas tus propias ROM:** el repo no trae nada del juego, y lo que sale de ellas (el código generado, las
imágenes, el audio, los estados guardados) no se versiona.

## Jugar

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La
carpeta de ROM que se le pasa al juego es la del set padre `sf2`, con cada clon en una subcarpeta con su nombre; a CMake se le
da la carpeta que contiene `sf2/`. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/sf2 -B build/sf2 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DCPS1_ROMS=C:\ruta\a\roms
```

```powershell
cmake --build build/sf2
```

```powershell
.\build\sf2\sf2.exe C:\ruta\a\roms\sf2
```

Con `CPS1_ROMS`, el build escribe el C del programa del 68000 de tu set dentro de `build/` (con `-DCPS1_SET=sf2ua`, el de un
clon) y el juego lo usa. Sin esa opción, o con otro set (`--set`), corre el intérprete, a velocidad completa. `sf2stt` no arranca
porque a MAME le faltan volcados.

## Controles

Usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en
[`frontal/README.md`](../../frontal/README.md). Los datos van a `arcade_datos/sf2/`. Son dos jugadores y seis botones:

| | Débil | Medio | Fuerte |
|---|---|---|---|
| Puñetazo (botones 1 a 3): teclado del jugador 1 / mando | Z / X | X / Y | C / RB |
| Patada (botones 4 a 6): teclado del jugador 1 / mando | Q / A | W / B | E / RT |

Con el teclado, el jugador 2 solo trae de fábrica los dos primeros botones (A y S): los otros se asignan en el menú
(**Controles**).

Se mete moneda con 5 (6 el jugador 2) y se empieza con 1 (2). El juego tarda unos segundos en hacer caso a Start después de la
moneda (en MAME pasa igual): si no entra, vuelve a pulsarlo.

F2 es el interruptor de prueba, que abre el menú de servicio del arcade. Aquí es un botón momentáneo y volver a pulsarlo no
cierra el menú: se sale reiniciando, con F3.

La placa no tiene memoria no volátil: los récords se pierden al cerrar, como en el arcade al apagarlo. El estado guardado sirve
para la misma versión del programa y el mismo set; si cambia cualquiera de los dos, se rechaza.

## Sin ventana: `sf2run`

Es lo que usan las comprobaciones contra MAME (`--pelear` juega de verdad, `--mode validate` compara el intérprete con el código
recompilado, `--trace` ayuda a que no quede nada al intérprete). Cómo se usa está en la sección de CPS1 del
[README de la raíz](../../README.md) y al principio de [`placas/cps1/tools/cps1run.c`](../../placas/cps1/tools/cps1run.c).
`sf2check RUTA/roms/sf2 --todos` comprueba tus ROM.

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta, con lo que quedó acotado, en
[`ESTADO.md`](ESTADO.md). Lo más visible que falta: todavía no hay launcher (`arcade`, ver el
[estándar](../../docs/ESTANDAR.md)) y la ventana se probó con guiones en Windows, no jugando a mano ni en macOS.
