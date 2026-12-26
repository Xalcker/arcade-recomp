# La CPU Konami como CPU principal de una placa: procedencia

Lo que hace falta alrededor de [`nucleos/konami`](../konami/PROCEDENCIA.md) para que lleve el juego. Son solo cabeceras: cada placa las
compila con su propio tipo (`KONAMI_HOST`). Hecho el 25 de diciembre de 2026.

| Archivo | Qué es | Origen |
|---|---|---|
| `konami_correr.h` | El bucle que corre la CPU, con el intérprete y con el código recompilado, y la atención de la IRQ y la FIRQ | Escrito aquí, con el papel de [`z80_correr.h`](../z80_placa/PROCEDENCIA.md) |
| `konami_placa.h` | Lo que necesita el código de [`nucleos/konami_gen`](../konami_gen/PROCEDENCIA.md) | Escrito aquí, con el papel de `z80_placa.h` |

El cuerpo de los dos es el de [`nucleos/familia6809`](../familia6809/PROCEDENCIA.md), que comparten con el 6809. Todo es del mismo titular, con
licencia **MIT**. No contiene código de MAME.

Lo usa el chasis (`placas/comun/src/cpu_konami.h`), y una placa no tiene que incluirlo por su cuenta. Lo que sí pone la placa es
`konami_en_rom`, que dice en qué lugar de la ROM está lo que la CPU ve en cada dirección.

## Lo que hay que saber

- El código recompilado comprueba tras **cada instrucción** si hay algo que atender, y no al final de un bloque. Por eso una interrupción cae en
  la misma instrucción que con el intérprete.
- Para el planificador, la línea IRQ es el nivel 1 y la FIRQ, el 2. La CPU tiene una máscara para cada una: se le ponen las dos y decide
  ella.
- `cyc` avanza con cada acceso. Si algo de la placa cambia entre dos accesos de una misma instrucción, se pone `plan_placa.exacta` y el bus llama
  a `PLAN_AL_DIA` ([`planificador.h`](../../placas/comun/src/planificador.h)).

## Pruebas

El bucle se prueba con el código generado de un programa inventado en [`nucleos/konami_gen`](../konami_gen/PROCEDENCIA.md) y, con el
planificador, en `placas/comun/tests/test_planificador_konami.c`.
