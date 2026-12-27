# 68000 común: procedencia

Núcleo del 68000 (intérprete, semántica de cada instrucción, desensamblador y las ayudas del recompilador) de arcade-recomp, hecho el 20 de diciembre de 2026. Es una copia, byte a byte, del núcleo común de [`Xalcker/retrorecomp`](https://github.com/Xalcker/retrorecomp) (`shared/`), el mismo que ya usa Sunset Riders, **con una única diferencia anotada**: el guardia de `M68K_INL` en `m68k_ops.h` (ver «El parche»).

## De dónde sale

| Archivo | Origen | Blob en retrorecomp | Blob aquí |
|---|---|---|---|
| `m68k.c` | `retrorecomp`, `shared/m68k.c` | `6075ea64484af1a769ee8255c5d4c268d97783cf` | `6075ea64484af1a769ee8255c5d4c268d97783cf` |
| `m68k.h` | `retrorecomp`, `shared/m68k.h` | `663da50f0e784a8ec577a3a674b00213be18cf53` | `663da50f0e784a8ec577a3a674b00213be18cf53` |
| `m68k_ops.h` | `retrorecomp`, `shared/m68k_ops.h` **con el parche** | `5fb179a81a5bb55afb324f49251607ee23fe7445` | `c366b6e63a05100da8e3a149efa0a9f6e9db285a` |
| `m68k_dis.c` | `retrorecomp`, `shared/m68k_dis.c` | `133ef7b008f7b5214649d51a35e8b5147b87096c` | `133ef7b008f7b5214649d51a35e8b5147b87096c` |
| `m68k_dis.h` | `retrorecomp`, `shared/m68k_dis.h` | `ef4a131c381673b28ea7c601157f0afc5a35ac84` | `ef4a131c381673b28ea7c601157f0afc5a35ac84` |
| `m68k_recomp.h` | `retrorecomp`, `shared/m68k_recomp.h` | `b4922fb36e29301abfdf9f36acce0002a656cbd8` | `b4922fb36e29301abfdf9f36acce0002a656cbd8` |
| `metrica.h` | `retrorecomp`, `shared/metrica.h` | `f4f9bc750d310ce1a429ba1d439f27262a5b1d3c` | `f4f9bc750d310ce1a429ba1d439f27262a5b1d3c` |

Las pruebas de `pruebas/` (el arnés de las SingleStepTests; no son parte del núcleo) son copias sin cambios:

| Archivo | Origen | Blob de git |
|---|---|---|
| `pruebas/m68ktest.c` | `retrorecomp`, `shared/m68ktest.c` | `6fc8fecfda592e2e28ee1d1dce6b8d5b4c8a1986` |
| `pruebas/json.h` | `retrorecomp`, `shared/json.h` | `4654a004b8163c47762cd366ee60824214d24b1d` |
| `pruebas/console.h` | `retrorecomp`, `shared/console.h` | `64e7568db396ba0393f80b34d74bf421b4fa2ae5` |

- **Versión:** commit `f47aa241fc2762596aa84d50a1272c04946afad8` de retrorecomp (27 de diciembre de 2026, [retrorecomp#179](https://github.com/Xalcker/retrorecomp/pull/179)): el error de dirección y la división entre cero apilan el PC de MAME y del manual (ver «El error de dirección»). Cambiaron `m68k.c` y `m68k_ops.h`.
- **Versión del 26 al 27 de diciembre:** commit `bc7506b92c77347082277409f1113efaef17f469` ([retrorecomp#178](https://github.com/Xalcker/retrorecomp/pull/178)): las que leen, modifican y escriben hacen el prefetch antes de escribir, y un long se escribe con la palabra baja primero. `m68k.c` era `6291294d3fa90c09332467f60b95c465ab62ee93`, y `m68k_ops.h`, `316c93d369b2caefa98745ae7a42cfa3499cd1ae` (con el parche, `dcc5b63ef2779c570859afd456c0a9581b2ef67f`).
- **Versión del 20 al 26 de diciembre:** `origin/main` en `5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f` (19 de octubre de 2026), con `m68k_ops.h` en `7cf2ae25c108930c53d78361ac3533565edff5e1` (con el parche, `0de98c619db78016d3dbf31eede6d28ebe12736d`), de `463c04d2986fa72876a894e8fb2996f931dd07c3` (nombres uniformes, #144).
- **Último commit de retrorecomp que tocó los demás:** `m68k.h`, `m68k_dis.c` y `m68k_dis.h`, `463c04d2986fa72876a894e8fb2996f931dd07c3` (#144); `m68k_recomp.h`, `a000c91d92241885c274b0fb593b49317af9d2e5`; `metrica.h`, `ebdee7d4da8021bbef021a7569f6fb1b086ff2f0`; `m68ktest.c`, `json.h` y `console.h`, `c47fced608def05a5724431f357ff45a94ecf045` (#57).
- **Cómo se trajo:** `m68k.c` y `m68k_ops.h`, del commit de arriba; a `m68k_ops.h` se le puso el parche encima. Lo demás, el 20 de diciembre: los siete archivos del núcleo, de la copia de Sunset (`src/cpu/m68k/`), tras comprobar uno por uno su blob contra `git show origin/main:shared/<archivo>`: seis son idénticos y `m68k_ops.h` solo difiere por el parche. Los tres de `pruebas/`, directamente de `origin/main` de retrorecomp (y son idénticos a los de `tests/cpu/` de Sunset).
- **Comprobarlo:** `test_m68k.py` calcula los blobs de la columna «Blob aquí» sin git, y, con `RETRORECOMP_ROOT`, que los de «Blob en retrorecomp» existen en su historial. También se pueden calcular con `git hash-object --no-filters`.
- **Un cambio local es un cambio de aquí a retrorecomp:** el núcleo no se toca aquí (ni un comentario). Si hay que cambiarlo, se cambia en retrorecomp y se vuelve a copiar, anotando aquí el commit y los blobs nuevos y corriendo las pruebas. La única excepción es el parche de abajo.

## El parche

`m68k_ops.h` lleva siete líneas más que la de retrorecomp (1143 contra 1136). El código que genera `ssrecomp` (Sunset) define `M68K_INL` como `static inline`, sin `always_inline`, porque con unas 400 instrucciones por función clang se queda sin memoria; el núcleo de retrorecomp no deja que se defina de fuera. El guardia deja pasar un `M68K_INL` ya definido y define `M68K_NORET` vacío por si no lo está. Cuando `M68K_INL` no está definido, no cambia nada: es el mismo texto de antes.

```diff
@@ después de la línea 23 de retrorecomp
+/* M68K_INL puede venir ya definido: el código generado por ssrecomp lo define sin always_inline, porque con
+ * ~400 instrucciones por función el always_inline hace que clang se quede sin memoria. */
+#ifndef M68K_INL
 #if defined(__GNUC__) || defined(__clang__)
 #define M68K_INL static inline __attribute__((always_inline))
 #define M68K_NORET __attribute__((noreturn))
 #else
 #define M68K_INL static inline
+#define M68K_NORET
+#endif
+#endif
+#ifndef M68K_NORET
 #define M68K_NORET
 #endif
```

- **Por qué es un parche y no un cambio en retrorecomp:** subir el guardia allí es un PR aparte, que no se hizo ni se probó con su árbol. Cuando retrorecomp lo tenga, se vuelve a copiar `m68k_ops.h`, la columna «Blob en retrorecomp» pasa a ser igual a la de «Blob aquí» y este apartado se borra.
- **Cómo se comprueba que es lo único:** `test_m68k.py` quita esas siete líneas (24-26 y 32-35 de `m68k_ops.h`, que tienen que ser exactamente el texto de arriba) y exige que el resultado sea el blob de retrorecomp. Y compila el núcleo con `-DM68K_INL="static inline"`, sin avisos y con las pruebas pasando.

## El error de dirección

Al acceder a una palabra en una dirección impar, el 68000 apila su PC, que va de 2 a 10 bytes por delante de la instrucción. Hay juegos cuyo manejador vuelve
a él: 1941, cuando se cae. La tabla de lo que se apila está en `gen/docs/ARQUITECTURA.md` de retrorecomp, medida en MAME 0.289 instrucción por instrucción.

- **Las SingleStepTests esperan otro PC,** que cae en la propia instrucción o antes. `m68k_sst.py` compila el núcleo con `-DM68K_ERROR_COMO_SST`, que lo deja
  como ellas, para que sigan comprobando todo lo demás. Los juegos nunca la llevan, y `test_m68k.c` fija el marco que usan.
- **Donde MAME y el manual no coinciden se sigue a MAME:** la palabra de una escritura impar llega a la memoria (el manual dice que el ciclo se aborta) y desde
  el acceso hasta el manejador van 58 ciclos (el manual y las SingleStepTests dan 50). No está comprobado en una placa.

## Licencia

**MIT**, la de retrorecomp (`Copyright (c) 2026 Xalcker`, el mismo titular y la misma licencia que arcade-recomp). Los archivos no llevan ningún aviso de terceros (ni «MAME», ni «BSD», ni «Musashi», ni «copyright»). No es código de MAME ni de Musashi: Musashi solo se usó en las mediciones del plan, como referencia, y no entra al árbol.

## Qué es y qué no es

- **Es:** `m68k.c` (decodificador, excepciones y errores de dirección, interrupciones y los bucles `m68k_step`, `m68k_run` y `m68k_run_hybrid`), `m68k.h` (el estado `M68k` y el bus que pide), `m68k_ops.h` (la semántica de cada familia de instrucciones, **la única fuente de verdad** para el intérprete y para el código generado), `m68k_dis.c/h` (el desensamblador, para los comentarios del código generado y las herramientas), `m68k_recomp.h` (las piezas del descubrimiento que son iguales en los recompiladores: funciones `static` que cada recompilador incluye después de definir lo suyo; no se compila solo) y `metrica.h` (la métrica común de los recompiladores: nativo, intérprete en ROM y en RAM, interrupciones y espera).
- **Cada juego pone su `m68k_host.h`** (en Sunset, `src/machine/m68k_host.h`; en las pruebas de aquí, `pruebas/m68k_host.h`), que define `M68K_HOST` (el tipo de la placa), `M68K_HOST_HEADER` (su cabecera) y, si quiere traza, `M68K_TRACE(g, pc)`. **Y define `M68K_PC_EN_ROM(g, pc)`**: sin ella, el núcleo usa una por omisión que no lee el PC y `m68k.c` da el aviso de «variable sin usar `pc0`».
- **La cabecera de la placa** (`kt2.h` en `placas/konami-tmnt2`; `pruebas/placa.h` en las pruebas) define los tipos `u8`, `u16`, `u32` y `u64`, los vectores `VEC_*`, el estado con los campos `cpu`, `cyc`, `jb`, `exc_count[VEC_COUNT]` y `trace`, y `m68k_idle(g, ciclos)` en línea. **El bus lo implementa cada juego:** `m68k_fetch`, `m68k_rd8`, `m68k_rd16`, `m68k_wr8`, `m68k_wr16`, `m68k_peek16`, `m68k_reset_line` y `m68k_int_ack`. Cada acceso suma 4 ciclos del 68000 (`cyc`); las direcciones llegan con 24 bits.
- **No entra** lo de retrorecomp que es de otros sistemas o de otros pasos: `m68ktest.c` es el único programa de prueba que se trajo (en `pruebas/`), y el resto de `shared/` (Z80 recompilado, audio, `sst.py`...) no es de este núcleo.

## Quién lo usa

**Sunset Riders**, desde el 20 de diciembre de 2026 ([Sunset #9](https://github.com/Xalcker/sunsetriders-arcade-recomp/pull/9)), con una copia idéntica en `src/nucleos/m68k/` de su repo (con su propio `PROCEDENCIA.md`). Ya corría exactamente este código desde `src/cpu/m68k/`: movió los siete archivos y cambió las rutas del `CMakeLists.txt`, sin cambiar ni un byte (`m68k_host.h` y `ss.h` son de la placa y se quedan en `src/machine`; `tests/cpu/` conserva su copia del arnés, idéntica a `pruebas/`). Con sus ROM, `ctest` pasa 12 de 12 y el volcado por cuadro (6000 entradas) y el audio (105,70 s) de `ssrun` salen idénticos byte a byte a los de antes. Simpsons no lo usa: su CPU principal es el Konami 053248. **TMNT2** lo usa desde G1 (`juegos/tmnt2/`), pero sin copia: el juego vive en este repo y compila `nucleos/m68k` directamente con su propia placa (`juegos/tmnt2/src/tmnt2.h` y `m68k_host.h`); las SingleStepTests pasan también con esa placa (`m68k_sst.py --host juegos/tmnt2/src`). Lo usan los demás juegos con 68000. **CPS1** (`placas/cps1`, para sf2, sf2ce, sf2hf y sfzch) lo compila desde G1 con su propia cabecera, y las SingleStepTests pasan con ella (`--host placas/cps1/src`). **Desde el 21 de diciembre de 2026 Sunset también vive en este repo** (`juegos/ssriders/`): compila `nucleos/m68k` con su propia placa, sus copias (núcleo y arnés) se borraron y las SingleStepTests pasan con esa cabecera (`--host juegos/ssriders/src`).

## Pruebas

```powershell
python -m unittest discover -s nucleos/m68k -p "test_*.py"
```

- **`test_m68k.c`** (114 comprobaciones, sin ROM de ningún juego ni SingleStepTests): reinicio (40 ciclos), ciclos y resultado de las instrucciones más comunes (`NOP`, `MOVEQ`, `ADD`, `SUBQ`, `ADDQ`, `CMP`, `MULU`, `DIVU`, `SWAP`, `EXT`, `EXG`, `LEA`, `MOVE`, `TAS`, `BRA`, `Bcc`, `BSR`, `RTS`, `JMP`, `JSR`, `DBcc`, `RTE`, `RESET`), el orden de las escrituras de `MOVE.L` y del marco de las excepciones (PC bajo, SR, PC alto), `TRAP`, división por cero, ilegales y líneas A y F, `CHK`, `TRAPV`, violación de privilegio, traza, el error de dirección (marco de 14 bytes, palabra de estado, PC apilado y doble falta), las interrupciones (44 ciclos, máscara, nivel 7 por flanco, `STOP`), el registro de estado y el cambio de pila, el decodificador, `m68k_run`, `m68k_run_hybrid`, la métrica y el desensamblador. Compila sin avisos con `-std=c99 -Wall -Wextra`. Se comprobó que detecta once cambios deliberados del núcleo en una copia de trabajo (interrupción en 42 ciclos, el SR apilado antes que el PC bajo, la máscara que deja pasar el mismo nivel, `ADD` sin la bandera V, marco del error de dirección de 12 bytes, `DBcc` con 2 ciclos de más, `TAS` sin su marca, `SR` sin cambiar de pila, el nivel 7 sin flanco, la línea A como ilegal y `RTS` que saca solo 2 bytes).
- **SingleStepTests** (`SST_M68K=<carpeta testroms/680x0/68000/v1>`, unos 5 s por modo): las 1 000 058 pruebas de [SingleStepTests/680x0](https://github.com/SingleStepTests/680x0) (v1; 124 familias) contra el núcleo con `tools/inventario/m68k_sst.py --nucleo nucleos/m68k`. Resultado, que el test exige: **1 000 058 de 1 000 058 (100 %) en el intérprete y en el camino del código generado** (`--modo recomp`: cada instrucción por su función `k_*` de `m68k_ops.h`, sin cola de prefetch). Con la secuencia de accesos al bus (`--modo bus`: dirección, tamaño, sentido y valor, ciclo a ciclo) pasan 968 733 (96,87 %; con la versión anterior, 782 189, el 78,21 %), lo mismo que documenta retrorecomp. Fallan 5 de las 124 familias, y no por el orden de las escrituras: `RTE` y `RTR` no pasan ninguna (leen la pila en otro orden), `CHK` y `TRAPV` fallan cuando hay excepción (falta el prefetch de antes) y el ciclo indivisible de `TAS` se hace como una lectura y una escritura. El orden importa cuando se escribe un registro de hardware: Mega Twins (CPS1) hace un `CLR.L` sobre dos registros al arrancar y, con la versión anterior, salían al revés que en MAME. Las pruebas no se versionan ni se bajan solas: las descarga `make testroms` de retrorecomp (el commit que fija `shared/testroms.py` es `e0d5ece9…`).
- **Lo que las SingleStepTests no cubren:** solo hay opcodes válidos (según su README), así que no entran los ilegales ni las líneas A y F; no hay familia para `STOP` (no existe `STOP.json.gz`); y no entra la atención de una interrupción. Eso lo cubren `test_m68k.c` y, por ahora, el propio juego de Sunset. Los ciclos de `STOP` no se comprobaron contra nada (`test_m68k.c` no los fija). Otro detalle: las SingleStepTests dan 6 ciclos a `ADDQ.L #q,An` (el núcleo los cumple) y el manual de Motorola da 8; `test_m68k.c` tampoco fija esa cifra.
- **Procedencia:** que los archivos son los de la tabla de arriba (por su blob), que son LF, el parche de `M68K_INL` (que quitarlo da el blob de retrorecomp y que el núcleo compila con `M68K_INL` definido de fuera), y, con `RETRORECOMP_ROOT`, que los blobs de origen existen en el historial de retrorecomp.
- **Sunset** (`SUNSET_ROOT`): que la copia de su repo de antes es la versión anterior, sin cambios, en `src/nucleos/m68k/` o, antes de moverla, en `src/cpu/m68k/`.
