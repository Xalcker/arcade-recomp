# La CPU Konami: procedencia

La CPU principal de muchas placas de Konami de 1987 a 1991 (052001, 052526 y 053248; `konami_cpu` en MAME): la del 6809 con otros códigos de
operación, seis líneas de banco y movimientos de bloques. La usa [The Simpsons](../../juegos/simpsons/README.md). Hecha el 25 de diciembre
de 2026; reemplaza a la que traía `simpsons-arcade-recomp`, que contaba los ciclos por instrucción.

| Archivo | Qué es | Origen |
|---|---|---|
| `konami_tabla.h` | Una fila por código de operación: nombre, modo, a dónde sigue y lo que hace, en C | Escrito aquí |
| `konami_ops.h` | La dirección efectiva, los desplazamientos, los bloques y la entrada a una interrupción, con sus ciclos | Escrito aquí |
| [`../familia6809/`](../familia6809/PROCEDENCIA.md) | Los accesos, las banderas, la aritmética y las pilas, que comparte con el [6809](../m6809/PROCEDENCIA.md) | Escrito aquí |
| `konami.c`, `konami.h` | El decodificador y el intérprete, que compila la tabla | Escritos aquí |
| `test_konami.py`, `pruebas/` | Las pruebas, con programas inventados y sin ROM | Escritos aquí |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME.

Antes de escribirla se buscó un núcleo con licencia MIT que se pudiera usar, y no lo hay: el de
[MAME](https://git.redump.net/mame/tree/src/devices/cpu/m6809/konami.cpp) es BSD-3-Clause y está escrito para su marco, y
[`vs-sr-dev/pc-mikie`](https://github.com/vs-sr-dev/pc-mikie) (MIT) es del MC6809 normal, que tiene otros códigos y otros ciclos.

## Cómo se usa

La placa pone un `konami_host.h` con el nombre de su estructura y el de su cabecera, y define `konami_leer`, `konami_escribir`,
`konami_ver` (leer sin tocar nada) y `konami_lineas` (las de banco). La forma de correrla y lo que pide el código recompilado están en
[`nucleos/konami_placa`](../konami_placa/PROCEDENCIA.md); el recompilador, en [`nucleos/konami_gen`](../konami_gen/PROCEDENCIA.md).

El intérprete y el código recompilado salen de la **misma fila** de `konami_tabla.h`: uno la compila y el otro copia su texto.

## Los ciclos

Cada acceso a la memoria es un ciclo, y `cyc` avanza dentro de la instrucción: cuando la CPU llama al bus, `cyc` es la hora que da MAME.
Medido en MAME 0.289, en la placa de The Simpsons:

- **Cada instrucción con cada modo.** `pruebas/programa_konami.py` arma un programa que las recorre con registros y banderas al azar;
  `pruebas/programa_konami.lua` lo pone en lugar del programa del juego y anota cada acceso a la RAM con su ciclo. Los de aquí son los mismos, en
  el mismo orden y en el mismo ciclo, con tres semillas.
- **El reset:** la primera instrucción se lee en el ciclo 5.
- **Una interrupción:** 7 ciclos más lo que apila, 12 bytes la IRQ y 3 la FIRQ.
- **Los bloques** (`BMOVE`, `BSET`, `BSETW`) hacen un elemento cada vez y la placa se pone al día en medio. Las IRQ esperan a que acaben.

## Lo que no se ha comparado con MAME

- **Los códigos y las formas del modo indexado que no existen:** ningún programa conocido los usa. Aquí, el código no hace nada y la forma da la
  dirección 0.
- **La NMI:** está escrita, pero The Simpsons no la conecta.

## Pruebas

```powershell
python -m unittest discover -s nucleos/konami -p "test_*.py"
```

Sin MAME se compara con la huella SHA-256 de lo que anotó. Con `MAME_EXE` y `SIMPSONS_ROMS`, también con el propio MAME.
