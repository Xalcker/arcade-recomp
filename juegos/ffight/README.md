# Final Fight (arcade), recompilado

El juego de arcade de Capcom (set `ffight` de MAME 0.289 y sus 12 clones, placa CPS1) con el 68000 recompilado a C y el resto de
la placa emulado. **Necesitas tus propias ROM:** el repo no trae nada del juego, y lo que sale de ellas (el código generado, las
imágenes, el audio, los estados guardados) no se versiona.

## Jugar

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La
carpeta de ROM que se le pasa al juego es la del set padre `ffight`, con cada clon en una subcarpeta con su nombre; a CMake se le
da la carpeta que contiene `ffight/`. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/ffight -B build/ffight -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DCPS1_ROMS=C:\ruta\a\roms
```

```powershell
cmake --build build/ffight
```

```powershell
.\build\ffight\ffight.exe C:\ruta\a\roms\ffight
```

Con `CPS1_ROMS`, el build escribe el C del programa del 68000 de tu set dentro de `build/` (con `-DCPS1_SET=ffightj`, el de un
clon) y el juego lo usa. Sin esa opción, o con otro set (`--set`), corre el intérprete, a velocidad completa.

Usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en
[`frontal/README.md`](../../frontal/README.md). Los datos van a `arcade_datos/ffight/`. Son tres botones por jugador (el juego usa
el 1 para pegar y el 2 para saltar) y dos jugadores. F2 es el interruptor de prueba, que abre el menú de servicio del arcade.

La placa no tiene memoria no volátil: los récords se pierden al cerrar, como en el arcade al apagarlo. El estado guardado sirve
para la misma versión del programa y el mismo set; si cambia cualquiera de los dos, se rechaza.

## Sin ventana: `ffightrun`

Es lo que usan las comprobaciones contra MAME. Entre otras opciones: `--set S`, `--mode interp|recomp|validate`, `--frames N`,
`--avanzar [--jugadores N]` (juega de verdad: camina, pega y pasa el primer nivel), `--png CARPETA --cada N`, `--wav ARCHIVO`,
`--anotar-ram FF80C1` (avisa del cambio de nivel), `--estado-guardar ARCHIVO` y `--estado-cargar ARCHIVO`. La lista completa está
al principio de [`placas/cps1/tools/cps1run.c`](../../placas/cps1/tools/cps1run.c). `ffightcheck RUTA/roms/ffight --todos`
comprueba tus ROM.

### Que no quede nada al intérprete

El análisis del recompilador no ve todo el programa por sí solo: en una partida quedan instrucciones que ejecuta el intérprete
(mismo resultado, solo más lentas). Para cubrirlas, graba la traza de una partida y vuelve a generar:

```powershell
New-Item -ItemType Directory -Force build\ffight\trazas
```

```powershell
.\build\ffight\ffightrun.exe C:\ruta\a\roms\ffight --avanzar --frames 30000 --trace build\ffight\trazas\partida.trace
```

```powershell
cmake -S juegos/ffight -B build/ffight
```

```powershell
cmake --build build/ffight
```

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta, con lo que quedó acotado, en
[`ESTADO.md`](ESTADO.md). Lo más visible que falta: todavía no hay launcher (`arcade`, ver el
[estándar](../../docs/ESTANDAR.md)), la ventana no se ha probado en macOS y la partida comparada con MAME llega hasta el principio
del nivel 2.
