# 68000 (núcleo común): procedencia

Los siete archivos de esta carpeta son una **copia, sin cambios**, del núcleo común del 68000 de [`Xalcker/arcade-recomp`](https://github.com/Xalcker/arcade-recomp) (`nucleos/m68k/`), que a su vez es una copia de `shared/` de [`Xalcker/retrorecomp`](https://github.com/Xalcker/retrorecomp) con **un parche anotado** (ver abajo). Hasta el 20 de diciembre de 2026 estaban en `src/cpu/m68k/`, con los mismos bytes: este repo solo los movió.

| Archivo | Origen | Blob en retrorecomp | Blob aquí (y en arcade-recomp) |
|---|---|---|---|
| `m68k.c` | `arcade-recomp`, `nucleos/m68k/m68k.c` (commit `925595cf5a5c1536accbd64cc989d422c4ea744e`) | `6291294d3fa90c09332467f60b95c465ab62ee93` | `6291294d3fa90c09332467f60b95c465ab62ee93` |
| `m68k.h` | `arcade-recomp`, `nucleos/m68k/m68k.h` (el mismo commit) | `663da50f0e784a8ec577a3a674b00213be18cf53` | `663da50f0e784a8ec577a3a674b00213be18cf53` |
| `m68k_ops.h` | `arcade-recomp`, `nucleos/m68k/m68k_ops.h` (el mismo commit), **con el parche** | `7cf2ae25c108930c53d78361ac3533565edff5e1` | `0de98c619db78016d3dbf31eede6d28ebe12736d` |
| `m68k_dis.c` | `arcade-recomp`, `nucleos/m68k/m68k_dis.c` (el mismo commit) | `133ef7b008f7b5214649d51a35e8b5147b87096c` | `133ef7b008f7b5214649d51a35e8b5147b87096c` |
| `m68k_dis.h` | `arcade-recomp`, `nucleos/m68k/m68k_dis.h` (el mismo commit) | `ef4a131c381673b28ea7c601157f0afc5a35ac84` | `ef4a131c381673b28ea7c601157f0afc5a35ac84` |
| `m68k_recomp.h` | `arcade-recomp`, `nucleos/m68k/m68k_recomp.h` (el mismo commit) | `b4922fb36e29301abfdf9f36acce0002a656cbd8` | `b4922fb36e29301abfdf9f36acce0002a656cbd8` |
| `metrica.h` | `arcade-recomp`, `nucleos/m68k/metrica.h` (el mismo commit) | `f4f9bc750d310ce1a429ba1d439f27262a5b1d3c` | `f4f9bc750d310ce1a429ba1d439f27262a5b1d3c` |

Los blobs de la columna «en retrorecomp» están en `shared/` de `origin/main` de retrorecomp (`5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f`, 19 de octubre de 2026). Para comprobar la columna «aquí»: `git hash-object --no-filters src/nucleos/m68k/*` (los siete archivos de C y de cabecera) tiene que dar esos siete blobs.

## El parche

`m68k_ops.h` tiene siete líneas más que la de retrorecomp (1115 contra 1108): un guardia que deja pasar un `M68K_INL` ya definido. El código que genera `ssrecomp` lo define como `static inline`, sin `always_inline`, porque con unas 400 instrucciones por función clang se queda sin memoria. Sin definirlo de fuera, el archivo es el mismo de retrorecomp. Las líneas son la 24-26 y la 32-35; si se quitan, el blob es el de retrorecomp. El detalle está en `PROCEDENCIA.md` de arcade-recomp, que además lo comprueba con una prueba.

## Licencia

**MIT**, la de retrorecomp y de este repo (`Copyright (c) 2026 Xalcker`). Los archivos no llevan ningún aviso de terceros: no son código de MAME ni de Musashi.

## Cómo lo usa Sunset

- `m68k_host.h` (en `src/machine`, **no** forma parte del núcleo) define `M68K_HOST` como el tipo de la placa, `Ss`, `M68K_HOST_HEADER` como `ss.h`, `M68K_PC_EN_ROM` (la ROM del programa, 0x000000-0x0BFFFF) y `M68K_TRACE` (la traza de código del intérprete). `ss.h` define el estado de la placa (`cpu`, `cyc`, `jb`, `exc_count` y `trace`), los tipos cortos, los vectores `VEC_*` y `m68k_idle`.
- El bus (`m68k_fetch`, `m68k_rd8`, `m68k_rd16`, `m68k_wr8`, `m68k_wr16`, `m68k_peek16`, `m68k_reset_line` y `m68k_int_ack`) está en `ss_bus.c`; cada acceso suma 4 ciclos.
- El intérprete (`m68k.c`) y el desensamblador (`m68k_dis.c`) están en la biblioteca `ss_core`. `ssrecomp` incluye `m68k_recomp.h`, y el código que genera usa las funciones `k_*` de `m68k_ops.h` con `M68K_INL` definido sin `always_inline`.
- `tests/cpu/m68ktest.c`, `json.h` y `console.h` (el arnés de las SingleStepTests) son los mismos de `nucleos/m68k/pruebas/` de arcade-recomp.

## Si cambia el núcleo común

Se vuelve a copiar a mano, se anota aquí el commit y los blobs nuevos y se corren las pruebas (`ctest`). Con las ROM, el volcado por cuadro y el audio de `ssrun` tienen que seguir iguales, y `recomp_diff` también.
