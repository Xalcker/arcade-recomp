# El bus del Z80 como tabla: procedencia

El mapa de memoria y el de puertos de un Z80 escritos como tablas (en MAME, sus dos `address_map`), y las funciones del bus que pide
[`nucleos/z80`](../z80/PROCEDENCIA.md), que salen de ellas. Es [`nucleos/bus`](../bus/PROCEDENCIA.md) para una CPU de 8 bits. Hecho
el 25 de diciembre de 2026 para el primer juego con Z80 como CPU principal (`juegos/puckman`).

| Archivo | Qué es | Origen |
|---|---|---|
| `bus_z80.h` | Las filas del mapa (`BUS_Z80_ROM`, `BUS_Z80_RAM` y `BUS_Z80_ES`) y sus reglas | Escrito aquí, con la forma de `nucleos/bus/bus.h` |
| `bus_z80.c` | `z80_read`, `z80_write`, `z80_fetch`, `z80_in` y `z80_out`, y `bus_z80_error`, que revisa el mapa | Escrito aquí |
| `test_bus_z80.py`, `test_bus_z80.c`, `pruebas/` | Las pruebas, con una placa que tiene una fila de cada clase y sin ROM | Escritos aquí |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME.

## Qué tiene distinto del bus del 68000

- El dato es de un byte: no hay palabras ni carriles.
- Una fila puede llevar un **espejo**, los bits de la dirección que su circuito no mira. En estas placas casi todo se repite.
- Hay dos mapas, `z80_mapa` y `z80_puertos`, con el mismo formato.

Las páginas de 256 bytes, los desplazamientos en vez de punteros y el mapa constante son iguales.

Los Z80 de sonido de los demás juegos siguen con su bus propio, escrito en su archivo de sonido: son cortos y esto no los cambia.

## Pruebas

```powershell
python -m unittest discover -s nucleos/bus_z80
```
