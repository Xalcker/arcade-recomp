# El bus del 68000 como tabla: procedencia

El mapa de memoria de una placa con 68000, escrito como una tabla (lo que en MAME es el `address_map`), y las seis funciones del
bus que pide [`nucleos/m68k`](../m68k/PROCEDENCIA.md), que salen de ella. Hecho el 24 de diciembre de 2026 para sustituir los cuatro
buses escritos a mano (CPS1, `konami-tmnt2`, Snow Bros y X-Men). Cada uno repetía sus direcciones tres veces: al leer, al
escribir y en el recompilador.

| Archivo | Qué es | Origen |
|---|---|---|
| `bus.h` | Las filas del mapa (`BUS_ROM`, `BUS_RAM`, `BUS_RAM_PTR` y `BUS_ES`) y sus reglas | Escrito aquí |
| `bus.c` | `m68k_fetch`, `m68k_rd8`, `m68k_rd16`, `m68k_wr8`, `m68k_wr16` y `m68k_peek16`, y `bus_error`, que revisa el mapa | De los cuatro buses de este repo |
| `test_bus.py`, `test_bus.c`, `pruebas/` | Las pruebas, con una placa que tiene una fila de cada clase y sin ROM | Escritos aquí |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME.

## Quién lo usa

| Quién | Dónde está su mapa |
|---|---|
| CPS1 | `placas/cps1/src/cps1_bus.c` |
| TMNT2 y Sunset Riders | `placas/konami-tmnt2/src/kt2_bus.c`; lo que hace cada chip, en `kt2_io.c` |
| Snow Bros | `juegos/snowbros/src/snowbros_bus.c` |
| X-Men | `juegos/xmen/src/xmen_bus.c` |
| El recompilador ([`nucleos/m68k_gen`](../m68k_gen/PROCEDENCIA.md)) | El de la placa: `.mapa = &m68k_mapa` |

`bus.c` se compila con el tipo de cada placa (`M68K_HOST`), como `m68k.c`, y hay un solo mapa por programa.

## Cómo funciona

- La ROM y la RAM van por páginas de 256 bytes: una suma da el byte. Las páginas guardan desplazamientos dentro de la estructura de
  la placa, no punteros: valen para cualquier placa del programa (`validate` tiene dos) y no van en el estado guardado.
- Lo demás busca su fila en la tabla: la E/S, la RAM con una función de por medio, la que no llena una página y la que está detrás
  de un puntero.
- El mapa es constante. Lo que cambia de un set a otro lo resuelven las funciones de la fila o un `BUS_RAM_PTR` (la RAM extra de
  algunos piratas de CPS1). Un banco se cambia moviendo ese puntero.

## Lo que cambió respecto a los buses de antes

Las salidas de los juegos son las mismas. CPS1, Snow Bros y X-Men corren a la misma velocidad; TMNT2 y Sunset Riders gastan más CPU,
de 1 a 2 % recompilados y de 3 a 5 % con el intérprete. Hay otros dos cambios, que no se ven en las salidas:

- Buscar una instrucción en la E/S llama a la función de lectura en todas las placas. En `konami-tmnt2` devolvía el valor vacío.
  Solo pasaría con el programa descarrilado.
- El recompilador de `konami-tmnt2` daba por buena cualquier dirección de 0x100000 a 0x6FFFFF, y ahora solo las del mapa. En
  `tmnt2` eso quita tres instrucciones falsas: una tabla de punteros en `$0432F0` que se leía como código, con un acceso a `$280088`.
  En los demás sets de todos los juegos el código generado es idéntico.
