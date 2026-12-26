# Lo común de los recompiladores: procedencia

`gen.h` es lo que comparten [`nucleos/m68k_gen`](../m68k_gen/PROCEDENCIA.md), [`nucleos/z80_gen`](../z80_gen/PROCEDENCIA.md) y
[`nucleos/konami_gen`](../konami_gen/PROCEDENCIA.md): la línea de
comandos, la lectura de las trazas y la escritura de los archivos, incluido cuántos son (`GEN_ARCHIVOS`, que también lee
`nucleos/nucleos.cmake`). Se sacó de `m68k_gen.c` el 25 de diciembre de 2026, al escribir el del Z80.

Es de este repo, con licencia **MIT**, y no contiene código de MAME. Lo prueban las pruebas de los tres generadores.
