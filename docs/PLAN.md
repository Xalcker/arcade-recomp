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
(2) el sonido no suena todavía: el YM2151 solo tiene temporizadores, sin voces, y el K053260 no tiene sus muestras (F5);
(3) el Z80 recibe NMI del K053260 solo cuando el programa del juego la reconoce (2 veces en 3000 cuadros). Lo modelo como
MAME, pero no lo he verificado contra hardware.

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
