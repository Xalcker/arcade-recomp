# Lo común de la familia del 6809: procedencia

Lo que comparten el [6809](../m6809/PROCEDENCIA.md) y la [CPU Konami](../konami/PROCEDENCIA.md), que es un 6809 con otros códigos de operación y
otros ciclos. No es un núcleo: son plantillas, cabeceras que cada CPU incluye después de decir cómo se llaman sus cosas. Lo que cada una hace
distinto (su tabla, sus ciclos, su decodificador) está en su carpeta.

| Archivo | Qué es | Lo incluye |
|---|---|---|
| `familia6809_ops.h` | Los accesos, uno por ciclo; las banderas, la aritmética y las pilas | `konami_ops.h`, `m6809_ops.h` |
| `familia6809_correr.h` | El bucle que corre la CPU, con el intérprete o con el código recompilado, y atiende las interrupciones | `konami_correr.h`, `m6809_correr.h` |
| `familia6809_recomp.h` | Lo que el código recompilado necesita al correr: el despachador y lo que va tras cada instrucción | `konami_placa.h`, `m6809_placa.h` |
| `familia6809_gen.h` | El recorrido del programa, con sus bancos y sus tablas de saltos, y la escritura del C | `konami_gen.c`, `m6809_gen.c` |
| `familia6809_placa.h` | Lo que una placa le dice al recompilador | `konami_gen.h`, `m6809_gen.h` |
| `prueba_recompilador.py` | Lo que comparten las pruebas de los dos recompiladores | `test_konami_gen.py`, `test_m6809_gen.py` |

Salió el 26 de diciembre de 2026 de `nucleos/konami*`, escrito aquí el 25, al agregar el 6809 para Double Dragon. Todo es del mismo titular, con
licencia **MIT**. No contiene código de MAME.

Con el cambio, el recompilador escribe para The Simpsons los mismos 34 archivos, byte por byte, y los programas inventados de la CPU Konami dejan
la misma huella.
