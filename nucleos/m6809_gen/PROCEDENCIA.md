# Generador de código del 6809: procedencia

El recompilador estático del [6809](../m6809/PROCEDENCIA.md) para las placas que lo llevan como CPU principal. Hecho el 26 de diciembre de 2026.

| Archivo | Qué es | Origen |
|---|---|---|
| `m6809_gen.c`, `m6809_gen.h` | Lo que es de esta CPU: a dónde salta cada instrucción, qué registros cambia y cómo se elige el banco | Escritos aquí |
| [`../familia6809/familia6809_gen.h`](../familia6809/PROCEDENCIA.md) | El descubrimiento del código, las funciones, los archivos y el despachador | Común con [`konami_gen`](../konami_gen/PROCEDENCIA.md) |
| [`../m6809/m6809_tabla.h`](../m6809/PROCEDENCIA.md) | Lo que hace cada instrucción: su texto es el que se escribe en el C generado | Escrito aquí |
| [`../gen/gen.h`](../gen/PROCEDENCIA.md) | La línea de comandos y la escritura de los archivos | Común con todos los generadores |
| `test_m6809_gen.py`, `pruebas/` | Las pruebas, con los programas inventados del núcleo y sin ROM | Escritos aquí |

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME.

## Cómo funciona

Es el recorrido del [recompilador de la CPU Konami](../konami_gen/PROCEDENCIA.md): parte de los vectores, sigue el flujo y sabe en qué banco está
cada instrucción. Lo que cambia:

- **El banco lo elige una escritura,** no una instrucción. La placa dice en su `M6809GenPlaca` en qué dirección (`banco_puerto`) y desde qué bit del dato
  (`banco_bit`). Con `LDA #n` y `STA puerto` se sabe cuál queda; si el dato se calculó, no, y se prueba en todos.
- **Al correr, el cambio lo avisa la placa** con `cpu.cambio`, y el código generado vuelve al despachador después de esa instrucción.
- **Una rutina corta que cambia el banco** (`JSR rutina` y después `JSR` a la ventana) se mira hasta su retorno, para saber cuál deja. Si el código de
  un banco toca el registro y no se sabe qué puso, sigue en ese mismo.
- **Tablas de saltos:** `LDX #tabla ... JMP [A,X]`, `LDX #tabla ... LDX A,X ... JSR ,X` y una tabla de tablas (`LDY #tablas`, `LDY A,Y`, `JMP [A,Y]`).
  Puede haber ceros entre sus entradas, y una llamada entre el `LDX` y el salto.
- **Lo que se sabe de los registros sigue por las ramas** (hasta 64 instrucciones): así salen la rutina que se elige entre varias (`LDX #una`,
  `BEQ`, `LDX #otra`, `JMP ,X`) y la lista que se recorre (`LEAX 5,X` hasta dar con la suya y `JSR [1,X]`).
- **La traza de una partida** (`--trace`) agrega lo que no se ve en el código.

Lo que no está en el código generado lo hace el intérprete, instrucción por instrucción. Un error del análisis cuesta velocidad, no exactitud.

## Lo que no hace

- **Código en RAM:** lo corre el intérprete.

## Pruebas

```powershell
python -m unittest discover -s nucleos/m6809_gen -p "test_*.py"
```

Recompila los programas inventados, que pasan por cada instrucción con cada modo, en las dos variantes de la CPU, y compara sus accesos y sus ciclos
con los del intérprete.
