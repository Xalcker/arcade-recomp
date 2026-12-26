# The Simpsons (Konami, arcade 1991), recompilado

El arcade de cuatro jugadores de Konami (set `simpsons` de MAME 0.289 y sus 8 clones) con su CPU principal, la CPU Konami, recompilada a C y el
resto de la placa emulado. **Necesitas tus propias ROM:** el repo no trae nada del juego, y lo que sale de ellas (el código generado, las
imágenes, el audio, los estados guardados) no se versiona.

Tenía su propio repo (`simpsons-arcade-recomp`) y entró al monorepo el 22 de diciembre de 2026, con su historial. El 26 se rehízo sobre el
[chasis común](../../placas/comun/README.md), con los ciclos medidos en MAME: ahora la memoria, la imagen y el audio son los de MAME.
Es solo la recompilación: los mods, la pantalla ancha y el extractor de sprites que tenía se quedaron en el repo anterior.

## Jugar

Lo más cómodo es [`arcade`](../../arcade/README.md), que lo prepara y lo abre: `arcade simpsons`. A mano:

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (ver [`frontal/README.md`](../../frontal/README.md)). La carpeta
de ROM es la del set padre `simpsons`, con cada clon en una subcarpeta con su nombre (`simpsons\simpsons2pj\`), que solo necesita los archivos que
cambian. Uno que tenga otro nombre también vale, si es el nombre que lleva en otro de los sets. Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S juegos/simpsons -B build/simpsons -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=C:\ruta\a\roms\simpsons
```

```powershell
cmake --build build/simpsons
```

```powershell
.\build\simpsons\simpsons.exe C:\ruta\a\roms\simpsons
```

Con `ARCADE_ROMS`, el build escribe el C del programa de tu set dentro de `build/` y `simpsons` lo usa. Sin esa opción, o con otro set
(`--set`), corre el intérprete, a la misma velocidad de juego. Para recompilar un clon: `-DARCADE_SET=<clon>`.

Usa la ventana común a todos los juegos: sus opciones, teclas y mandos están en
[`frontal/README.md`](../../frontal/README.md). El botón 1 ataca y el 2 salta. F2 pone o quita el interruptor de prueba del arcade.

La EEPROM (récords y ajustes) y los estados van a `arcade_datos/simpsons/`, y cada versión tiene los suyos. Un estado guardado sirve para el mismo set y la misma
versión del programa; si cambia cualquiera de los dos, se rechaza. Si jugabas con la ventana anterior, tus récords sirven (cómo traerlos, en
[`frontal/README.md`](../../frontal/README.md)), pero sus estados no.

### Los ajustes del juego

Son los que el operador pone en el modo de prueba y el arcade guarda en su EEPROM. En el menú (Esc) están en «Ajustes del juego» y se
aplican con «Guardar y reiniciar». También con `--opcion`, con el valor como sale en el menú o su posición desde 0: `--opcion dificultad=Difícil`
o `--opcion dificultad=2`.

| Ajuste | Para `--opcion` | Valores |
|---|---|---|
| Dificultad | `dificultad` | Fácil, Normal, Difícil, Muy difícil |
| Jugadores | `jugadores` | De 1 a 7 |
| Monedas | `monedas` | De 1 moneda por 1 crédito a 4 monedas por 5 |
| Inicio premium | `inicio_premium` | No, o de 1 a 5 monedas más para empezar |
| Sonido en atracción | `sonido_atraccion` | No, Sí |
| Pantalla volteada | `pantalla_volteada` | No, Sí |
| Salida de sonido | `salida_sonido` | Mono, Estéreo |
| Botón Start | `boton_start` | Sin botones, Con botones |

### Versiones

| Set de MAME | Versión | Jugadores |
|---|---|---|
| `simpsons` (padre) | Mundo, versión 1 | 4 |
| `simpsons4pe` | Mundo, versión 2 | 4 |
| `simpsons4pe2` | Mundo, versión 3 | 4 |
| `simpsons4pa` | Asia | 4 |
| `simpsons2p` | Mundo, versión 1 | 2 |
| `simpsons2p2` | Mundo, versión 2 | 2 |
| `simpsons2p3` | Mundo, versión 3 | 2 |
| `simpsons2pa` | Asia | 2 |
| `simpsons2pj` | Japón | 2 |

Se elige con `--set`, por ejemplo `--set simpsons2pj`. Los archivos de cada una, con su tamaño, CRC-32 y SHA-1, están en [`ficha.md`](ficha.md).

## Sin ventana: `simpsonsrun`

Corre el juego sin ventana y es lo que usan las comprobaciones contra MAME. Entre otras opciones: `--mode interp|recomp|validate`,
`--frames N`, `--avanzar --jugadores 4` (caminan, golpean y saltan), `--prueba` (el modo de prueba), `--png CARPETA --cada N` y `--wav ARCHIVO`. La
lista completa la da `simpsonsrun --ayuda`. Para comprobar tus ROM:

```powershell
.\build\simpsons\simpsonsrun.exe C:\ruta\a\roms\simpsons --comprobar --todos
```

## Cómo se comprobó

La ficha del hardware está en [`ficha.md`](ficha.md) y la evidencia de cada compuerta en [`ESTADO.md`](ESTADO.md).

## Licencia

MIT, la del monorepo ([LICENSE](../../LICENSE)). Cubre el código, no el juego. El YM2151, el K053260 y el remuestreo de
[`nucleos/`](../../nucleos) son BSD-3-Clause y llevan su aviso; de dónde sale cada parte está en la ficha. *The Simpsons* es © Konami y ©
20th Century Studios.
