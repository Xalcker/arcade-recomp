# Plan: núcleos compartidos y multi-launcher de arcades

Fases y riesgos del autor. Las mediciones y referencias son del 13 de diciembre de 2026.

## Estado de partida

| Proyecto | Repo | Licencia | CPU y chips |
|---|---|---|---|
| The Simpsons | `simpsons-arcade-recomp` (privado) | Sin LICENSE | CPU principal Konami 053248 (6809, recompilador propio), Z80, YM2151, K053260, K052109, K053246/K053247, K053251 |
| Sunset Riders | `sunsetriders-arcade-recomp` (privado) | MIT | 68000, Z80, YM2151, K053260, protección en 0x1C0800 |
| retrorecomp | público | MIT | Núcleos comunes en `shared/`: 68000 y Z80 |
| SF2Recomp | público | GPL-2.0 | Runtime propio; Musashi (MIT) y ymfm (BSD-3) solo para validar |

Simpsons ya usa el YM2151 de ymfm en el [PR #8](https://github.com/Xalcker/simpsons-arcade-recomp/pull/8), pendiente de fusionar.

## Referencias actuales de Simpsons

- **Volcado por cuadro** (3600 entradas): SHA-256 `6b70328e…`. Es el del volcado del **recompilador**, no el de MAME (el de MAME, `6d736d97…`, es distinto), y se calculó con fines de línea CRLF (ver [`ORACULO.md`](ORACULO.md)). No cambió con el PR #8.
- **Huellas de estado final**: cambian con el PR #8 porque el estado guardado creció de 320 244 a 323 080 bytes.
  - Antes: interp `a5c6f1ca032ae81e`, recomp `17bc313210f66ab3` (600 cuadros); validate `d27a1db9ee609802` (3000 cuadros).
  - Ahora: interp `c48fc5773a70d876`, recomp `6c24ea35587e7b5f` (600 cuadros); validate `7d17257f09b33ad4` (3000 cuadros).
- Interp y recomp siguen dando huellas distintas: [issue #3](https://github.com/Xalcker/simpsons-arcade-recomp/issues/3). Explicado en [`SIMPSONS-DIVERGENCIA.md`](SIMPSONS-DIVERGENCIA.md): la IRQ se acepta por instrucción en el intérprete y por bloque en el recompilado.

## Decisiones (fase 0)

Tomadas el 13 de diciembre de 2026:

1. **Repo:** un monorepo privado (`Xalcker/arcade-recomp`, todavía sin subir a GitHub). Núcleos, launcher y juegos son carpetas del mismo repo. Simpsons y Sunset siguen en sus repos hasta la fase 3.
2. **Nombre:** `arcade-recomp`.
3. **Licencia:** MIT. Nada de lo medido necesita código de SF2Recomp, así que no hace falta GPL. El código de terceros conserva su aviso (ymfm BSD-3-Clause, Musashi MIT).
4. **MAME:** dependencia de desarrollo, versión 0.289 fija, con los scripts en el repo y MAME fuera del repo. No se copia su código.

Sigue abierta:

5. **Versión del K053260** que entra en el núcleo. Primero hay que ver cuál coincide con MAME (fase 2 o 3).

## Medición de núcleos

| Núcleo | Candidato | Licencia | Resultado | Estado |
|---|---|---|---|---|
| Z80 | `retrorecomp/shared` (igual que Sunset) | MIT | 20 semillas × 200 000 instrucciones: iguales, salvo el registro R (+1 en retrorecomp) | Listo |
| 68000 | retrorecomp o Musashi (referencia) | MIT | Bucle y mezcla de registros: mismo estado final. Musashi ≈ 2,7× más rápido en intérprete | Falta validación amplia (SingleStepTests; hace falta permiso para descargarlos) |
| YM2151 | Port de ymfm (`opm.c`) | BSD-3-Clause | Bit a bit igual a ymfm en 300 000 muestras y 3 semillas | Listo; integrado en Simpsons (PR #8) |
| K053260 | Por decidir | Por decidir | Simpsons y Sunset divergen con las mismas escrituras; la causa no está identificada | Bloqueado |

El 68000 es de Sunset, no de Simpsons: la CPU principal de Simpsons es el Konami 053248.

## Fases

| Fase | Qué hace | Terminado cuando |
|---|---|---|
| 0. Decisiones | Nombre, repo, licencia y si MAME es dependencia de desarrollo | Decididas por ti |
| 1. Oráculo | Cerrar o acotar [#1](https://github.com/Xalcker/simpsons-arcade-recomp/issues/1)–[#3](https://github.com/Xalcker/simpsons-arcade-recomp/issues/3) y unificar el formato de volcado en Simpsons y Sunset | Mismo formato en ambos; divergencia de Simpsons explicada. **Hecha** (13 de diciembre de 2026): formato en [`ORACULO.md`](ORACULO.md), comparador en `tools/oraculo/`, explicación en [`SIMPSONS-DIVERGENCIA.md`](SIMPSONS-DIVERGENCIA.md). Pendiente de fusionar: las ramas `oraculo-v1` de Simpsons y Sunset |
| 2. Inventario | Comparar las copias de Z80, 68000, YM2151 y K053260 | Tabla de diferencias y licencias |
| 3. Núcleos | Z80 primero, luego 68000 y luego chips | Ambos juegos compilan con el núcleo compartido y pasan sus pruebas |
| 4. Descriptor | Pasar el mapa de memoria de C a descriptor | Los mismos hashes antes y después del cambio |
| 5. Launcher único | Un solo launcher con registro de paquetes | Simpsons y Sunset se abren desde el mismo launcher |
| 6. Agentes | Pipeline de alta, probado con TMNT como tercer juego | TMNT llega a «aceptado» sin cambios manuales en el recompilador |
| 7. Baja | Quitar un juego sin tocar los núcleos | Quitar un paquete no rompe los demás |

## Riesgos

- Compartir el núcleo de CPU ahorra solo una parte. Hasta ahora, el trabajo grande de Simpsons y Sunset ha sido vídeo, protecciones y tablas de saltos.
- MAME solo sirve como dato y referencia. No se copia su código, como ya quedó en el plan de Sunset.
- Versiones fijadas: cada juego debe apuntar a un commit o tag de la librería. Si no, un cambio en la librería puede romper juegos que ya funcionan.

## Hallazgos de la revisión (13 de diciembre de 2026)

Salen de leer el código de los tres proyectos. No cambian las fases, pero sí lo que hay que decidir y comprobar en cada una.

### 1. Compartir por repos separados tiene costo medido (fase 0)

El `docs/PLAN-ORDEN.md` de retrorecomp midió lo que costó compartir `shared/` por submódulo entre cinco repos:

- 99 fusiones en 6 días movieron el submódulo, y el 84 % traía código en el mismo PR.
- 26 cambios lógicos tocaron 2 o más repos, con 4,4 PR de media cada uno.
- 36 PR (38 %) necesitaron un commit extra para volver a fijar el submódulo.

Por eso pasaron a monorepo. Tu riesgo de «versiones fijadas» es real. La decisión de la fase 0 es monorepo o repos separados con tag fijo, y la segunda opción choca con la convención `<juego>-<plataforma>-recomp`. Matiz: en retrorecomp `shared/` cambiaba mucho; unos núcleos estables (Z80, 68000, ymfm) cambiarían menos.

### 2. El launcher actual no sirve de base tal cual (fase 5)

- `src/app/launcher_win32.c` (1051 líneas) es una ventana Win32 de un solo juego. Su `Config` lleva las acciones, los mods y el `game_set` de Simpsons. La ventana solo se construye en Windows: el único backend de plataforma es `platform_win32.c`.
- Sunset no tiene launcher.
- Alternas entre Windows y macOS, así que el launcher único debe correr en ambos.
- Retrorecomp ya tiene uno: `retrorecomp_gui.py` (GUI web local, solo biblioteca estándar de Python) con `shared/sistemas.json` como registro. Detecta el sistema por la cabecera de la ROM, y los arcades no la tienen. Habría que detectar por nombre y CRC del set de MAME, como ya hace `romsets.def` en Simpsons.
- Un descriptor por juego necesitaría: id, sets de MAME con nombre y CRC (padre y clones), CPU y chips, receta de compilación, y opciones (jugadores, mods).
- Para quien solo quiere jugar: LLVM-MinGW ocupa unos 943 MB descomprimido. Debe instalarse una sola vez y compartirse entre juegos.
- La baja (fase 7) exige que cada paquete deje sus salidas en una carpeta propia, sin archivos versionados ni ROMs.

### 3. Los oráculos de la fase 1 son incompatibles

*Resuelto en la fase 1: ambos juegos emiten el formato v1 de [`ORACULO.md`](ORACULO.md) y los compara `tools/oraculo/oraculo.py`. La tabla describe el estado anterior.*

| | Simpsons | Sunset |
|---|---|---|
| Script de MAME | `tools/mame_frames.lua` | `tools/mame/volcado_cuadros.lua` |
| Qué es un cuadro | Cada entrada a la IRQ de la CPU principal | El cuadro de MAME en curso |
| Hash | FNV-1a de 32 bits de la RAM de trabajo y la del Z80 | Suma Fletcher de 32 bits de RAM, sprites, paleta y Z80 |
| Salida | Líneas `H`, `W` e `I` | `resumen.csv` y `sonido.log` |
| Comparador | `tools/comparar_cuadros.ps1` | `comparar.py` y `comparar_audio.py` |

- Solo Sunset compara audio: `comparar_audio.py` remuestrea a 48 kHz y compara nivel, correlación y espectro. Serviría para cerrar el hueco de audio del PR #8.
- En `Documents\mame-ref` hay un `ref3000.wav` (48 kHz estéreo, unos 50 s, del 12 de diciembre). Es de **Sunset Riders**: contra la grabación actual del recompilador, `oraculo.py audio` da correlación mediana 0,963 y relación de niveles 1,013, las cifras del plan de Sunset.

### 4. El inventario de la fase 2 está incompleto

La fase solo nombra Z80, 68000, YM2151 y K053260. Hay que agregar lo que ambos juegos comparten:

- K052109 (tiles) y K053251 (prioridad).
- Sprites: K053246/K053247 en Simpsons, K053244/K053245 en Sunset (en MAME es el mismo dispositivo).
- EEPROM ER5911 (`eeprom.c` en Simpsons, `eeprom_er5911.c` en Sunset).
- Cargador y verificador de sets (CRC32 en Simpsons; Sunset trae `sha1.c` en `src/common`).
- Guardado de estado y rebobinado, que hoy solo existen en Simpsons.

En Simpsons cada chip de vídeo tiene su archivo; en Sunset no hay archivos por chip de vídeo. Tus propios riesgos dicen que el trabajo grande fue vídeo y protecciones, así que esta parte pesa más que las CPU.

### 5. TMNT como tercer juego es una prueba débil (fase 6)

En MAME, `tmnt2_state` deriva de `ssriders_state`, así que TMNT es de la misma familia que Sunset (protección 053990, ROM de 1 MB). «Sin cambios manuales en el recompilador» sería fácil de cumplir. Un juego de hardware distinto probaría mejor que el pipeline es general.

### Contradicciones y pendientes abiertos

- La cabecera de `ss_k053260.h` de Sunset dice que es un port de `k053260.cpp` de MAME, y el plan de Sunset prohíbe copiar código de MAME.
- `ss_opm.c` de Sunset no tiene el aviso completo de BSD-3-Clause (la copia de Simpsons, `opm.c`, sí).
- El plan de Sunset dice que MAME no está instalado; ya está en `Documents\mame-ref` (0.289).
- El riesgo del YM2151 del plan de Sunset («probar su precisión») quedó resuelto con el PR #8.
- Las huellas de referencia de Simpsons cambiaron con el PR #8: hay que fijarlas de nuevo antes de la fase 4.
- Prueba en máquina limpia sin terminar: [issue #7](https://github.com/Xalcker/simpsons-arcade-recomp/issues/7).

### Estado de las recomendaciones de la revisión

- **Repos, licencia y MAME:** aceptadas el 13 de diciembre de 2026 (ver «Decisiones»).
- **K053260:** sigue abierta; primero ver cuál coincide con MAME.
- **Launcher:** propuesta sin decidir. Basarlo en la GUI web de retrorecomp con un descriptor por juego, en vez de ampliar el Win32 de Simpsons. Se decide en la fase 5.

## Pendientes fuera del plan

- Los arneses de medición están en `scratchpad\bench`, que se borra al limpiar la carpeta temporal. Hay que moverlos al repo de núcleos en la fase 2.
- Simpsons no tiene LICENSE. Hay que darle la misma que al monorepo (MIT) antes de copiar su código.
- Simpsons no modela el bit de ocupado del YM2151; Sunset sí.
- El audio de Simpsons con el YM2151 nuevo no está comparado con MAME.
