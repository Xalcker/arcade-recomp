# K053251 común: procedencia

El codificador de prioridades Konami K053251, hecho núcleo común el 23 de diciembre de 2026.

## De dónde sale

`juegos/simpsons/src/video/k053247.c` (de `Xalcker/simpsons-arcade-recomp`) y `placas/konami-tmnt2/src/kt2_video.c` (bases de
color, prioridades y el orden de las tres capas, `konami_sortlayers3`), los dos del mismo titular.

## Licencia

**MIT**, la de este repo (`Copyright (c) 2026 Xalcker`). Escrito sin copiar código de MAME
(`src/devices/video/k053251.cpp`, BSD-3-Clause, como referencia de comportamiento).

## Quién lo usa

Simpsons, la placa konami-tmnt2 (TMNT2 y Sunset Riders) y X-Men. La mezcla de capas y sprites la pone cada juego.
