# Generador de código de la CPU Konami: procedencia

El recompilador estático de la [CPU Konami](../konami/PROCEDENCIA.md) para las placas que la llevan como CPU principal. Hecho el 25 de diciembre
de 2026; reemplaza al de `simpsons-arcade-recomp`.

| Archivo | Qué es | Origen |
|---|---|---|
| `konami_gen.c`, `konami_gen.h` | Lo que es de esta CPU: a dónde salta cada instrucción, qué registros cambia y cómo se elige el banco | Escritos aquí |
| [`../familia6809/familia6809_gen.h`](../familia6809/PROCEDENCIA.md) | Los bancos, el descubrimiento del código, las funciones, los archivos y el despachador | Común con [`m6809_gen`](../m6809_gen/PROCEDENCIA.md) |
| [`../konami/konami_tabla.h`](../konami/PROCEDENCIA.md) | Lo que hace cada instrucción: su texto es el que se escribe en el C generado | Escrito aquí |
| [`../gen/gen.h`](../gen/PROCEDENCIA.md) | La línea de comandos y la escritura de los archivos | Común con los generadores del 68000 y del Z80 |
| `test_konami_gen.py`, `pruebas/` | Las pruebas, con los programas inventados del núcleo y sin ROM | Escritos aquí |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME. No hay un recompilador de esta CPU con licencia MIT que se pudiera
usar (la búsqueda está en la procedencia del [núcleo](../konami/PROCEDENCIA.md)).

## Cómo funciona

- **Un lugar es una posición de la ROM,** no una dirección: con ella se sabe su banco. La placa dice en su `KonamiGenPlaca` dónde está la
  ventana, qué líneas eligen el banco y dónde empieza la parte fija.
- **El recorrido** parte de los vectores y sigue el flujo. Si el programa pone el banco con `SETLN #n`, lo recuerda; si salta a la ventana sin que se
  sepa cuál está puesto, prueba en todos y se queda con los que tienen sentido como código.
- **Tablas de saltos:** `LDX #tabla ... JMP [A,X]` y `LDX A,X ... JSR ,X`. El índice tiene signo, así que mira a los dos lados de la base.
- **La traza de una partida** (`--trace`) agrega lo que no se ve en el código.
- Lo que no está en el código generado lo hace el intérprete, instrucción por instrucción. Un error del análisis cuesta velocidad, no
  exactitud, y una instrucción de más solo ocupa.
- Escribe los mismos archivos que los otros dos, así que `nucleos/nucleos.cmake` sirve para los tres.

No lleva ninguna dirección fija de un juego. En The Simpsons salen 48 713 instrucciones en 297 funciones, y en las partidas comprobadas
el intérprete no hace ninguna.

## Lo que no hace

- **Código en RAM:** lo corre el intérprete. The Simpsons no lo usa.

## Pruebas

```powershell
python -m unittest discover -s nucleos/konami_gen -p "test_*.py"
```

Recompila los programas inventados, que pasan por cada instrucción con cada modo, y compara sus accesos y sus ciclos con los del intérprete.
