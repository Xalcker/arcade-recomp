# El Z80 como CPU principal de una placa: procedencia

Lo que hace falta alrededor de [`nucleos/z80`](../z80/PROCEDENCIA.md) para que un Z80 lleve el juego. Va aparte porque el núcleo es
copia de retrorecomp y aquí no se toca. Son solo cabeceras: cada placa las compila con su propio tipo (`Z80_HOST`). Hecho el 25 de
diciembre de 2026.

| Archivo | Qué es | Origen |
|---|---|---|
| `z80_correr.h` | El bucle que corre la CPU, con el intérprete y con el código recompilado, y la atención de la IRQ | Escrito aquí. Hace lo que `m68k_run` y `m68k_run_hybrid` para el 68000 |
| `z80_placa.h` | Lo que necesita el código de [`nucleos/z80_gen`](../z80_gen/PROCEDENCIA.md): las macros `Z80RC_*` y el despachador | Escrito aquí, con el papel de [`m68k_placa.h`](../m68k_placa/PROCEDENCIA.md) |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME.

Lo usa el chasis (`placas/comun/src/cpu_z80.h`), y una placa no tiene que incluirlo por su cuenta. Un Z80 de sonido no lo necesita: su
placa llama a `z80_step`.

## Lo que hay que saber

- El código recompilado comprueba tras **cada instrucción** si hay una IRQ que atender, y no al final de un bloque. Por eso la IRQ cae
  en la misma instrucción que con el intérprete.
- `cyc` avanza al terminar cada instrucción. Lo que un chip necesite saber del ciclo exacto de una escritura se calcula aparte.
- `z80_int_ack` se llama con el PC de vuelta ya en la pila y la entrada contada: 13 ciclos en IM 1 y 19 en IM 2. MAME 0.289 lee ahí el
  primer código de la rutina (medido con `puckman` en IM 2 y con `puckmana` en IM 1).

## Pruebas

Se prueba con el código generado de un programa inventado en [`nucleos/z80_gen`](../z80_gen/PROCEDENCIA.md) y, con el planificador, en
`placas/comun/tests/test_planificador_z80.c` y `test_run.py` (`RunZ80`).
