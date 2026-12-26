/*
 * Vídeo de la placa konami-tmnt2: K052109 (tres capas de tiles de 8x8), K053244/K053245 (sprites), K053251 (prioridad y bases
 * de color) y la paleta xBGR_555 de 2048 colores, con las sombras y la atenuación de la placa. El comportamiento sale de MAME
 * (tmnt2.cpp, k052109.cpp, k053244_k053245.cpp y k053251.cpp), escrito de nuevo sin copiar su código; los dos juegos
 * comparten el vídeo (el estado de TMNT2 en MAME hereda del de Sunset Riders: mismos callbacks, misma mezcla y misma
 * atenuación).
 *
 * La imagen visible mide KT2_ANCHO x 224 (de las 384 x 264 de la placa, desde la columna KT2_X0 y las líneas 16-239). Como en
 * MAME, el scroll de las capas es el que había al empezar el cuadro (el K052109 lo actualiza al terminar el vblank). Los tiles son
 * los que hay cuando el haz termina cada línea; los sprites y las prioridades, los que hay la siguiente vez que cambia un tile (que
 * es cuando MAME dibuja las líneas ya terminadas) o al empezar el vblank, y la paleta, la del vblank para toda la imagen. Para dibujar solo las imágenes que se piden, se guarda el estado al empezar el
 * cuadro y los cambios que hace el juego, con la línea por la que va el haz.
 */
#ifndef KT2_VIDEO_H
#define KT2_VIDEO_H

#include <stddef.h>

#include "kt2.h"

#define KT2_ALTO  224

typedef struct Kt2Video Kt2Video;

/* Reserva el renderizador y lo deja sin gráficos; hay que llamar a kt2_video_cargar. NULL si no hay memoria. */
Kt2Video *kt2_video_nuevo(void);
void        kt2_video_libre(Kt2Video *v);

/* Carga y decodifica las ROM de gráficos del set (kt2_cargar_graficos: tamaño, CRC-32 y SHA-1 de MAME). 0 si todo coincide;
 * si no, 1 y un mensaje. */
int kt2_video_cargar(Kt2Video *v, const char *carpeta, const char *set, char *err, size_t errn);

/* Las llama la placa si g->video no es NULL: al empezar el cuadro y al empezar el vblank */
void kt2_video_inicio_cuadro(Kt2 *g);
void kt2_video_vblank(Kt2 *g);
/* Y con la escritura del 68000 en curso, si cambia algo que se ve: qué, en qué posición y el valor nuevo */
enum { KT2_VE_TILES, KT2_VE_SPRITES, KT2_VE_K053244, KT2_VE_K053251, KT2_VE_1C0200, KT2_VE_1C0300 };
void kt2_video_cambio(Kt2 *g, int que, u32 i, u16 dato);
#define KT2_VE(g, que, i, dato) do { if ((g)->video) kt2_video_cambio(g, que, i, dato); } while (0)

/* Dibuja el último cuadro en rgb (KT2_ANCHO x KT2_ALTO x 3 bytes, filas de arriba abajo). 0 si no hay foto
 * todavía. Cuenta en *no_implementado los usos de funciones que aún no se dibujan (scroll por filas y columnas a la vez, imagen
 * volteada), si no es NULL. */
int kt2_video_dibujar(Kt2Video *v, u8 *rgb, unsigned *no_implementado);

/* Estadística de la última imagen dibujada: píxeles en sombra, píxeles en resalte y píxeles con atenuado */
void kt2_video_estadistica(const Kt2Video *v, unsigned *sombra, unsigned *resalte, unsigned *atenuado);

/* Solo para pruebas: al dibujar, sustituye el valor de la atenuación (0x1C0300 bits 4-6), el de 0x1C0200 bits 3-4,
 * el registro 5 del K053251 y, si sombra != 0, pone el bit de sombra (0x80 de la palabra 6) en todos los sprites. Sirve para comparar
 * con MAME escenas que el juego no produce en la corrida de prueba. */
void kt2_video_forzar(Kt2Video *v, int activo, int dim_v, int dim_c, int enable, int sombra);

/* Las ROM decodificadas (solo para pruebas): tiles de 8x8 y sprites de 16x16, un píxel de 4 bits por byte */
const u8 *kt2_video_tiles(const Kt2Video *v, size_t *n);
const u8 *kt2_video_sprites(const Kt2Video *v, size_t *n);

#endif
