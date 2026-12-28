# Generador de código del 68000: procedencia

El recompilador estático del 68000 como núcleo común: lo que no depende de la placa (descubrimiento del código, tablas de
saltos, anclas de estados, partición en funciones y emisión de C). Cada placa pone un `M68kGenPlaca` (`m68k_gen.h`) con su mapa de
memoria ([`nucleos/bus`](../bus/PROCEDENCIA.md)), sus vectores y cómo se carga el programa, y en su carpeta un `<prefijo>_recomp.h`
que dice qué hace tras cada instrucción e incluye lo común ([`nucleos/m68k_placa`](../m68k_placa/PROCEDENCIA.md)). Lo usan CPS1
(`placas/cps1/tools/cps1recomp.c`), la placa de TMNT2 y Sunset Riders (`placas/konami-tmnt2/tools/kt2recomp.c`), Snow Bros
(`juegos/snowbros/tools/snowbrosrecomp.c`) y X-Men (`juegos/xmen/tools/xmenrecomp.c`).

## De dónde sale

| Archivo | Qué es | Origen |
|---|---|---|
| `m68k_gen.c` | El generador | Port de `juegos/tmnt2/tools/tmnt2recomp.c` de este repo (commit `f0eb3fc`, blob `ce0f1794bd0c2c0786b0d774a3a7b20333c57597`), que lo es de `ssrecomp` (Sunset Riders) y este de `gen/src/genrecomp/genrecomp.c` de [retrorecomp](https://github.com/Xalcker/retrorecomp) |
| `m68k_gen.h`, `test_m68k_gen.py`, `pruebas/` | La interfaz con la placa y las pruebas | Escritos aquí |

La línea de comandos y la escritura de los archivos están en [`nucleos/gen`](../gen/PROCEDENCIA.md), que comparte con el generador del
[Z80](../z80_gen/PROCEDENCIA.md).

Comparte con los demás recompiladores del 68000 `nucleos/m68k/m68k_recomp.h` (las ayudas del análisis) y `m68k_ops.h` (lo que
hace cada instrucción en el código generado), que son copia de retrorecomp y no se tocan.

Todo es del mismo titular, con licencia **MIT**. No contiene código de MAME.

## Lo que cambia respecto al de TMNT2

Son cosas que pidió CPS1, sin direcciones fijas:

- La placa dice la dirección más baja donde puede haber código (`codigo_desde`): `sf2ce` usa el hueco de los vectores 48-63.
- Una tabla de desplazamientos puede tener registros de dos palabras (desplazamiento y dato).
- El destino de una rama hereda las instrucciones de antes de la rama, para reconocer una tabla que se carga antes del salto.
- Una tabla de punteros puede empezar con hasta dos entradas sin usar.
- Una ranura marcada solo porque otra tabla apuntó ahí no corta una tabla.
- Rutinas que el programa arma en RAM (`copias`): la placa las reconoce, se traducen en su dirección de RAM y el despachador
  solo las usa mientras la memoria tenga esos bytes; si no, las hace el intérprete.
- Un salto cuyo destino es la suma de dos campos de un objeto, la base y el desplazamiento (`ghouls`, 27 de diciembre de 2026): el
  despachador dice qué campos son, y el destino sale de lo que el programa escribe en ellos. Solo cambia el código generado de los juegos
  que tienen esa forma.
- Una entrada de una tabla puede llevar a una rutina con hasta dos instrucciones tapadas con ceros, si van detrás de una llamada a código
  conocido (`dinoj`, 28 de diciembre de 2026). De los 176 sets de CPS1 cambia el código generado de seis, y solo gana rutinas: los cuatro de
  `dino`, `sf2m4` y `sf2rb2`.
- Cinco formas más, que pidieron `slammast` y `mbombrd` (28 de diciembre de 2026):
  - la tabla de desplazamientos se lee en una dirección y el salto es relativo a otra, o su primera entrada no se usa;
  - el desplazamiento se suma a la base directamente desde la tabla (`adda.w tabla(a2,d2.w),a2`);
  - un puntero de una tabla con un salto que le quita dos bytes (`jmp -2(a0)`);
  - una rutina elegida en una tabla que no se llama ahí: se guarda en un campo de un objeto. Solo cuenta si el programa salta en algún
    sitio desde ese campo, porque la misma cuenta sirve para elegir datos;
  - una tarea que termina llamando a una rutina que no vuelve. Los punteros que no parecían código se miran otra vez cuando se conoce más.

  Sin trazas faltaban unas 1 200 de las 25 000 instrucciones que corren en cada set de esos dos juegos, y ahora ninguna. De los 176 sets de
  CPS1 cambian 101: todos ganan rutinas y ninguno pierde.
- Las rutinas que el programa arma en la RAM también pueden venir en la traza (líneas `RAM dirección bytes`), para las que la placa no
  reconoce: `slammast` descifra una suma de comprobación dentro de cada luchador, de tres formas distintas. Sin traza las hace el intérprete.

El programa puede traer además otra ROM con código en otra dirección (`tramos`), como la BIOS de Neo Geo en 0xC00000: se analiza
como el programa, con sus vectores como semillas, los saltos se siguen de una a otra y el despachador no la manda al intérprete.
Sin tramos el código generado no cambia: comprobado en `sf2`, `slammast`, `snowbros`, `xmen` y `tmnt2`, byte a byte, contra el
generador de antes.

Y una que pidió el build: los archivos se escriben en binario (LF en todos los sistemas) y el que sale igual no se reescribe, así
que conserva su fecha y no se recompila. El CMake común es `nucleos/nucleos.cmake`.

Desde el 24 de diciembre de 2026 cada instrucción llama a la función de su código de operación (`o_4E75`, que el archivo declara
con `OP(4E75, RTS)`) y no a la `k_*` general: esa función es la `k_*` con el código constante, así que el compilador quita la
decodificación. Lo que ejecuta cada instrucción es lo mismo. Con esto el código generado ya no define `M68K_INL`.

Desde ese mismo día las direcciones que el análisis da por buenas son las del mapa de la placa (`mapa`, de `nucleos/bus`), y no dos
funciones aparte en cada recompilador (`sane_abs` y `es_dispositivo`). El código generado es el mismo en todos los sets menos en
`tmnt2`, que pierde tres instrucciones falsas ([detalle](../bus/PROCEDENCIA.md)).

Desde el 23 de diciembre de 2026 TMNT2 y Sunset Riders usan este generador (`placas/konami-tmnt2/tools/kt2recomp.c`); sus
recompiladores propios se borraron. Con sus ROM, las salidas y las cuentas de instrucciones nativas e interpretadas son las
mismas que antes del cambio.
