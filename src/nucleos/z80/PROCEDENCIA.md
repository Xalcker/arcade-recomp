# Z80 (núcleo común): procedencia

`z80.c`, `z80.h` y `z80_ops.h` son una **copia, sin cambios**, del núcleo común del Z80 de [`Xalcker/arcade-recomp`](https://github.com/Xalcker/arcade-recomp) (`nucleos/z80/`), que a su vez es una copia sin cambios de `shared/` de [`Xalcker/retrorecomp`](https://github.com/Xalcker/retrorecomp). Es el mismo que usa Sunset Riders.

| Archivo | Origen | Blob de git |
|---|---|---|
| `z80.c` | `arcade-recomp`, `nucleos/z80/z80.c` (commit `ba9b62dbd4daddd85bd6a2e48b247e4f5e882168`) | `d972b15f1e9cdac25b6cae3409824f20f881e499` |
| `z80.h` | `arcade-recomp`, `nucleos/z80/z80.h` (el mismo commit) | `84e694b192b5a70725f90ee5cc010cc422f62b60` |
| `z80_ops.h` | `arcade-recomp`, `nucleos/z80/z80_ops.h` (el mismo commit) | `311c73f107704df547fc7b347670bed9df64eb3d` |

Los mismos tres blobs están en `shared/` de `origin/main` de retrorecomp (`5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f`, 19 de octubre de 2026). Para comprobarlo: `git hash-object --no-filters src/nucleos/z80/z80.c src/nucleos/z80/z80.h src/nucleos/z80/z80_ops.h` tiene que dar esos tres.

## Licencia

**MIT**, la de retrorecomp y de este repo (`Copyright (c) 2026 Xalcker`). Los tres archivos no llevan ningún aviso de terceros: no son código de MAME.

## Qué sustituye y cómo lo usa Simpsons

Antes Simpsons tenía su propio Z80 (`src/cpu/z80.c`, `z80_ops.h`, `z80.h`), un recompilador del programa de sonido (`tools/recomp/zrecomp.cpp`) y su despachador (`src/cpu/zruntime.c`, con modos de descubrimiento y de validación contra el intérprete). **Todo eso se quitó**: el Z80 corre solo interpretado con el núcleo común, igual que en Sunset.

- `src/machine/z80_host.h` (**no** forma parte del núcleo) define `Z80_HOST` como `Machine`, el tipo de la placa. El Z80 del arcade no tiene E/S (MAME: `z80_map` solo tiene memoria), así que no define `Z80_IO_AT`.
- El bus (`z80_read`, `z80_write`, `z80_in` y `z80_out`), el reloj y las interrupciones están en `src/machine/simpsons.c`: `z80_run` corre el Z80 al menos los ciclos T que le tocan en cada línea de vídeo, atiende el NMI del K053260 cuando el reloj alcanza `z80_nmi_at`, y baja la INT al aceptarla (la que pide la CPU principal con la lectura de `0x1FC4`, que es de las de «mantener la línea hasta que se acepte»).
- El estado guardado cambia: la firma pasa de `SIMPSST2` a `SIMPSST3`, así que los estados guardados anteriores se rechazan.

## Qué cambia en el comportamiento

Las diferencias entre el Z80 de antes y el común, medidas con las SingleStepTests (el de antes pasaba el 69,31 % y el común, el 99,81 %; donde difieren, la razón la tiene el común), y que afectan a lo que ejecuta el juego:

- `LD (IX+d),n` cuesta 19 T y no 22 (el Z80 de Simpsons lo ejecuta unas 4500 veces cada 5000 cuadros).
- `HALT` deja el PC en la instrucción siguiente (antes, en el propio `HALT`), y una interrupción desde un `HALT` apila esa.
- Los bits 3 y 5 de F (`BIT n,(HL)`, `SCF`, `CCF`…), R y el orden de las escrituras de la pila ya son los del chip.
- La NMI puede atenderse entre la entrada a una interrupción y la primera instrucción del manejador, como en el chip: antes, esa instrucción siempre corría.

## Defecto conocido, aguas arriba

El orden de las dos escrituras de `EX (SP),HL` es el contrario al del chip (1 601 000 de las 1 604 000 SingleStepTests pasan, y las 3000 que no son esas). El estado final es correcto y el programa del Z80 de Simpsons no ejecuta ese opcode. Se arregla en retrorecomp y se vuelve a copiar.

## Si cambia el núcleo común

Se vuelve a copiar a mano, se anota aquí el commit y los blobs nuevos y se corren las pruebas. Con las ROM, el volcado por cuadro, el audio y las huellas de estado de `simpsons-cli` cambian solo si cambia el comportamiento del Z80.
