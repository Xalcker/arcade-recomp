/*
 * Lo que comparten los programas sin ventana de la placa (tmnt2run, ssrun): las capturas PNG, el audio WAV, las variantes de
 * atenuado y sombra forzadas, la traza del intérprete y la comparación cuadro a cuadro entre el intérprete y el código
 * recompilado. Cada programa pone sus opciones y su entrada de prueba, que están repetidas en sus scripts de mame/.
 */
#ifndef KT2_DIAG_H
#define KT2_DIAG_H

#include "kt2.h"
#include "kt2_video.h"

/* --wav: estéreo de 16 bits a KT2_AUD_FRECUENCIA Hz. kt2_wav_abrir devuelve 0 si va bien (o si ruta es NULL); kt2_wav_cuadro
 * pasa al archivo el audio del último cuadro, y kt2_wav_cerrar cierra la cabecera y dice cuántas muestras quedaron */
int  kt2_wav_abrir(const char *ruta);
void kt2_wav_cuadro(Kt2 *g);
void kt2_wav_cerrar(void);

/* --png: cada `cada` cuadros, la imagen del cuadro k (ya corrido) en carpeta/cuadro_<k + 1>.png, y sus píxeles en sombra, en
 * resalte y con atenuado. Sin carpeta o sin renderizador no hace nada */
void kt2_foto(Kt2Video *vid, const char *carpeta, long cada, long k, unsigned *no_impl);

/* --variantes: del cuadro 1500, 36 combinaciones de atenuado y sombra de 10 cuadros cada una (la misma tabla está en
 * mame/variantes.lua) */
void kt2_variante(Kt2Video *vid, long cuadro);

/* Escribe la traza de código del intérprete, una línea «BB:DDDDDD» por palabra de ROM que ejecutó (BB es la ventana de
 * 512 KB). t: KT2_ROM_TAM / 2 entradas, como g->trace. 0 si va bien */
int kt2_escribir_traza(const char *ruta, const u32 *t);

/* Lo que tiene que ser igual en las dos corridas, cuadro a cuadro. NULL si lo es; si no, qué difiere */
const char *kt2_comparar(const Kt2 *a, const Kt2 *b);
/* Lo que solo tiene un juego: lo define su programa */
const char *kt2_comparar_juego(const Kt2 *a, const Kt2 *b);

#endif
