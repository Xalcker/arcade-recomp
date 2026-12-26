# El 68000 en una placa: procedencia

Lo que cada placa con 68000 tenía escrito por su cuenta alrededor de [`nucleos/m68k`](../m68k/PROCEDENCIA.md), hecho el 24 de
diciembre de 2026 al juntar las tres copias que había (CPS1, `konami-tmnt2` y Snow Bros); la de X-Men se quitó después. Va aparte
porque el núcleo del 68000 es copia de retrorecomp y aquí no se toca. Son solo cabeceras: cada placa las compila con su propio
tipo (`M68K_HOST`), sin punteros a función en cada instrucción.

| Archivo | Qué es | Origen |
|---|---|---|
| `m68k_vectores.h` | Los nombres de los vectores (`VEC_*`) que el núcleo pide a la placa | Los mismos de `gen.h` de GENRecomp ([retrorecomp](https://github.com/Xalcker/retrorecomp)) |
| `m68k_tiempo.h` | Los tiempos de MAME que el núcleo no tiene: el reloj E al atender una IRQ, el punto en que se decide (con [`nucleos/m68k_irq`](../m68k_irq/PROCEDENCIA.md)) y los 8 ciclos de `ADDQ.L #q,An` | De `placas/cps1/src/cps1_placa.c` y `cps1_bus.c` de este repo, medidos contra MAME 0.289; lo del reloj E ya estaba medido en [SF2Recomp](https://github.com/Xalcker/SF2Recomp) (`docs/DECISIONES.md`, D65) |
| `m68k_placa.h` | Lo que necesita el código de [`nucleos/m68k_gen`](../m68k_gen/PROCEDENCIA.md): `AFTER`, `LEAVE` y el despachador | De `placas/cps1/src/cps1_recomp.h` y `.c` y sus dos copias, que salen de `recomp.h` de GENRecomp |
| `test_m68k_placa.py`, `test_m68k_placa.c`, `pruebas/` | Las pruebas, con una placa mínima y sin ROM | Escritos aquí |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME: lo que se tomó de él son mediciones.

## Quién usa qué

| Placa | `m68k_vectores.h` | `m68k_placa.h` | `m68k_tiempo.h` |
|---|---|---|---|
| CPS1 (`placas/cps1`) | sí | sí | sí |
| Snow Bros (`juegos/snowbros`) | sí | sí | sí |
| X-Men (`juegos/xmen`) | sí | sí | sí |
| `placas/konami-tmnt2` (TMNT2 y Sunset Riders) | sí | sí | no: cumple sus compuertas sin esos tiempos, y ponérselos cambiaría su evidencia |

Los campos que pide (`ins_ini`, `ins_op`, `irq_hasta` y `met_c0`) se quedan en la estructura de cada placa, donde ya estaban: el
estado guardado es esa estructura tal cual, y moverlos dejaría sin valor las partidas guardadas.

## Lo que no resuelve

Una placa con dos 68000 iguales sigue sin caber: `nucleos/m68k` y el código generado usan siempre `g->cpu`. Cómo hacerlo sin cambiar
retrorecomp está medido y descrito en [«Dos CPU iguales»](../../placas/comun/README.md#dos-cpu-iguales).
