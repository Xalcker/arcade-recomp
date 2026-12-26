# El 6809 como CPU principal de una placa: procedencia

Lo que hace falta alrededor de [`nucleos/m6809`](../m6809/PROCEDENCIA.md) para que lleve el juego. Son solo cabeceras: cada placa las compila con su
propio tipo (`M6809_HOST`). Hecho el 26 de diciembre de 2026.

| Archivo | Qué es | Origen |
|---|---|---|
| `m6809_correr.h` | El bucle que corre la CPU, con el intérprete y con el código recompilado, y la atención de las interrupciones | Escrito aquí, sobre [`nucleos/familia6809`](../familia6809/PROCEDENCIA.md) |
| `m6809_placa.h` | Lo que necesita el código de [`nucleos/m6809_gen`](../m6809_gen/PROCEDENCIA.md) | Escrito aquí, sobre lo mismo |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME.

Lo que pone la placa es `m6809_en_rom`, que dice en qué lugar de la ROM está lo que la CPU ve en cada dirección.

## Lo que hay que saber

- El código recompilado comprueba tras **cada instrucción** si hay algo que atender, y no al final de un bloque. Por eso una interrupción cae en
  la misma instrucción que con el intérprete.
- La línea IRQ es el nivel 1, la FIRQ, el 2, y la NMI, el 3. La NMI va por flanco: su línea la mueve la placa con `m6809_linea_nmi`, y se oye desde
  que el programa pone la pila. Al atenderla, el planificador se entera igual que con las otras dos.
- Si el programa cambia de banco, la placa pone `cpu.cambio`, y el código recompilado vuelve al despachador.
- Parada en `SYNC` o en `CWAI`, la CPU avanza de un ciclo en un ciclo hasta que llega algo.

## Pruebas

El bucle se prueba con el código generado de un programa inventado en [`nucleos/m6809_gen`](../m6809_gen/PROCEDENCIA.md).
