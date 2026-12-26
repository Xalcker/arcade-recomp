# K053246/K053247 común: procedencia

Los chips de sprites con zoom Konami K053246 + K053247, hechos núcleo común el 23 de diciembre de 2026 al dar de alta X-Men.

## De dónde sale

`juegos/simpsons/src/video/k053247.c` (de `Xalcker/simpsons-arcade-recomp`, mismo titular), con la función de sprites sacada
a un parámetro.

## Licencia

**MIT**, la de este repo (`Copyright (c) 2026 Xalcker`). Escrito sin copiar código de MAME
(`src/devices/video/k053246_k053247_k055673.cpp`, BSD-3-Clause, como referencia de comportamiento).

## Qué pone el juego

La función de sprites (como el `sprite_callback` de MAME): con el atributo del sprite, la máscara de prioridad y el color.

## El zoom

El píxel de un sprite con zoom se toma como en MAME: paso de 16.16 truncado y, volteado, los mismos puntos al revés. Hasta el 26 de
diciembre de 2026 Simpsons usaba otra cuenta, la que traía de su repo.

## Quién lo usa

Simpsons (`juegos/simpsons/`) y X-Men (`juegos/xmen/`). La placa konami-tmnt2 usa el K053244/K053245, que es otro chip y
sigue en `placas/konami-tmnt2/`.

## Comprobado

El 23 de diciembre de 2026, al pasarlo a `nucleos/`, las salidas de Simpsons fueron las mismas byte a byte antes y después.
