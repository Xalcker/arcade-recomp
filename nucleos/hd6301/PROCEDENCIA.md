# El HD6301: procedencia

La CPU del Hitachi HD6301 y sus parientes (HD6303, HD63701), un Motorola 6801 con seis instrucciones más y otros ciclos. Es la segunda CPU de Double
Dragon, un HD63701Y0. Hecho el 26 de diciembre de 2026.

| Archivo | Qué es | Origen |
|---|---|---|
| `hd6301.c`, `hd6301.h` | El intérprete, con los ciclos de cada código | Escritos aquí |
| `test_hd6301.py`, `pruebas/` | Las pruebas, con un programa inventado y sin ROM | Escritos aquí |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME: se leyó como referencia de los ciclos y del orden de los accesos.
Lo que se buscó con licencia MIT antes de escribirlo está en la [ficha de Double Dragon](../../juegos/ddragon/ficha.md).

## Cómo se usa

La placa pone un `hd6301_host.h` con el nombre de una estructura y el de su cabecera, y define `hd6301_leer` y `hd6301_escribir`. Los puertos son
direcciones del bus: `0017`, por ejemplo, es el dato del puerto 6 en un HD6301Y0.

`cyc` avanza al terminar cada instrucción, así que todos sus accesos llevan la hora a la que empieza. En el chip de verdad cada uno cae en su
ciclo; MAME los hace así, y así se compara. MAME mira las interrupciones al empezar cada tramo, y no tras cada instrucción: quien la corra igual
que MAME llama a `hd6301_atender` una vez por tramo y luego a `hd6301_paso` hasta terminarlo.

## Medido en MAME 0.289

`pruebas/programa_hd6301.py` arma un programa que recorre cada instrucción con cada modo, con registros y banderas al azar, y los códigos que no
existen; `pruebas/programa_hd6301.lua` lo pone en lugar del programa del juego y anota cada acceso a la RAM con su ciclo. Son 2446 fichas y 62 009
accesos, con el mismo dato, en el mismo orden y en el mismo ciclo que aquí.

## Lo que no hace

- **Los temporizadores, el puerto serie y los registros internos del chip.** Double Dragon solo usa el puerto 6, que pone la placa. Un juego que
  los use tiene que agregarlos aquí.
- **`WAI` y `SLP`** están escritas según el manual, pero no se compararon con MAME, porque ese programa no puede esperar a una interrupción.
- **`12` y `13`** cuentan como códigos que no existen, como dice el manual. MAME les da otro efecto.

## Pruebas

```powershell
python -m unittest discover -s nucleos/hd6301 -p "test_*.py"
```

Sin MAME se compara con la huella SHA-256 de lo que anotó. Con `MAME_EXE` y `DDRAGON_ROMS`, también con el propio MAME.
