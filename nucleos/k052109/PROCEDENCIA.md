# K052109 común: procedencia

El generador de tilemaps Konami K052109 + K051962 de arcade-recomp, hecho núcleo común el 23 de diciembre de 2026 al dar de
alta X-Men: hasta entonces había dos implementaciones, la de Simpsons y la de la placa konami-tmnt2 (TMNT2 y Sunset Riders).

## De dónde sale

- `juegos/simpsons/src/video/k052109.c` (que venía de `Xalcker/simpsons-arcade-recomp`, mismo titular): registros, RAM, lectura
  de la ROM de tiles, scroll y dibujo.
- `placas/konami-tmnt2/src/kt2_video.c` (de este repo, que partía de `ss_video.c` de Sunset Riders): el dibujo con el scroll y
  los tiles tomados en momentos distintos.

## Licencia

**MIT**, la de este repo (`Copyright (c) 2026 Xalcker`). Escrito sin copiar código de MAME: sigue el comportamiento de
`src/devices/video/k052109.cpp` (BSD-3-Clause) y se compara con las imágenes de MAME en cada juego que lo usa.

## Qué pone el juego

La función de tiles (como el `tile_callback` de MAME): con la capa, el banco, el color y el byte bajo del código, da el código
del tile y su número de color. La sombra de escrituras de la pantalla ancha es de Simpsons (`juegos/simpsons/src/video/chips.c`).

X-Men tiene además RAM de vídeo extra (0x4000-0x57FF) con el byte alto del código de cada tile: la vista lo recibe en
`codigo_alto` (NULL en los demás juegos).

## Qué no modela

El scroll por filas y columnas a la vez se dibuja como lo hacía Simpsons; la placa konami-tmnt2 lo cuenta como función sin
dibujar y aplica solo el de filas. El volteo horizontal de cada tile no está.

## Quién lo usa

- **Simpsons** (`juegos/simpsons/`).
- **konami-tmnt2** (`placas/konami-tmnt2/src/kt2_video.c`): TMNT2 y Sunset Riders.
- **X-Men** (`juegos/xmen/`).

## Comprobado

El 23 de diciembre de 2026, al pasarlo a `nucleos/`, las salidas de Simpsons, TMNT2 y Sunset Riders (imágenes, audio, huellas y
estados de corridas largas) fueron las mismas byte a byte antes y después.
