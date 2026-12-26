# Generador de código del Z80: procedencia

El recompilador estático del Z80 para las placas que lo llevan como CPU principal. Hecho el 25 de diciembre de 2026.

Antes de escribirlo se buscó un recompilador de Z80 con licencia MIT que se pudiera usar. El que sirve es el de
[retrorecomp](https://github.com/Xalcker/retrorecomp), del mismo titular: ya lo usan tres consolas y comparte la semántica de cada
instrucción con el intérprete que este repo ya tenía.

| Archivo | Qué es | Origen |
|---|---|---|
| `z80_gen.c`, `z80_gen.h` | Los tramos de ROM de la placa, las semillas, los punteros sueltos, los archivos y el despachador | Escritos aquí, con la forma de [`nucleos/m68k_gen`](../m68k_gen/PROCEDENCIA.md) |
| [`../z80/z80_recomp.h`](../z80/PROCEDENCIA.md) | El descubrimiento del código y la emisión de C | retrorecomp, copia sin cambios |
| [`../z80/z80_heuristicas.h`](../z80/PROCEDENCIA.md) | Las tablas de saltos y los demás casos que el flujo no alcanza, salvo los datos detrás de una llamada, que están en `z80_gen.c` | retrorecomp, copia sin cambios |
| [`../gen/gen.h`](../gen/PROCEDENCIA.md) | La línea de comandos y la escritura de los archivos | Común con el generador del 68000 |
| `test_z80_gen.py`, `pruebas/` | Las pruebas, con un programa inventado y sin ROM | Escritos aquí |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME.

## Cómo funciona

- Cada fila `BUS_Z80_ROM` del [mapa de la placa](../bus_z80/PROCEDENCIA.md) es un tramo de código; las que van seguidas se juntan.
- Las semillas son el reset, las rutinas de `RST`, las `entradas` y los `vectores` que diga la placa, y las trazas de una partida
  (`--trace`). Se parte de ahí y se sigue el flujo.
- **Datos detrás de una llamada:** en Pac-Man, `RST 20` salta por la tabla que tiene escrita detrás, y `RST 28` y `RST 30` se saltan los
  bytes que siguen. En la llamada no se ve, así que el generador corre un momento cada subrutina con el intérprete, con la RAM en cero,
  y mira a dónde vuelve. No lleva ninguna dirección fija.
- **Una tabla en un registro:** en Pengo, `LD DE,tabla / CALL subrutina` salta a la entrada que dice A. Se le pregunta a la subrutina
  del mismo modo.
- **Rutinas que el programa arma en RAM** (`copias`): la placa las reconoce y se traducen en su dirección de RAM. El despachador solo las
  usa mientras la memoria tenga esos bytes, y cada instrucción los vuelve a mirar. Si el programa la modifica al correr, va una por cada
  forma: Pengo arma un `BIT`, `SET` o `RES b,(HL)` y un `RET`, y son 24.
- **Un `RET` que salta:** `LD HL,nn / PUSH HL / ... / RET` sin un `POP` en medio lleva a `nn`. Y un `JP (IY)`, a lo que
  digan `LD IYL,n / LD IYH,n` si van justo antes.
- Lo que no está en el código generado lo hace el intérprete, instrucción por instrucción. Un error del análisis cuesta velocidad,
  no exactitud.
- Escribe los mismos archivos que el del 68000, así que `nucleos/nucleos.cmake` sirve para los dos.

## Lo que no hace

- **Código en RAM que la placa no dice:** lo corre el intérprete.
- **Bancos:** el mapa es constante. Los 41 sets de Pac-Man tienen todo su código en ROM fija.

## Pruebas

```powershell
python -m unittest discover -s nucleos/z80_gen
```

El programa inventado pasa por tablas de saltos, `RST`, IM 1 e IM 2, y se compara instrucción por instrucción con el intérprete.
