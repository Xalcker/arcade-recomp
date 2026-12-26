# El 6809: procedencia

El Motorola MC6809 y, en modo emulación, el Hitachi HD6309, que entonces es un 6809 con los mismos ciclos. Double Dragon lleva los dos: el HD6309E
como CPU principal y el MC6809 en el sonido. Hecho el 26 de diciembre de 2026.

| Archivo | Qué es | Origen |
|---|---|---|
| `m6809_tabla.h` | Una fila por código de operación: nombre, modo, a dónde sigue y lo que hace, en C | Escrito aquí |
| `m6809_ops.h` | La dirección efectiva, las pilas, `EXG` y `TFR`, y las interrupciones por programa, con sus ciclos | Escrito aquí |
| `m6809.c`, `m6809.h` | El decodificador y el intérprete, que compila la tabla | Escritos aquí |
| [`../familia6809/`](../familia6809/PROCEDENCIA.md) | Los accesos, las banderas y la aritmética, que comparte con la CPU Konami | Escrito aquí |
| `test_m6809.py`, `pruebas/` | Las pruebas, con programas inventados y sin ROM | Escritos aquí |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME: se leyó como referencia de los ciclos y del orden de los accesos.
Lo que se buscó con licencia MIT antes de escribirlo, y por qué no bastó, está en la [ficha de Double Dragon](../../juegos/ddragon/ficha.md).

## Cómo se usa

La placa pone un `m6809_host.h` con el nombre de su estructura y el de su cabecera, y define `m6809_leer`, `m6809_escribir` y `m6809_ver` (leer sin
tocar nada). Si la CPU es un HD6309, define ahí también `M6809_ES_6309`. La forma de correrla y lo que pide el código recompilado están en
[`nucleos/m6809_placa`](../m6809_placa/PROCEDENCIA.md); el recompilador, en [`nucleos/m6809_gen`](../m6809_gen/PROCEDENCIA.md).

El intérprete y el código recompilado salen de la **misma fila** de `m6809_tabla.h`: uno la compila y el otro copia su texto.

## Los ciclos

Cada acceso a la memoria es un ciclo, y `cyc` avanza dentro de la instrucción: cuando la CPU llama al bus, `cyc` es la hora que da MAME.
Medido en MAME 0.289, en las dos CPU de Double Dragon:

- **Cada instrucción con cada modo.** `pruebas/programa_m6809.py` arma programas que las recorren con registros y banderas al azar;
  `pruebas/programa_m6809.lua` los pone en lugar del programa del juego y anota cada acceso a la RAM con su ciclo. Los de aquí son los mismos, en
  el mismo orden y en el mismo ciclo: 7284 fichas en la CPU principal y 7296 en la de sonido.
- **El reset:** la primera instrucción se lee en el ciclo 5.
- **Las interrupciones:** la FIRQ (en la principal) y la IRQ (en la de sonido), entre dos instrucciones, desde `SYNC` y desde `CWAI`.

## En qué difieren las dos

| Qué | MC6809 | HD6309 en modo emulación |
|---|---|---|
| Al terminar de sacar de la pila (`PULS`, `PULU`, `RTS`, `RTI`) | Lee una vez más | Deja pasar ese ciclo sin leer |
| `EXG` y `TFR` entre un registro de 8 bits y otro de 16 | Rellena con `FF` | Repite el byte |
| `10 20` | Es otra `LBRA` | No existe |

## Lo que no hace

- **El modo nativo del HD6309, sus registros (`E`, `F`, `V`, `MD`) y sus instrucciones.** Si un programa pasa por una, o por un código que ninguna
  de las dos tiene, `cpu.ilegal` se queda en 1 y `cpu.ilegal_pc` dice dónde fue la primera.
- **Los códigos sin documentar del MC6809:** cuentan como ilegales.

## Pruebas

```powershell
python -m unittest discover -s nucleos/m6809 -p "test_*.py"
```

Sin MAME se compara con la huella SHA-256 de lo que anotó. Con `MAME_EXE` y `DDRAGON_ROMS`, también con el propio MAME.
