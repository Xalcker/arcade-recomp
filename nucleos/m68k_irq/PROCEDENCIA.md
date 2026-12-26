# Punto de muestreo de la IRQ del 68000: procedencia

Complemento de [`nucleos/m68k`](../m68k/PROCEDENCIA.md), hecho el 22 de diciembre de 2026 para la placa CPS1: dice, por instrucción,
hasta qué ciclo tiene que estar puesta una interrupción para que el 68000 la atienda al terminarla. Va aparte porque el núcleo del
68000 es copia de retrorecomp y aquí no se toca.

## De dónde sale

| Archivo | Qué es | Origen |
|---|---|---|
| `m68000_ack.txt` | Los datos: una línea por entrada de la tabla de decodificación de MAME | Copia sin cambios de `recompiler/m68000_ack.txt` de [`Xalcker/SF2Recomp`](https://github.com/Xalcker/SF2Recomp) (mismo titular), commit `5fd496b6490eedfae5457f347fc2e32fc9363367`, blob `635b8f78bd3d7e44f561ce16f4b1412458532e88` |
| `m68k_irq_tabla.h` | Lo mismo, compacto y en C | `gen_irq_tabla.py` |
| `m68k_irq.c`, `m68k_irq.h`, `gen_irq_tabla.py`, `test_m68k_irq.py` | La búsqueda, el generador y sus pruebas | Escritos aquí (MIT) |

`m68000_ack.txt` lo generó en SF2Recomp `tools/mame_m68000_ack.py` a partir del microcódigo del 68000 de **MAME 0.289**
(`src/devices/cpu/m68000/`). Son solo números (ciclos por camino de cada instrucción): no contiene código de MAME ni de
SF2Recomp. La herramienta no se trajo (SF2Recomp es GPL-2.0); el archivo se regenera allí.

## Licencia

Los datos derivan del 68000 de MAME, **BSD-3-Clause**, `copyright-holders: Olivier Galibert`:

> Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following
> conditions are met:
>
> 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
> 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following
>    disclaimer in the documentation and/or other materials provided with the distribution.
> 3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products
>    derived from this software without specific prior written permission.
>
> THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING,
> BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
> SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
> DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
> INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
> NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

## Cómo se usa

La placa llama a `m68k_irq_punto(op, ciclos)` después de cada instrucción y atiende la IRQ pendiente solo si llegó a tiempo
([`m68k_tiempo.h`](../m68k_placa/m68k_tiempo.h), por el planificador común). Las otras dos diferencias de tiempo con MAME que se
midieron en CPS1 (la espera del reloj E al atender la IRQ y los 8 ciclos de `ADDQ.L #q,An`) van ahí, no en este complemento.

Lo usan todas las placas con 68000; TMNT2 y Sunset Riders, desde el 25 de diciembre de 2026.
