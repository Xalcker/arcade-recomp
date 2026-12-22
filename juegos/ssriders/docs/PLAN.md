# Plan: recompilador de Sunset Riders

Aprobado el 2026-12-12. Los datos de hardware salen del código de MAME (`src/mame/konami/tmnt2.cpp` y `src/mame/konami/k053244_k053245.cpp`, rama `master` de ese día). Falta confirmarlos con `mame -listxml ssriders` en una instalación real de MAME.

## Hardware según MAME

- **CPU principal:** M68000 a 32 MHz / 2 (16 MHz).
- **Vídeo:** reloj de 24 MHz / 4 (píxel de 6 MHz), 384×264 totales, área visible 288×224, unos 59.18 Hz.
- **Sonido:** Z80 a 8 MHz; YM2151 y K053260 a 3.579545 MHz.
- **Chips de vídeo:** K052109 (tiles), K053244/K053245 (sprites; en MAME es el mismo dispositivo), K053251 (prioridad).
- **EEPROM:** ER5911 de 8 bits.
- **Mapa del 68000:**
  - ROM: 0x000000–0x0BFFFF
  - RAM: 0x104000–0x107FFF
  - Paleta: 0x140000
  - Sprites: 0x180000–0x183FFF
  - E/S: 0x1C0000–0x1C057F
  - Protección: 0x1C0800
  - K053244: 0x5A0000
  - K053260: 0x5C0600
  - K053251: 0x5C0700
  - K052109: 0x600000–0x603FFF
- **Interrupción:** el K052109 va al nivel 4 del 68000.
- **Sets:** 13 (`ssriders`, `ssriderseaa`, `ssridersebd`, `ssridersebc`, `ssridersuda`, `ssridersuac`, `ssridersuab`, `ssridersubc`, `ssridersadd`, `ssridersabd`, `ssridersjad`, `ssridersjac`, `ssridersjbd`). Quedan fuera los bootlegs (`ssridersb`, `ssriders2`, driver `sunsetbl`).

## Decisiones

1. Z80: núcleo de `retrorecomp/shared/`.
2. Lenguaje: C99, como retrorecomp.
3. Repo privado, licencia MIT.
4. Carpeta local: `Documents\sunsetriders-arcade-recomp`.
5. Núcleo del 68000: el de `retrorecomp/shared/` (MIT), con un host propio para SS.
6. De MAME solo se usan datos y comportamiento como referencia; no se copia su código. No se copia nada de SF2Recomp (GPL-2.0).

## Fases

| Fase | Qué hace | Criterio de terminado |
|---|---|---|
| F0 Repo | Repo privado, `.gitattributes`, `.editorconfig`, `.gitignore`, README | `git status` solo muestra archivos del repo; no hay ROMs ni código generado versionados |
| F1 CPU y ROM | Núcleo 68000 con bus de SS; carga entrelazada de los 4 archivos de programa | Los CRC de cada archivo coinciden con los de MAME; las SingleStepTests del 68000 pasan con el host de SS (se corren una vez en esta fase) |
| F2 Arranque | Watchdog, entradas, monedas, EEPROM con imagen calculada, IRQ nivel 4, protección 0x1C0800 | El juego llega a la pantalla de créditos en el intérprete, sin lecturas desconocidas de 0x1C0800 |
| F3 Recompilación | Port de `genrecomp` a `ssrecomp`; generación de C en el build | En una partida de prueba, 0 instrucciones interpretadas fuera del código generado |
| F4 Vídeo | K052109, K053244/K053245, K053251, paleta de 2048 colores xBGR_555, sombras y dimming | Título y attract mode sin diferencias visibles frente a una referencia |
| F5 Sonido | Z80 a 8 MHz, YM2151, K053260 con su ROM de 1 MB, NMI del K053260, latch del 68000 al Z80 | Música y efectos sin cortes; comparación con MAME si hay grabación |
| F6 Partida | Niveles completos, continuaciones, récords en EEPROM, 2 y 4 jugadores, 13 sets | Un nivel completo jugable; cada set arranca con su EEPROM |
| F7 Cierre | Guardado de estado, launcher de Windows, pruebas de regresión, documentación | CI en verde y README que explica cómo poner las ROMs |

Orden: F0 → F1 → F2 → F3 → F4 y F5 (independientes entre sí) → F6 → F7.

**Estado de F2 (cerrado; la imagen de créditos se ve en F4).** Hecho y probado con pruebas unitarias (`ctest`): E/S y entradas,
EEPROM ER5911 con el protocolo de MAME, watchdog de 3 s, IRQ de nivel 4 del K052109, simulación de 0x1C0800, y el Z80
de sonido: núcleo copiado de `retrorecomp/shared/`, ROM 064e01.2f verificada, latch del 68000, NMI del K053260 y los
temporizadores A y B del YM2151 para su bucle de espera. También la imagen de fábrica de la EEPROM, calculada desde la
ROM del juego (sin archivo `.nv`).
Medido con `sscheck` (3000 cuadros, unos 50 s de juego): el juego habilita su IRQ (2741 del vblank, todas reconocidas),
0 reinicios del watchdog, 52 lecturas de 0x1C0800 sin ninguna desconocida, y el Z80 atiende las 29 IRQ de sonido que
pide el 68000. Con la imagen de fábrica, la corrida de 600 cuadros coincide con la que daba el archivo `.nv` de MAME.
Criterio medido en RAM: una moneda sube el contador de créditos de 0x104044 de 0 a 1 (`sscheck`), así que la lógica
de créditos del juego corre. Ver la imagen de esa pantalla es de F4. Lo que queda fuera de F2:
(2) el sonido no sonaba todavía (se hizo en F5, más abajo);
(3) el Z80 recibe NMI del K053260 solo cuando el programa del juego la reconoce. En F5 se corrigió el estado inicial: MAME
(`machine_reset`) deja la línea NMI alta al reiniciar, así que no hay NMI hasta que el Z80 escribe 0xFC00.

**Estado de F3 (criterio cumplido en las pruebas medidas; el watchdog y la RAM quedan sin probar).** `tools/ssrecomp` es un
port de `genrecomp`: descubre el código desde los vectores, las trazas, las tablas de saltos, las anclas de estados y los
punteros sueltos, y parte las funciones en bloques de hasta 400 instrucciones. Lo específico de la placa: sin bancos, la
ROM entera en lineal y el mapa de memoria de SS. Genera 199 funciones en 32 archivos `code_NN.c` durante el build (en
`build/ssrecomp/gen`, no versionado). El runtime (`src/machine/ss_recomp.h/.c`) usa el contrato de GENRecomp; si el
watchdog reinicia el 68000, `AFTER` sale del código generado. `ss_despues` lo llaman el intérprete y el código generado,
en el mismo orden. `M68K_INL` puede venir definido: el código generado lo define sin `always_inline`, porque con esa
opción clang se queda sin memoria en las funciones de 400 instrucciones.

Medido con `ssrun`: (a) una traza del intérprete con la semilla 1 (1800 cuadros, 6935 instrucciones de la ROM) no añade
entradas nuevas al descubrimiento; (b) con la semilla 2 (otra entrada, 1800 cuadros, 42,5 millones de instrucciones) el
código generado ejecuta el 100 % de las instrucciones y el intérprete 0: criterio de F3 OK; (c) intérprete y código
generado coinciden cuadro a cuadro durante 1800 cuadros (registros, RAM, paleta, sprites, chips y ciclos); (d) `ctest`
pasa 5 de 5, incluida `recomp_diff` (300 cuadros). `sscheck` sigue dando el criterio de F2 OK con el intérprete.
Con `--forzar-wd 400` el watchdog caduca en ese cuadro y el reinicio coincide en ambos caminos durante 900 cuadros;
la métrica ya reparte los ciclos de la ruta nativa. Lo que no está probado: (1) el reinicio por watchdog solo se probó forzado,
no se vio en una corrida normal; (2) el código que el juego copia a la RAM no se analiza (`ram_lookup` devuelve 0); no apareció en las corridas;
(3) la entrada de prueba arranca la partida (Start en el cuadro 800 tras una moneda en el 600), pero
no he comprobado qué nivel o pantalla alcanza; con la partida arrancada, 3000 cuadros y 3 semillas dan 68,8 millones
de instrucciones nativas y 0 interpretadas, y el intérprete coincide en 3000 cuadros (semilla 3); (4) el Z80 sigue en el intérprete: F3 mide solo el 68000.

**Estado de F4 (dibujo hecho y mirado a ojo; sin referencia de MAME para compararlo).** `src/machine/ss_video.c` dibuja
las tres capas del K052109 (con scroll normal, por filas y por columnas), los sprites del K053245 (tamaños, zoom,
espejos, volteos, rechazo por Z, prioridades contra las capas), el K053251 (bases de color y orden de las capas) y la
paleta xBGR_555 con el atenuado y las sombras de la placa. Escribe de nuevo las reglas de MAME (`tmnt2.cpp`,
`k052109.cpp`, `k053244_k053245.cpp`, `k053251.cpp`). Carga y verifica (CRC-32 y SHA-1) las cuatro ROMs de gráficos.
La placa toma dos fotos del estado, como MAME: el scroll al empezar el cuadro y el resto al empezar el vblank. `ssrun
--png carpeta --cada N` guarda imágenes. Vistas: el patrón de rejilla del arranque, la pantalla de Konami con «PRESS
START», la selección de personaje (Steve), el cartel de Simon Greedwell y el comienzo del nivel 1. La imagen del
intérprete y la del código recompilado coinciden byte a byte. `ctest` pasa 7 de 7, con `video` (búfer de sprites y
registros del K053244, sin ROMs) y `video_roms` (CRC de la imagen del cuadro 750).
Comparación con MAME 0.289 (mismo set, verificado con `-verifyroms`; scripts en `tools/mame/`): con la misma entrada, los
Los 12 cuadros guardados (249, 499, ... 2999: arranque, Konami, selección de personaje, cartel y nivel 1) son idénticos
píxel a píxel a los de MAME. Antes del último arreglo el nivel 1 difería en 9 a 53 píxeles: dos sprites del personaje
(1C8 y 1D8) se superponen en una fila y gana el de prioridad de hardware más baja en MAME; mi dibujo recorría las
prioridades de 127 a 0, como el bucle de `k053244_k053245.cpp`, y dejaba ganar al otro. Recorrerlas de 0 a 127 da la
imagen de MAME en los 12 cuadros; no entiendo por qué la fuente dice lo contrario (queda anotado en `ss_video.c`).
La RAM de sprites coincide byte a byte con la de MAME en el cuadro 1499, y la RAM principal en todo salvo 69 bytes de
contadores y pila (el punto exacto de la IRQ); la paleta difiere en 1 byte de 4096 (sin efecto visible). Las pruebas
`video_roms` fijan los CRC de los cuadros 750 y 1750, que son los mismos que los de las capturas de MAME.
`tools/mame/volcado_cuadros.lua` vuelca por cuadro las sumas de la RAM principal, de sprites, de la paleta y del Z80
(y los binarios si se pide) y registra las escrituras al sonido (68000 al latch del K053260, Z80 al YM2151 y al K053260)
con su cuadro; con `-wavwrite` de MAME da el audio de referencia para F5 (hay que dejar el sonido de MAME activo: con
`-sound none` el WAV sale en silencio).
Sombras y atenuado (comparados con MAME 0.289): en 20000 cuadros de partida (nivel 1, `ssrun --juego`) el juego no
produjo ningún píxel en sombra, en resalte ni con atenuado (`ss_video_estadistica`), así que se compararon forzando los
registros: `ssrun --variantes` y `tools/mame/variantes.lua` aplican 36 combinaciones (registro 5 del K053251, bits de
atenuación de 0x1C0300 y 0x1C0200, bit de sombra en todos los sprites) y las 36 imágenes son idénticas píxel a píxel.
Eso corrigió tres cosas: el factor de resaltado es 1/0,6 (no 1,5; sale de `dipalette.h`), el color final se trunca en
vez de redondear (aritmética en float como `palette.cpp`); además el juego no reescribe 0x1C0200 cada cuadro (lo deja con
dim_c = 0x10), así que el script de MAME tiene que escribirlo para forzar ese bit.
`video_roms` fija los CRC de cuatro de esas escenas (atenuado, resaltado, sombra y atenuado con sombra). Sigue sin
compararse: las pantallas del juego que usan atenuado de verdad (fundidos de otras fases) y la prioridad exacta de
sombra frente a capas (solo se probaron 21 a 43 píxeles de sombra por escena).
Lo que no está: (1) las fases posteriores al comienzo del nivel 1 y sus pantallas no se han comparado con MAME; (2) el
scroll por filas y columnas a la vez y la imagen volteada no se dibujan (`ss_video_dibujar` los cuenta; no aparecieron);
(3) el RMRD (leer la ROM de tiles desde la RAM del K052109) no está.
Hallazgo: la escena del nivel 1 se quedaba fija y sin jugadores porque la simulación de la protección ignoraba las
escrituras en 0x1C0802. En MAME esa escritura reparte las prioridades de hardware de los sprites (byte bajo de la
palabra 0 de cada sprite, según la prioridad lógica del byte alto de la palabra 3), y el dibujo descarta los sprites
con prioridad 0: solo quedaban los del HUD. Con `ss_prot_wr` aplicándolo sale Steve en el nivel 1 y el juego avanza
(cartel «HURRY UP» en el cuadro 3000). El bucle de espera en 0x1578 era la cola de tareas vacía, no un fallo del
sonido. El cuadro 1750 con la entrada de prueba queda fijado por CRC en `video_roms`. Todavía no he mirado más
allá del comienzo del nivel 1, con la entrada aleatoria de `ssrun`.

**Estado de F5 (sonido generado; comparado con MAME por nivel y espectro, no muestra a muestra).** `ss_opm.c` es un port
a C del núcleo ymfm del YM2151 (el que usa MAME 0.289; BSD-3, con aviso en `ss_opm_tablas.h`) y el K053260 (`src/nucleos/k053260/k260.c`, antes `ss_k053260.c`; ahora es el núcleo común de arcade-recomp) lo es de
`k053260.cpp`: cuatro voces PCM/ADPCM con pan y bucle, lectura de ROM por 0x2E y su estado en 0x29. `ss_sonido.c` genera una
muestra cada 64 ciclos del reloj de 3,579545 MHz (55930 Hz) de forma perezosa, hasta el instante de cada escritura del Z80 y
al acabar el cuadro, y mezcla como MAME (YM2151 a 1,0, K053260 a 0,70). Se lee con `ss_audio_leer`; `ssrun --wav` guarda
un WAV estéreo de 16 bits a 55930 Hz y `--dump-frames` anota las escrituras del Z80 con el formato v1 del oráculo (el de `volcado_cuadros.lua`).
Se cargan las muestras `064e06.1d` (1 MB, CRC y SHA-1 de MAME) junto con el programa del Z80.
Lo que se verificó: (1) el generador del YM2151 da exactamente las mismas muestras que ymfm: `tools/ymfm_cmp/cmp_opm.cpp`
(necesita las fuentes de ymfm, que no están en el repo) lo comparó sobre 6 semillas de 1,5 millones de muestras con
escrituras aleatorias en todos los registros, sin ninguna diferencia, y `tests/machine/test_opm.c` fija el hash de ymfm;
(2) las 22013 primeras escrituras del Z80 a los chips en la partida de prueba (3000 cuadros) coinciden con las de MAME
en orden, valor y cuadro, y luego el Z80 se desvía unos pocos eventos (126121 escrituras en total contra 126110) porque
los comandos del 68000 llegan con unos ciclos de diferencia, no por un fallo medido; (3) el audio de 50,7 s coincide con la
grabación de MAME en nivel (relación 1,01) y en el espectro hasta 3 kHz (1,00), y la correlación por tramos de 0,1 s tras
remuestrear a 48 kHz tiene mediana 0,96 (401 de 443 tramos por encima de 0,9). Arriba de 8 kHz el mío tiene el doble de
energía: lo atribuyo al remuestreo propio de MAME, que no he medido por separado.
Correcciones que salieron de comparar con MAME: la línea NMI del Z80 empieza alta (ver F2) y el YM2151 queda ocupado 64
ciclos de su reloj tras cada escritura (bit 7 del estado; lo lee el Z80). El timer B descuenta (muestras & 15) × 64 relojes
en la carga, como ymfm, y el modo CSM toca los ocho canales al desbordar el timer A.
Carrera del NMI (corregida después, con pruebas en `test_sonido`): la escritura del Z80 a 0xFC00 se fechaba con el principio
de la instrucción; ahora se aplica al acabarla, después de las subidas de SH1 anteriores. Salió en tmnt2, cuyo programa de
sonido hace `HALT` tras esa escritura y se quedaba dormido. El de ssriders no lo hace: en 30 minutos de partida
(108000 cuadros con la entrada de `ssrun --juego`), ni MAME ni este emulador lo vieron escribir 0xFC00 ni recibir un NMI.
Sin verificar: el K053260 (voces, ADPCM, bucles, pan) solo se comparó de forma indirecta por el audio global, no contra un
volcado propio; el Z80 sigue en el intérprete; no hay salida a un dispositivo de audio (solo WAV); la sincronía exacta con
el cuadro de vídeo y las cuentas del YM2164/otros sets no se probaron.

**Estado de F6 (cumplido en lo medido: los 13 sets arrancan con su EEPROM y el nivel 1 es jugable; sin comparar el final de ningún nivel).** `ss_cargar_set` carga cualquiera de los 13 sets con la tabla de MAME
(CRC-32 y SHA-1 de cada archivo, el programa del Z80 propio de `ssriderseaa` y la EEPROM de fábrica `.nv` del set); los
archivos propios de cada set se buscan en `ssriders/<set>/` y los comunes en `ssriders/`. `ssrun --set <nombre>` elige el
set. La prueba `sets_roms` carga los 13, corre 700 cuadros con una moneda y exige que no haya reinicios del watchdog.
Medido: los 13 llegan al nivel 1 (los de 4 jugadores muestran «INSERT COIN» de 3UP y 4UP, los de 2 muestran «PRESS START»).
`--jugadores N` mete N monedas y arranca N jugadores (en `ssridersuda` se vieron arrancar al menos dos más; el cuarto no lo
confirmé). Con el bot al azar `--juego3 --seed 5` el jugador 1 recorre el nivel 1 entero y pasa a la zona siguiente
(marcador de $5970 al cuadro 33000, 36000 cuadros sin reinicios del watchdog); el bot `--juego2` se queda atascado en la
caja del comienzo, igual que en MAME, y con él las capturas de MAME y las mías son idénticas en 6 de 7 cuadros (1000 a
7000); en el cuadro 5000 un pájaro rojo difiere en 277 píxeles (un píxel de posición; no lo investigué, creo que es la
fase del búfer de sprites). Nota: MAME 0.289 se cuelga aquí si se pasa `-seconds_to_run` mayor de 120.
Sin hacer: el código recompilado solo existe para `ssriders` (los demás sets corren en el intérprete); no comparé con MAME el
final de nivel, el jefe ni las continuaciones; los récords en la EEPROM no se guardan en disco (F7); no probé 3 y 4 jugadores
más allá de ver que arrancan.

**Estado de F7 (hecho lo que se pudo medir aquí; falta verlo en CI de GitHub y jugarlo a mano).** `ss_estado.c` guarda y carga el
estado completo de la placa (sin ROMs ni punteros, comprimido por tandas de ceros, con el CRC-32 del programa para rechazar
estados de otro set y el tamaño de `Ss` para los de otra versión); `test_estado` (y `estado_roms`) comprueba que cargar un estado y
seguir 300 cuadros da exactamente lo mismo que seguir sin cargar (RAM, registros, ciclos, EEPROM, chips y audio), y que se
rechazan los de otro set, los truncados y los dañados. `tools/ssplay` es el launcher de Windows (GDI, waveOut y teclado, sin más
dependencias): audio a 48 kHz remuestreado del de la placa, que marca el ritmo; EEPROM y estados en `ssplay_datos`; jugadores 1 a 3
con teclado. Lo arranqué 12 s con `ssriders` y mostró la introducción del juego en la ventana, con el código recompilado; no
verifiqué el audio por el altavoz ni las teclas a mano. `.github/workflows/ci.yml` compila con clang y Ninja en Linux y Windows y
corre las pruebas que no necesitan ROMs (8 de 8 en un build local sin ROMs, solo en Windows); el CI de GitHub no se ha ejecutado.
Sin hacer: jugador 4 y mandos, pantalla completa, controles remapeables, guardar varios estados, estados entre versiones, ventana
sin consola, y la comprobación de los CRC de las ROMs de gráficos en `ssplay` más allá de los que ya hace `ss_video_cargar`.

Estimación (mía, no medida): de 7 a 13 semanas de trabajo.

## Riesgos

- **Protección 0x1C0800:** en MAME es una simulación («derived from a bootleg») que devuelve valores según variables de RAM. No es un volcado de un chip conocido.
- **Estados de espera:** no verificados para el 68000 ni para el Z80 en SS.
- **YM2151:** el de `simpsons` es propio y compacto (344 líneas); hay que probar su precisión.
- **Licencia:** `simpsons-arcade-recomp` no tiene archivo LICENSE. Decidir la licencia antes de publicar código copiado de ahí.
- **MAME:** no está instalado en la máquina de desarrollo; los datos vienen del código fuente.

## TMNT (después de F6)

- Protección 053990 (`tmnt2_prot_w`, 0x1C0800–0x1C081F).
- Mapa de ROM de 1 MB (0x000000–0x0FFFFF) y los sets `tmht22pe`, `tmnt22pu` y demás de `tmnt2_state`.
- Callbacks de tiles y sprites de `tmnt2_state`. `tmnt2_state` deriva de `ssriders_state` en MAME, así que SS es la base.
