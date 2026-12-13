# Alta de un juego: flujo estándar (v0)

Cómo se agrega un arcade al monorepo para que el resultado sea siempre el mismo tipo de cosa: una ficha, una carpeta con
la misma forma, un oráculo contra MAME y una lista de compuertas con evidencia. Sale de lo que se hizo con Simpsons
(Konami 053248) y Sunset Riders (68000), los dos de Konami y con chips parecidos. **Es v0**: se corrige con el primer juego
nuevo, y mejor si ese juego es de otra familia de hardware (TMNT es de la misma que Sunset, así que prueba poco).

## Reglas que no cambian

1. **Nunca se versionan** ROMs, código generado a partir del juego ni su arte. Las ROMs viven fuera del repo.
2. **MAME 0.289 es referencia de datos y comportamiento.** No se copia su código. Cada componente (CPU, chip, cargador)
   anota su procedencia y licencia en la ficha. Código de otro proyecto solo entra con su aviso de licencia.
3. **Finales de línea LF** (CRLF solo en `.bat`, `.cmd` y `.ps1`). Commits con el correo noreply de la cuenta.
4. **Un PR pequeño por compuerta** (o por un grupo corto de compuertas), en una rama aparte. Nunca en `main`.
5. **Cada compuerta se cierra con evidencia:** un comando y su resultado, guardados en `ESTADO.md`. «Se ve bien» no cuenta.
6. **Si una compuerta no se cumple, se acota y se explica** (qué difiere, desde cuándo, por qué) y se anota. Se sigue solo
   con una explicación escrita, como se hizo con los issues 1 a 4 de Simpsons.
7. **No se descarga nada** (herramientas, ROMs, pruebas) sin pedir permiso con nombre, origen y tamaño.

## Qué necesita el flujo de ti

- El nombre del set padre en MAME (por ejemplo `ssriders`) y qué clones se quieren soportar.
- Las ROMs en una carpeta fuera del repo (el flujo comprueba CRC y SHA-1 contra `mame -listxml`).
- Confirmar cuándo una divergencia queda «acotada» y se puede seguir.

Todo lo demás lo hace el flujo y lo deja escrito.

## La ficha

Un archivo por juego, `juegos/<id>/ficha.md`, con estos campos. Se rellena con `mame -listxml <set>` y se verifica en G0.
Es la fuente única: el descriptor de la fase 4 del plan saldrá de aquí.

| Campo | Contenido |
|---|---|
| `id` | Nombre corto en minúsculas (`simpsons`, `ssriders`) |
| Sets | Padre y clones soportados, con CRC-32 y SHA-1 de cada archivo |
| CPU principal | Modelo, reloj, mapa de memoria, vector y nivel de la IRQ de vídeo |
| CPU de sonido y chips | Modelo y reloj de cada uno (Z80, YM2151, K053260…) |
| Vídeo | Reloj de píxel, tamaño total y visible, líneas por fotograma, línea de la IRQ |
| Almacenamiento | EEPROM o NVRAM (tamaño, imagen de fábrica), interruptores DIP si hay |
| Entradas | Jugadores, monedas, servicio, y qué entrada de prueba usa el oráculo |
| Cuadro del oráculo | Qué IRQ es el cuadro y dónde se toma la muestra (ver `ORACULO.md`) |
| Regiones del oráculo | RAM de trabajo, RAM sin la cima de la pila, RAM del Z80, y las de vídeo que apliquen |
| Procedencia | Para cada núcleo o chip: de dónde sale, licencia, versión fijada |

## Compuertas

El orden es fijo. G4 y G5 son independientes entre sí; el resto va en secuencia.

| | Qué se hace | Evidencia | Se acepta cuando |
|---|---|---|---|
| **G0 Ficha** | Ficha, carpeta `juegos/<id>/`, `.gitignore` al día | `git status` limpio; `ficha.md` completa | Los CRC de las ROMs coinciden con MAME y no hay archivos del juego en el repo |
| **G1 CPU y ROM** | Cargador de sets; CPU de `nucleos/` con el bus del juego | Prueba de carga de cada set; pruebas de conformidad de la CPU | CRC y SHA-1 de todos los archivos; la CPU pasa su conformidad con este bus |
| **G2 Arranque** | Intérprete que arranca: E/S, monedas, EEPROM, watchdog, IRQ. **Emisor v1 y script de MAME** | `oraculo.py validar` en los dos volcados; `oraculo.py comparar` | Mismo estado inicial (G2.1) y ciclos medidos contra MAME (G2.2); lo que difiere está explicado |
| **G3 Recompilación** | Generador de código; mismo contrato de IRQ que el intérprete | Corrida de prueba con otra semilla: 0 instrucciones interpretadas. Intérprete y recompilado: volcados iguales | Volcados v1 idénticos (o diferencias explicadas) y misma regla para aceptar la IRQ |
| **G4 Vídeo** | Chips de vídeo, paleta, sombras | Capturas de MAME contra las propias, píxel a píxel (en Sunset: `tools/mame/captura.lua` y `comparar.py`) | Los cuadros de referencia son idénticos o la diferencia está acotada y anotada |
| **G5 Sonido** | CPU de sonido y chips | Escrituras a chips: `comparar`. Audio: `oraculo.py audio` | Mismas escrituras en orden y valor; audio con correlación y niveles dentro de lo medido en Sunset (mediana 0,96; nivel 1,01) |
| **G6 Partida** | Todos los sets, jugadores, récords | Corrida larga con entrada de prueba sin reinicios del watchdog | Cada set arranca con su EEPROM y el primer nivel se puede jugar |
| **G7 Cierre** | Guardado de estado, entrada en el launcher, CI, README | CI verde en Linux y Windows; prueba de guardar y cargar | La carga de un estado da lo mismo que seguir sin cargar; el juego aparece en el launcher |

### G2.1: mismo estado inicial (antes de comparar nada)

Es lo primero que se comprueba, como el issue 4 de Simpsons: EEPROM o NVRAM idénticas, interruptores DIP iguales, y las
lecturas de arranque iguales. Si el estado inicial difiere, el resto de la comparación no significa nada.

### G2.2: medir los ciclos contra MAME en cuanto arranca

Con un `install_read_tap` en una dirección que el juego lea mucho (el perro guardián, por ejemplo), se miden los ciclos
entre lecturas consecutivas en MAME y se comparan con la suma de lo que cuenta el modelo propio, bucle por bucle. Un
ciclo de más o de menos por instrucción en un bucle de 300 000 vueltas son 6 fotogramas de desfase (Simpsons, `TST`
extendido). El modelo de ciclos «aproximado» no se acepta sin esta medida.

## Oráculo: lo que cada juego debe emitir

Detalle en [`ORACULO.md`](ORACULO.md). Para que dos juegos nunca queden comparados con criterios distintos:

- **Cuadro** = entrada a la IRQ de la CPU principal, con la muestra tomada con el contexto ya apilado.
- **Una región sin la cima de la pila.** La IRQ entra en puntos distintos del bucle principal y la pila difiere aunque el
  juego esté igual; sin esa región, el hash de toda la RAM falla en cada cuadro (Simpsons: 0 de 3000 cuadros iguales con la
  RAM completa, 98,7 % sin la cima de la pila).
- **Mismos nombres de opciones** en el programa de línea de comandos: `--dump-frames ARCHIVO`, `--dump-samples N`,
  `--set ID`, `--frames N`, `--wav ARCHIVO`, `--nvram ARCHIVO`, y `--mode interp|recomp|validate`. (Sunset usa hoy
  `--recomp` y `--diff`; se alinea en la fase 4.)
- **Mismo orden de salida:** primero se compara el recompilador contra el intérprete del propio juego (debe dar lo mismo) y
  después contra MAME.
- **Determinismo:** dos corridas con la misma entrada dan el mismo archivo.

## Trampas que ya costaron tiempo

1. Un hash de referencia sin anotar sobre qué archivo se calculó (el SHA de Simpsons era del recompilador y con CRLF).
   Los volcados se escriben en binario, con LF, y la ficha guarda el SHA y el comando que lo reproduce.
2. Tomar la muestra en un punto distinto de MAME y del recompilador. El punto de muestra se define antes de escribir
   los emisores.
3. Intérprete y recompilado aceptando la IRQ en puntos distintos (por instrucción contra por bloque): las huellas no
   coinciden aunque el código sea correcto. Se decide en G3 y se prueba en los volcados.
4. Scripts de MAME: guarda los taps en una variable global (el recolector de basura los quita); el tap del vector también
   salta con lecturas de datos de la ROM, así que se filtra por máscara y por PC; con `-sound none` el WAV sale en
   silencio; MAME 0.289 se cuelga con `-seconds_to_run` mayor de 120.
5. Copiar código de MAME «por comodidad». Un port de `k053260.cpp` ya está señalado como pendiente en el plan.
6. Cambiar el modelo de ciclos sin volver a fijar las huellas de referencia: se hace en un PR aparte y se anota.

## ESTADO.md (plantilla)

Un archivo por juego, `juegos/<id>/ESTADO.md`. Una fila por compuerta.

```
| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | ... | | | |
| G1 CPU y ROM | en curso | | | | |
```

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada y aceptada por ti).

## Lo que este flujo todavía no tiene

- `juegos/` y `nucleos/` son nombres propuestos: todavía no existen como carpetas, y la forma exacta (junto con el
  descriptor) se decide en las fases 3 a 5 del plan.
- Una herramienta que rellene la ficha desde `mame -listxml` y otra que compruebe que una carpeta de juego cumple este
  documento. Son las dos piezas que más ayudarían a que el resultado sea siempre congruente.
- Una prueba real con un juego de otra familia de hardware.
