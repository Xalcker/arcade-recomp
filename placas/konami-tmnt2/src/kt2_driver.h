/*
 * El driver de la placa konami-tmnt2 para la ventana común (frontal/arcade_juego.h). Es el mismo para sus juegos: cada
 * juegos/<id>/driver.c solo pone KT2_ARCADE_JUEGO. Aquí no hay ventana, teclas ni archivos de datos.
 */
#ifndef KT2_DRIVER_H
#define KT2_DRIVER_H

#include "arcade_juego.h"
#include "kt2.h"
#include "kt2_video.h"

/* El set del código recompilado (lo define placas/konami-tmnt2/kt2.cmake), o el padre si no lo hay */
#ifndef KT2_SET_RECOMP
#define KT2_SET_RECOMP KT2_ID
#endif

void *kt2_drv_abrir(const char *roms, const char *set, int interprete, char *err, size_t errn);
void kt2_drv_cerrar(void *m);
int kt2_drv_recompilado(const void *m);
void kt2_drv_encender(void *m, const uint8_t *nv, size_t n);
void kt2_drv_reiniciar(void *m);
void kt2_drv_cuadro(void *m, const ArcadeEntradas *e);
const uint32_t *kt2_drv_imagen(void *m);
size_t kt2_drv_audio(void *m, int16_t *dst, size_t max);
size_t kt2_drv_estado_tam(const void *m);
size_t kt2_drv_estado_guardar(const void *m, uint8_t *dst, size_t n);
int kt2_drv_estado_cargar(void *m, const uint8_t *src, size_t n, char *err, size_t errn);
size_t kt2_drv_nv(const void *m, uint8_t *dst, size_t max);
void kt2_drv_resumen(const void *m, char *dst, size_t n);

/* Dos botones por jugador; de lo demás opcional no usa nada: queda en NULL */
#define KT2_ARCADE_JUEGO \
    const ArcadeJuego arcade_juego = { \
        KT2_ID, KT2_SET_RECOMP, KT2_ANCHO, KT2_ALTO, (double)KT2_RELOJ_68000 / KT2_CICLOS_CUADRO, KT2_AUD_FRECUENCIA, \
        kt2_drv_abrir, kt2_drv_cerrar, kt2_drv_recompilado, kt2_drv_encender, kt2_drv_reiniciar, kt2_drv_cuadro, \
        kt2_drv_imagen, kt2_drv_audio, kt2_drv_estado_tam, kt2_drv_estado_guardar, kt2_drv_estado_cargar, kt2_drv_nv, \
        kt2_drv_resumen, .botones = 2 }

#endif
