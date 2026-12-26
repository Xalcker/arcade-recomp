# El Z80 en una placa: procedencia

Lo que hace falta alrededor de [`nucleos/z80`](../z80/PROCEDENCIA.md) para que un Z80 lleve el juego, o para que se espere con otras CPU. Va aparte porque el núcleo es
copia de retrorecomp y aquí no se toca. Son solo cabeceras: cada placa las compila con su propio tipo (`Z80_HOST`). Hecho el 25 de
diciembre de 2026.

| Archivo | Qué es | Origen |
|---|---|---|
| `z80_correr.h` | El bucle que corre la CPU, con el intérprete y con el código recompilado, y la atención de la IRQ | Escrito aquí. Hace lo que `m68k_run` y `m68k_run_hybrid` para el 68000 |
| `z80_placa.h` | Lo que necesita el código de [`nucleos/z80_gen`](../z80_gen/PROCEDENCIA.md): las macros `Z80RC_*` y el despachador | Escrito aquí, con el papel de [`m68k_placa.h`](../m68k_placa/PROCEDENCIA.md) |
| `z80_escritura.h` | En qué ciclo de la instrucción cae cada escritura en memoria y su primera lectura de un dato | Escrito aquí |
| `z80_tramos.h` | Un Z80 que corre por tramos como el de MAME y se queda a media instrucción, para las placas con varias CPU que se esperan ([`reparto.h`](../../placas/comun/src/reparto.h)), y el ciclo de todos sus accesos a memoria | Escrito aquí el 26 de diciembre de 2026 |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME.

Lo usa el chasis (`placas/comun/src/cpu_z80.h`), y una placa no tiene que incluirlo por su cuenta. Un Z80 de sonido que solo recibe órdenes no
lo necesita: su placa llama a `z80_step`. `z80_tramos.h` es para uno que no es la CPU principal y del que otra depende: lo usan los dos de
Double Dragon II.

## Lo que hay que saber

- El código recompilado comprueba tras **cada instrucción** si hay una IRQ que atender, y no al final de un bloque. Por eso la IRQ cae
  en la misma instrucción que con el intérprete.
- `cyc` avanza al terminar cada instrucción. Si un chip necesita el ciclo exacto de una escritura, se le suma el de `z80_escritura.h`, que
  sale del código de la instrucción. Va en el orden del chip; `nucleos/z80` hace al revés las dos escrituras de `EX (SP),HL`.
- `z80_int_ack` se llama con el PC de vuelta ya en la pila y la entrada contada: 13 ciclos en IM 1 y 19 en IM 2. MAME 0.289 lee ahí el
  primer código de la rutina (medido con `puckman` en IM 2 y con `puckmana` en IM 1).

## Pruebas

`test_z80_escritura.py` y `test_z80_tramos.py` comparan el ciclo de cada acceso con la actividad del bus de las SingleStepTests, en sus 1604
códigos (`SST_Z80`). La segunda compara también la dirección y el valor, y corre además un programa inventado de una vez y en tramos al azar, y los accesos caen en los mismos ciclos:

```powershell
python -m unittest discover -s nucleos/z80_placa -p "test_*.py"
```

Se prueba con el código generado de un programa inventado en [`nucleos/z80_gen`](../z80_gen/PROCEDENCIA.md) y, con el planificador, en
`placas/comun/tests/test_planificador_z80.c` y `test_run.py` (`RunZ80`).
