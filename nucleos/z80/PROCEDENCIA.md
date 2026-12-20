# Z80 común: procedencia

Núcleo del Z80 (intérprete completo y semántica de cada instrucción) de arcade-recomp, hecho el 20 de diciembre de 2026. Es una **copia sin cambios**, byte a byte, del núcleo común de [`Xalcker/retrorecomp`](https://github.com/Xalcker/retrorecomp) (`shared/`), el mismo que ya usa Sunset Riders.

## De dónde sale

| Archivo | Origen | Blob de git |
|---|---|---|
| `z80.c` | `retrorecomp`, `shared/z80.c` | `d972b15f1e9cdac25b6cae3409824f20f881e499` |
| `z80.h` | `retrorecomp`, `shared/z80.h` | `84e694b192b5a70725f90ee5cc010cc422f62b60` |
| `z80_ops.h` | `retrorecomp`, `shared/z80_ops.h` | `311c73f107704df547fc7b347670bed9df64eb3d` |

- **Versión:** `origin/main` de retrorecomp en `5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f` (19 de octubre de 2026). El último commit que tocó estos tres archivos es `19df6b85b0f2a306aa0cb8bb4ef3585694370e0c` («F4.1: interrupciones, STOP y HALT sin el intérprete…», #172).
- **Cómo se trajo:** de la copia de Sunset (`src/cpu/z80/`), tras comprobar que sus tres blobs son idénticos a los de `origin/main` de retrorecomp. Se comparó también con `git show origin/main:shared/<archivo>` (idénticos).
- **Comprobarlo:** los blobs de arriba se pueden calcular sin git (`test_z80.py` lo hace) o con `git hash-object --no-filters z80.c z80.h z80_ops.h`.
- **Un cambio local es un cambio de aquí a retrorecomp:** si hay que tocar el núcleo, se toca en retrorecomp y se vuelve a copiar, se anotan aquí el commit y los blobs nuevos, y se corren las pruebas. Por eso no se modificó nada, ni siquiera un comentario.

## Licencia

**MIT**, la de retrorecomp (`Copyright (c) 2026 Xalcker`, el mismo titular y la misma licencia que arcade-recomp). Los tres archivos no llevan ningún aviso de terceros (no hay ni «MAME», ni «BSD», ni «copyright» en ellos). A diferencia del K053260 y del YM2151, no es código de MAME ni de ymfm.

## Qué es y qué no es

- **Es:** `z80.c` (reinicio, `z80_service`, `z80_step`, decodificador para el código generado), `z80.h` (el estado `Z80` y lo que pide del bus: `z80_read`, `z80_write`, `z80_in` y `z80_out`) y `z80_ops.h` (la semántica de cada instrucción, compartida por el intérprete y el código generado). Instrucciones y banderas no documentadas (X/Y, MEMPTR/WZ, Q, mitades de IX/IY, SLL), IM 0/1/2, NMI, HALT, y los ciclos T de cada instrucción.
- **Cada juego pone su `z80_host.h`**, que define `Z80_HOST` (el tipo de su placa, que reciben `z80_step` y el bus) y, si el Z80 tiene E/S, `Z80_IO_AT`. Sunset lo tiene en `src/machine/z80_host.h`; las pruebas de aquí usan `pruebas/z80_host.h`. El bus (`z80_read`, `z80_write`…) lo implementa cada juego.
- **No entra todavía** lo de retrorecomp que genera código del Z80: `z80_recomp.h`, `z80_heuristicas.h`, `z80_vista.h`, `z80_dis.c` y `z80_dis.h`, ni `z80test.c`. Es el punto abierto de la fase 3 («qué hacer con el Z80 recompilado»): Sunset corre su Z80 solo interpretado y Simpsons tiene su propio recompilador (`zrecomp.cpp`), que no se comparó con `z80_recomp.h`.

## Defecto conocido, aguas arriba

El orden de las dos escrituras de **`EX (SP),HL`** (`E3`, `DD E3` y `FD E3`) es el contrario al del chip: el núcleo escribe SP y luego SP+1, y el chip escribe primero SP+1. El estado final es correcto, y solo se nota si la pila está en memoria con efectos; ninguno de los dos juegos ejecuta ese opcode. Son las únicas 3000 pruebas que fallan de las 1 604 000 SingleStepTests. **No se arregla aquí**: se arregla en retrorecomp y se vuelve a copiar (ver `docs/INVENTARIO.md`, «SingleStepTests del Z80»).

## Quién lo usa

- **Sunset lo usa** con una copia idéntica en `src/cpu/z80/`. Para llevarla a `src/nucleos/z80/` (la ubicación que usa ya con el K053260) hay que mover los tres archivos y cambiar la ruta de `CMakeLists.txt`; no cambia ni un byte de código ni de comportamiento (`z80_host.h` se queda en `src/machine`).
- **Simpsons todavía no.** Tiene su propio Z80 («documentado más las banderas X/Y comunes»), que pasa el 69,31 % de las SingleStepTests. Pasar al núcleo común cambia, en lo que ejecuta el juego, un dato observable (los 3 T de más de `LD (IX+d),n`; con la referencia del chip, el común lleva la razón) y obliga a decidir antes qué hacer con su recompilador de Z80 (`zrecomp.cpp`, `zruntime.c` y la validación bloque a bloque), que el núcleo común no trae. No se midió cuánto cuesta correr el Z80 de Simpsons solo interpretado.

## Pruebas

```powershell
python -m unittest discover -s nucleos/z80 -p "test_*.py"
```

- **`test_z80.c`** (32 comprobaciones, sin ROM de ningún juego ni SingleStepTests): reinicio, ciclos T básicos, `LD (IX+d),n` en 19 T, banderas de `ADD`, orden de las escrituras de `PUSH`, `CALL` y `RST`, `EX (SP),HL`, interrupciones (IM 1, IM 2, INT enmascarada, el retraso de `EI` y la NMI), `HALT` con su interrupción, el registro R (los prefijos suman 2 y se mantiene el bit 7), `LDIR` y los puertos. Compila sin avisos con `-std=c99 -Wall -Wextra`. Se comprobó que detecta siete cambios deliberados del núcleo en una copia de trabajo (`LD (IX+d),n` a 22 T, `PUSH` de abajo arriba, NMI a `0067h`, IM 2 en 18 T, R sin contar el prefijo CB, R sin el bit 7 y `HALT` con la interrupción apilando una instrucción de más).
- **SingleStepTests** (`SST_Z80=<carpeta testroms/z80/v1>`, unos 35 s): las 1 604 000 pruebas de [SingleStepTests/z80](https://github.com/SingleStepTests/z80) (v1) contra el núcleo con `tools/inventario/z80_sst.py --nucleo nucleos/z80`. Resultado: **1 601 000 pasan (99,81 %)**, y las 3000 que no son las de `EX (SP),HL` por el orden de las escrituras, sin ninguna otra clase de fallo (registros, banderas X/Y, R, WZ, Q, P, EI, ciclos, escrituras y puertos, todo correcto). El test exige exactamente eso. Las pruebas no se versionan ni se bajan solas: las descarga `make testroms` de retrorecomp (el commit que fija `shared/testroms.py` es `ebe1875d…`).
- **Procedencia:** que los tres archivos son los de la tabla de arriba (por su blob), que son LF, y, con `RETRORECOMP_ROOT`, que esos blobs existen en el historial de retrorecomp.
- **Sunset** (`SUNSET_ROOT`): que su copia es idéntica a la de aquí, esté en `src/cpu/z80/` o en `src/nucleos/z80/`.
