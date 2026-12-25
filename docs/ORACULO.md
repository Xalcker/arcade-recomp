# Oráculo: formato de volcado por cuadro (v1)

El oráculo compara un recompilador con MAME 0.289 (la referencia, ver [PLAN.md](PLAN.md)). Los dos lados escriben un
**volcado**: un archivo de texto con una línea por evento, en el mismo formato. Un solo comparador
([`tools/oraculo/oraculo.py`](../tools/oraculo/oraculo.py)) lo lee y dice cuál es el primer cuadro y la primera región
que difieren.

Este documento es la especificación. Los emisores (el script de MAME y el volcado del recompilador de cada juego) la
cumplen; el comparador la comprueba con `oraculo.py validar`.

## Qué es un cuadro

**Un cuadro es una entrada a la interrupción de vídeo de la CPU principal.** El número de cuadro cuenta esas entradas
desde 1; no es el número de fotograma de vídeo de MAME. El juego no siempre tiene la IRQ activada, así que durante el
arranque pueden pasar fotogramas de vídeo sin cuadro.

- **Punto de muestra:** la CPU ya aceptó la IRQ y apiló su contexto; todavía no ejecutó la primera instrucción del
  manejador. En MAME es el momento en que la CPU lee el vector de la IRQ. La RAM que se resume incluye, por tanto, lo
  que el apilado escribió en la pila.
- **Memoria de otra CPU (por ejemplo, la RAM del Z80): la del instante del vblank, no la de la entrada a la IRQ.** En
  MAME, la lectura del vector (2 a 4 µs después del vblank) ve al Z80 donde estaba cuando empezó el vblank: no lo ha
  avanzado hasta la hora de esa lectura. La explicación que mejor ajusta es que el vblank, que levanta la IRQ, es un
  límite de franja del planificador de MAME y que el 68000 corre antes que el Z80 en cada franja; no se comprobó leyendo
  el planificador. Un recompilador que lleva las CPU ciclo a ciclo tiene que parar la otra CPU en el ciclo del vblank,
  guardar su memoria y solo entonces seguir, y resumir esa copia en el cuadro de la IRQ siguiente. Medido en Sunset Riders
  contra MAME (6000 cuadros, mismo timer del YM2151): `zram` difiere en 286 cuadros si se toma en el ciclo de la entrada a
  la IRQ y en 138 si se toma en el del vblank. En Simpsons no se ha comprobado.
- **El instante depende del driver: hay que medirlo.** En CPS1, MAME deja al Z80 donde estaba cuando el 68000 termina su
  reconocimiento de la IRQ, no en el vblank: en `sf2` (3000 fotogramas) la RAM del Z80 difiere en 287 cuadros si se toma en
  el vblank y en ninguno si se toma al terminar el reconocimiento, sin las escrituras que la instrucción en curso haga
  después. Lo que el Z80 escribe en los chips desde ese instante ya es del cuadro siguiente. Antes de fijar la regla en una
  placa nueva, barrer el instante y quedarse con el que deje la diferencia en cero.
- **Eventos antes de la primera IRQ** llevan cuadro 0.
- Un evento que ocurre entre la entrada `n` y la entrada `n+1` lleva el cuadro `n`.
- El número de fotogramas de vídeo de MAME solo se anota en el pie, para comprobar. Nunca se compara.

## Archivo

Texto ASCII, finales de línea LF (el lector acepta CRLF), una línea por registro, campos separados por un espacio. Los
números de cuadro van en decimal; direcciones, valores y hashes, en hexadecimal sin prefijo (el emisor escribe
minúsculas; el lector acepta las dos). Las líneas en blanco se ignoran.

Un volcado tiene tres partes, en este orden: **cabecera** (líneas que empiezan por `#`), **registros** y **pie**
(una línea `# fin`).

### Cabecera

La primera línea es exactamente `# oraculo 1`. Las demás son `# clave valores…`. Las claves de la cabecera tienen que
ir antes del primer registro.

| Clave | Valores | Obligatoria | Qué es |
|---|---|---|---|
| `oraculo` | `1` | sí, primera línea | Versión del formato |
| `juego` | id | sí | Id del juego: `simpsons`, `ssriders`… (`[a-z][a-z0-9_]*`) |
| `set` | nombre del set de MAME | no | Por ejemplo `simpsons` o `ssridersuda`. Si difiere entre los dos volcados, avisa |
| `emisor` | `mame` o `recomp`, y texto libre | sí | Quién escribió el volcado (versión de MAME, commit del recompilador…) |
| `irq` | fuente y dirección del manejador (hex) | no | Informativa. La usa `legado` para reproducir la cabecera de MAME |
| `hash` | `fnv1a32` o `adler32` | si hay `H` | Algoritmo de todos los hashes del volcado |
| `region` | nombre, fuente, dirección, tamaño | si hay `H` | Una región de memoria resumida en cada `H`, en orden |
| `observa` | `W` o `R`, fuente, desde, hasta, [`primeras` N] | si hay `W` o `R` | Qué accesos se anotan |
| `entrada` | texto libre | no | Cómo se generó la entrada del juego (monedas, botones). Para reproducir |
| `nota` | texto libre | no | Lo que haga falta |

Cualquier otra clave se guarda y se ignora (compatibilidad hacia delante). Las claves no se repiten, salvo `region`,
`observa`, `entrada` y `nota`.

**Fuentes.** Una fuente es un espacio de direcciones de una CPU: `main` (la CPU principal) y `audio` (la del sonido).
Una dirección es la que ve esa CPU (16 bits en el 6809 y el Z80; 24 bits en el 68000).

**Regiones.** `# region ram main 4000 2000` resume `0x2000` bytes de `main` desde `0x4000`. El orden de las líneas
`region` es el orden de los hashes en cada `H`. Dos volcados solo comparan las regiones que coinciden en nombre,
fuente, dirección y tamaño.

**Observaciones.** `# observa W main 1fc6 1fc7` anota todas las escrituras de la CPU principal en `0x1FC6–0x1FC7`.
`# observa R main 1f81 1f81 primeras 32` anota solo las 32 primeras lecturas de `0x1F81` (útil para el estado
inicial: EEPROM, DIP). Con `primeras` el emisor deja de anotar esa observación tras N eventos. Los rangos de una misma
fuente y tipo no se solapan.

### Registros

```
H cuadro hash…                    estado al entrar en el cuadro: un hash por región declarada, en su orden
W cuadro fuente dirección valor   escritura de la CPU `fuente` en `dirección` (dentro de una observación W)
R cuadro fuente dirección valor   lectura (dentro de una observación R); `valor` es lo que devolvió el bus
```

- El hash tiene 8 dígitos hexadecimales (32 bits).
- El `valor` tiene 2 dígitos si el acceso fue de 8 bits, 4 si fue de 16 y 8 si fue de 32. El ancho forma parte de lo
  que se compara. `-` significa «no registrado» (solo lo escribe `importar`) y no se compara.
- Un volcado puede no tener `H` en todos los cuadros (por ejemplo, uno de cada N). Se comparan los cuadros que tienen
  `H` en los dos.
- Los registros van en el orden en que ocurren. Dentro de un cuadro, el `H` va primero.
- El número de cuadro no decrece de un registro al siguiente.

### Pie

```
# fin cuadros N fotogramas M
```

`N` es el número de la última entrada a la IRQ muestreada. `M` es el número de fotogramas de vídeo que la fuente de
referencia cuenta (MAME: fotogramas terminados; el recompilador: los suyos); solo informa. Sin pie, el volcado se
considera incompleto: se compara hasta el penúltimo cuadro y se avisa.

### Hashes

Los hashes recorren los bytes de la región en orden creciente de dirección.

- `fnv1a32`: `h = 0x811C9DC5`; para cada byte `h = ((h ^ byte) * 0x01000193) mod 2^32`.
- `adler32`: `a = 1`, `b = 0`; para cada byte `a = (a + byte) mod 65521`, `b = (b + a) mod 65521`; el hash es
  `(b << 16) | a`. Es el Adler-32 de zlib. Los scripts anteriores de Sunset lo llamaban «Fletcher de 32 bits».

Cada volcado declara su algoritmo; dos volcados con algoritmos distintos no se pueden comparar en `H` (sí en eventos).
Simpsons usa `fnv1a32` y Sunset `adler32`, tal como estaban, para que los volcados anteriores sigan siendo válidos.

### Ejemplo

```
# oraculo 1
# juego simpsons
# set simpsons
# emisor recomp simpsons-arcade-recomp 2a1e057
# hash fnv1a32
# region ram main 4000 2000
# region zram audio f000 800
# region ram_sin_pila main 4000 1db0
# nota ram_sin_pila deja fuera 5db0-5fff: los marcos de pila de la IRQ dependen del punto exacto donde llega
# observa W main 1fc6 1fc7
# observa R main 1fc4 1fc4
# observa R main 1f81 1f81 primeras 32
W 0 main 1fc6 00
R 0 main 1f81 ef
H 1 0f3e92aa 91c0d3b7 5ab1c3d9
W 1 main 1fc6 80
R 1 main 1fc4 00
# fin cuadros 1 fotogramas 3
```

## Cómo se comparan dos volcados

`oraculo.py comparar A B`. Se compara hasta el último cuadro completo de los dos (el menor de los dos pies).

1. **Cabecera.** Debe coincidir el `juego`. Los hashes `H` solo se comparan si el `hash` coincide y hay regiones
   comunes. Lo que no se puede comparar se dice en voz alta, no se omite en silencio.
2. **Hashes.** Para cada cuadro común, región por región. Resultado: el primer cuadro con alguna diferencia y qué
   regiones difieren en él; por cada región, el primer cuadro en que difiere y en cuántos cuadros.
3. **Eventos.** Cada observación (`tipo`, `fuente`, `desde`, `hasta`) es un flujo. Cada flujo se compara por separado, en
   orden, con la tupla (cuadro, dirección, valor, ancho). No se compara el orden entre flujos: dos CPU pueden
   entrelazar sus accesos de forma distinta sin que sea un error. Con `primeras`, se comparan solo los primeros
   `min(N_A, N_B)` eventos. Un flujo que solo existe en un volcado se anota y no se compara.
4. **Primera divergencia.** El cuadro más bajo en que algo difiere, con la región o el flujo que la muestra. En un
   empate, gana el hash.

Código de salida: `0` iguales, `1` hay diferencias, `2` error o volcados incomparables.

## Compatibilidad con los volcados anteriores

El formato anterior de Simpsons (`# simpsons…`, líneas `H cuadro ram zram`, `W cuadro dir valor` e `I cuadro`) se puede
convertir sin pérdida de contenido:

- `oraculo.py importar ANTERIOR.txt -o NUEVO.txt` lo pasa a v1 (la lectura `I` queda como `R main 1fc4 -`).
- `oraculo.py legado NUEVO.txt --crlf` escribe el formato anterior desde un volcado v1, byte a byte (cabecera, líneas y
  pie). Solo usa las dos primeras regiones (`ram` y `zram`), así que una región más al final no cambia el resultado.

Eso permite comprobar que el contenido es el mismo: el volcado de 3600 entradas del recompilador de Simpsons tiene
SHA-256 `6b70328efff88c78be25aa94f60139da0c1903fc4020b277e4b8676c80407ff7`, y tanto `importar` seguido de `legado` como
`legado` de un volcado v1 nuevo del mismo recorrido dan ese mismo hash. `oraculo.py huella ARCHIVO` calcula, además, el
SHA-256 de los registros (sin cabecera ni pie), que no depende del texto de la cabecera.

**El SHA anterior se calculó con fines de línea CRLF.** El recompilador antiguo abría el archivo en modo texto de
Windows, así que cada `\n` salió como `\r\n`. El mismo contenido con LF da `5a3674dc…`. Los emisores v1 abren siempre en
binario (LF en cualquier sistema) y por eso `legado` necesita `--crlf` para reproducir el hash antiguo.

**Estos valores son de antes de Simpsons #11;** los actuales (el del recompilador pasó de `6b70328e…` a `db0c5eb8…`, y el de MAME no cambió) están en «Referencias actuales de Simpsons» de `PLAN.md`.

**Corrección a PLAN.md:** el SHA-256 `6b70328e…` es del volcado del **recompilador** (3737 líneas, fotogramas 4203), no
de MAME. El de MAME (`build/mame_frames.txt`, fotogramas 4208) es `6d736d971f5cb23d9fb19a75e653211c4cd1eaa2fd9397c3a420f90c66c81606`.
Los dos no coinciden: es la divergencia que explica [`SIMPSONS-DIVERGENCIA.md`](SIMPSONS-DIVERGENCIA.md).

Los volcados anteriores de Sunset (`resumen.csv` y `sonido.log`) no se convierten: su cuadro era el fotograma de vídeo
de MAME (no la entrada a la IRQ), y el recompilador nunca escribió `resumen.csv`. Se sustituyen por el v1.

## Audio

El audio no va en el volcado. Cada lado graba un WAV (MAME con `-wavwrite`, sin `-sound none` porque entonces sale
mudo; el recompilador con su opción `--wav`) y `oraculo.py audio REF.wav OTRO.wav` los compara: remuestrea el segundo
a la tasa del primero y da el nivel global, la correlación por tramos de 0,1 s (tras alinear hasta 20 ms) y el espectro
medio por bandas. Necesita numpy; con scipy remuestrea mejor. Es lo único del comparador que no usa solo la
biblioteca estándar. Sin numpy sirve [`tools/inventario/audio_cmp.c`](../tools/inventario/audio_cmp.c) (solo C estándar): da el cociente
de niveles y la correlación del nivel por segundo y de la envolvente de 10 ms (así se midió el audio de Sunset y el de TMNT2).

## Qué debe cumplir un emisor

1. Primera línea `# oraculo 1`, `juego`, `emisor`, `hash`, las `region` y las `observa` antes del primer registro.
2. Escribir `H` en el punto de muestra definido arriba (la memoria de otra CPU, en el instante que corresponda, ver arriba) y contar los
   cuadros desde 1.
3. Anotar exactamente los accesos de cada `observa`, con el ancho real del acceso de la CPU, y respetar `primeras`.
4. Escribir el pie `# fin` al terminar, también si el programa termina por error.
5. Ser determinista: dos corridas con la misma entrada dan el mismo archivo (salvo el texto libre de la cabecera).
6. Pasar `oraculo.py validar` sin errores.

## Emisores actuales

| Juego | MAME | Recompilador |
|---|---|---|
| Simpsons | `juegos/simpsons/mame/volcado_cuadros.lua` | `simpsons-cli --dump-frames ARCHIVO --dump-samples N` |
| Los de CPS1 | `placas/cps1/mame/volcado_cuadros.lua` | `<id>run --dump-frames ARCHIVO --dump-samples N` |
| Los demás | `juegos/<id>/mame/volcado_cuadros.lua` | Igual; en Sunset Riders el programa es `ssrun` |

Los de las placas con 68000 son un solo emisor, `placas/comun/src/oraculo.c`: cada placa declara sus regiones y lo que observa, y de esa
tabla salen la cabecera, las líneas `H` y el filtro de los sucesos ([`placas/comun`](../placas/comun/README.md)).

Los de MAME también son uno solo, `placas/comun/mame/volcado_cuadros.lua`, incluido el de Simpsons: el archivo de cada juego o placa es
la tabla con lo que se vuelca y lo que se observa. Todos aceptan las mismas variables de entorno (`MAME_VOLCADO`, `MAME_IRQS`,
`MAME_HASTA`, `MAME_CADA`, `MAME_BINARIOS`), descritas al inicio del guion común. El de Simpsons se llamaba `mame_frames.lua` y las suyas
empezaban por `SIMPSONS_`: así aparecen en las mediciones anteriores al 25 de diciembre de 2026.
