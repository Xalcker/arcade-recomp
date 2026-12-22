# Z80 (núcleo común): procedencia

`z80.c`, `z80.h` y `z80_ops.h` son una **copia, sin cambios**, del núcleo común del Z80 de [`Xalcker/arcade-recomp`](https://github.com/Xalcker/arcade-recomp) (`nucleos/z80/`), que a su vez es una copia sin cambios de `shared/` de [`Xalcker/retrorecomp`](https://github.com/Xalcker/retrorecomp). Hasta el 20 de diciembre de 2026 estaban en `src/cpu/z80/`, con los mismos bytes: este repo solo los movió.

| Archivo | Origen | Blob de git |
|---|---|---|
| `z80.c` | `arcade-recomp`, `nucleos/z80/z80.c` (commit `ba9b62dbd4daddd85bd6a2e48b247e4f5e882168`) | `d972b15f1e9cdac25b6cae3409824f20f881e499` |
| `z80.h` | `arcade-recomp`, `nucleos/z80/z80.h` (el mismo commit) | `84e694b192b5a70725f90ee5cc010cc422f62b60` |
| `z80_ops.h` | `arcade-recomp`, `nucleos/z80/z80_ops.h` (el mismo commit) | `311c73f107704df547fc7b347670bed9df64eb3d` |

Los mismos tres blobs están en `shared/` de `origin/main` de retrorecomp (`5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f`, 19 de octubre de 2026). Para comprobarlo: `git hash-object --no-filters src/nucleos/z80/z80.c src/nucleos/z80/z80.h src/nucleos/z80/z80_ops.h` tiene que dar esos tres.

## Licencia

**MIT**, la de retrorecomp y de este repo (`Copyright (c) 2026 Xalcker`). Los tres archivos no llevan ningún aviso de terceros: no son código de MAME.

## Cómo lo usa Sunset

- `z80_host.h` (en `src/machine`, **no** forma parte del núcleo) define `Z80_HOST` como el tipo de la placa, `Ss`. El Z80 de ssriders no tiene E/S (MAME: `ssriders_audio_map` solo tiene memoria), así que no define `Z80_IO_AT`.
- El bus (`z80_read`, `z80_write`, `z80_in` y `z80_out`) y el reparto de tiempo del Z80 con el 68000 están en `ss_sonido.c`.
- Solo se usa el intérprete (`z80_step`); el código de retrorecomp que genera código del Z80 no está aquí.

## Defecto conocido, aguas arriba

El orden de las dos escrituras de `EX (SP),HL` es el contrario al del chip (1 601 000 de las 1 604 000 SingleStepTests pasan, y las 3000 que no son esas). El estado final es correcto y el programa del Z80 de ssriders no ejecuta ese opcode. Se arregla en retrorecomp y se vuelve a copiar.

## Si cambia el núcleo común

Se vuelve a copiar a mano, se anota aquí el commit y los blobs nuevos y se corren las pruebas (`ctest`). Con las ROM, el volcado por cuadro y el audio de `ssrun` tienen que seguir iguales.
