/*
 * El LSPC de Neo Geo: la VRAM, los sprites, la capa fija y la paleta (neogeo_spr.cpp y neogeo_v.cpp de MAME 0.289).
 *
 * El vídeo va línea por línea, como en MAME: al empezar cada una dibuja la anterior con lo que hay en ese momento y arma la lista de los
 * sprites de la que empieza, que queda escrita en la VRAM. Aquí no se programa nada por línea: neogeo_video_hasta hace las que falten y
 * se llama antes de que la CPU lea o cambie algo que el vídeo mira, y al cerrar el cuadro.
 */
#ifndef NEOGEO_VIDEO_H
#define NEOGEO_VIDEO_H

#include "neogeo.h"

/* Encendido: VRAM y registros a cero */
void neogeo_video_encender(Neogeo *g);
/* Reinicio de la placa: la lista de sprites se vuelve a armar desde la siguiente línea 0 */
void neogeo_video_reiniciar(Neogeo *g);

/* Las líneas que empiezan hasta el ciclo dado, inclusive */
void neogeo_video_hasta(Neogeo *g, u64 ciclo);

/* Los registros que comparten la CPU y el vídeo; `ciclo`, el del acceso. La dirección de la VRAM lee de inmediato a un búfer, que es lo
 * que devuelve la lectura; la escritura avanza la dirección con el módulo */
u16 neogeo_vram_leer(Neogeo *g, u64 ciclo);
void neogeo_vram_direccion(Neogeo *g, u64 ciclo, u16 dato);
void neogeo_vram_escribir(Neogeo *g, u64 ciclo, u16 dato);
/* El registro de 0x3C0006: el contador vertical y los tres bits bajos de la animación */
u16 neogeo_video_contador(Neogeo *g, u64 ciclo);

/* La imagen del último cuadro dibujado, RGB de NG_ANCHO x NG_ALTO */
const u8 *neogeo_video_imagen(const Neogeo *g);

#endif
