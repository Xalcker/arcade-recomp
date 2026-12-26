# El sonido de las placas de Konami con YM2151 y K053260: procedencia

El Z80 de sonido, sus dos chips y la mezcla de TMNT2, Sunset Riders y The Simpsons. Se juntó el 25 de diciembre de 2026 con lo que TMNT2 y Sunset
Riders ya compartían en `placas/konami-tmnt2` (`kt2_sonido.c`), que venía de `sunsetriders-arcade-recomp`.

| Archivo | Qué es | Origen |
|---|---|---|
| `konami_sonido.h` | Lo que define cada placa (relojes, direcciones, bancos y mezcla) y los campos que pone en su estructura | Escrito aquí |
| `konami_sonido.c` | El Z80 con su mapa, lo que se dejan las dos CPU en el K053260, la INT, el NMI, los temporizadores y la mezcla | `kt2_sonido.c` de este repo, con los números del juego como parámetros |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME. Los chips van aparte, cada uno con su licencia:
[`z80`](../z80/PROCEDENCIA.md), [`ym2151`](../ym2151/PROCEDENCIA.md), [`k053260`](../k053260/PROCEDENCIA.md) y
[`remuestreo`](../remuestreo/PROCEDENCIA.md).

## Qué cambia entre las placas

| | TMNT2 y Sunset Riders | The Simpsons |
|---|---|---|
| CPU principal | 68000 a 16 MHz | CPU Konami a 3 MHz |
| ROM del Z80 | Fija | Con bancos (`KS_BANCO_DIR`) |
| YM2151 | Los dos canales | Solo el izquierdo, por los dos lados (`KS_YM_LADO`) |

## Lo que hay que saber

- **Hasta dónde llega el Z80** cuando la CPU principal lo mira lo dicen las franjas de tiempo de MAME, medidas en MAME 0.289. Sin ellas la
  partida acaba siendo otra.
- **El NMI** lo pide el K053260 cada 64 ciclos de su reloj, y solo si el Z80 ya atendió el anterior. Si las dos cosas caen a la vez, lo
  decide el orden en que las hace MAME.
- **La suma de la mezcla es en `float`,** como en MAME. Compilada con `-march=native` cambia en 1 alguna muestra.

## Pruebas

No tiene pruebas propias: lo comprueban las de cada juego, que comparan con MAME cada escritura del Z80 a los chips y el audio muestra por
muestra (`juegos/tmnt2`, `juegos/ssriders` y `juegos/simpsons`, compuertas G2 y G5).
