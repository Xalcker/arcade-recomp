# El chasis de las placas con 68000

Lo que toda placa necesita alrededor de sus chips y no tiene nada de ninguna: cargar las ROM, escribir el volcado del oráculo,
guardar el estado y correr sin ventana. Hecho el 24 de diciembre de 2026 para sustituir las copias que tenían CPS1, `konami-tmnt2`,
Snow Bros y X-Men (cuatro cargadores, cuatro oráculos, cuatro estados y cinco programas `run`).

| Archivo | Qué hace | Qué pone la placa |
|---|---|---|
| `src/roms.{h,c}` | Busca los archivos de un set, comprueba tamaño, CRC-32 y SHA-1 y los coloca por regiones, como MAME | Dónde va cada región y cuánto mide |
| `tools/sets_desde_ficha.py` | Escribe la tabla de sets (`<id>_sets.c`) desde `ficha.md` | Un `regiones.py`; el juego, un `rarezas.py` si le hace falta |
| `src/oraculo.{h,c}` | El volcado por cuadro ([formato v1](../../docs/ORACULO.md)): cabecera, línea `H`, sucesos y pie | Qué regiones vuelca y qué direcciones observa |
| `src/estado_placa.{h,c}` | El estado guardado, en memoria o en un archivo | Qué memoria lo forma y qué campos no entran |
| `src/run.{h,c}` | El programa sin ventana: el `main`, las opciones, las medidas y los modos `interp`, `recomp` y `validate` | Un `const RunPlaca run_placa` |
| `comun.cmake` | `arcade_chasis` y `arcade_run` | — |

Todo es código propio con licencia **MIT**. No contiene código de MAME. Cada cabecera explica sus reglas.

## Cómo lo usa una placa nueva

`juegos/snowbros/` es el ejemplo corto. `placas/cps1/` y `placas/konami-tmnt2/` son las placas que comparten varios juegos.

1. **La tabla de sets.** Escribe `tools/regiones.py` en la placa, o en el juego si la placa es solo suya: a qué región va cada una de
   la ficha y de qué forma entran sus bytes. Lo que un set de una placa compartida carga distinto va en `juegos/<id>/tools/rarezas.py`
   (`sf2ce` es el ejemplo). Los juegos de una placa no se anotan: son los que incluyen su `.cmake`. Luego genera la tabla:

   ```powershell
   python placas/comun/tools/sets_desde_ficha.py mijuego
   ```

   Con `--comprobar` no escribe y dice si alguna tabla no está al día. La tabla se versiona y no se edita a mano.
2. **El cargador** (`<placa>_load.c`) arma sus `RomRegion` y llama a `roms_cargar`. Después hace lo que es de la placa: descifrar,
   decodificar gráficos o poner los interruptores de fábrica. Lo que un set tiene distinto va en los bits de `RomSet.opciones`; si es
   mucho, como en CPS1, en un perfil que define cada juego (`placas/cps1/src/cps1_juego.h`).
3. **El oráculo** (`<placa>_oraculo.c`) llena una `OraculoForma` y la abre. A qué cuadro pertenece lo que hace la CPU de sonido y
   cuándo se le mira la RAM lo sigue resolviendo la placa, porque depende de sus relojes.
4. **El estado** (`<placa>_estado.c`) es una función que describe la placa con `estado_tramo`, `ESTADO_APARTE`,
   `estado_del_gabinete` y `estado_anillo`. **Un puntero nuevo en la estructura de la placa se aparta aquí.**
5. **El run** (`tools/<placa>run.c`) define `run_placa`, sin `main`.
6. **CMake:**

   ```cmake
   include("${RAIZ}/nucleos/nucleos.cmake")
   include("${RAIZ}/placas/comun/comun.cmake")
   arcade_chasis(mijuego_core)                             # trae crc32, estado, png y sha1
   arcade_run(mijuegorun mijuego_core tools/mijuegorun.c)
   ```

`run.c` se compila con el tipo de cada placa (`M68K_HOST`), como `nucleos/m68k` y `nucleos/bus`. Los demás no saben qué placa los usa.

## Qué queda fuera

- **Simpsons:** su CPU es otra (052001) y conserva su cargador, su volcado y su `simpsons-cli`.
- **Los programas `<id>check`:** cada uno comprueba cosas de su placa y son cortos.
- **El formato del estado de Sunset Riders:** conserva el que ya tenía (`juegos/ssriders/src/kt2_formato.c`), para que los estados
  guardados sigan sirviendo. Lo demás usa [`nucleos/estado`](../../nucleos/estado/estado.h).

## Lo que cambió respecto a los programas de antes

Volcados, audio, capturas, RAM y estados salen idénticos byte a byte en los 131 sets. Los estados guardados con la versión anterior
cargan en la nueva. Lo que cambió a propósito está en `<id>run`:

- Todos tienen las mismas opciones comunes, y `--ayuda` las dice junto con las de su placa. Una opción que la placa no tiene se
  rechaza. `ssrun` acepta también sus nombres de antes: `--recomp` y `--diff`.
- Los errores van a la salida de errores. Si la corrida falla, el mensaje empieza con «FALLA: » y el código de salida es 1; si la
  línea de comandos está mal, el código es 2.
- `--mode recomp` con un set distinto del recompilado se rechaza en todos los juegos. `--mode validate` lo corre y dice en qué se separa
  del intérprete.
- Todos terminan con la misma línea de resumen y dicen «fotograma» donde algunos decían «cuadro».
- `--trace` usa LF también en Windows (en CPS1, TMNT2 y Sunset Riders salía con CRLF).
- En CPS1, `--medir-irq` escribe el PC en mayúsculas, como los demás, y `--estado-cargar` sin `--wav` conserva el audio pendiente.
  Antes lo descartaba.
- `ssrun` se compila también sin las ROM, con el intérprete.

## Pruebas

```powershell
python -m unittest discover -s placas/comun/tests -p "test_*.py"
```

No usan ROM. `tests/prueba/` es una placa inventada con la que se prueba el run entero (opciones, volcado, audio, capturas, estados y
los tres modos). `test_comun.py` comprueba además que las tablas estén al día con las fichas y que ninguna placa vuelva a escribir por
su cuenta lo que hace el chasis.
