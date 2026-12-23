/*
 * El driver de CPS1 para la ventana común (frontal/arcade_juego.h). Es el mismo para todos los juegos de la placa: cada
 * juegos/<id>/driver.c solo pone CPS1_ARCADE_JUEGO con su nombre y cuántos botones tiene. Aquí no hay ventana, teclas ni
 * archivos de datos.
 */
#ifndef CPS1_DRIVER_H
#define CPS1_DRIVER_H

#include "arcade_juego.h"
#include "cps1_sonido.h"
#include "cps1_video.h"

#ifndef CPS1_SET_RECOMP
#error "CPS1_SET_RECOMP: el set del código recompilado, o el padre si no lo hay (lo define placas/cps1/cps1.cmake)"
#endif

#define CPS1_CUADROS_POR_SEGUNDO (8000000.0 / (512.0 * 262.0))     /* 59,64: 8 MHz de píxel y 512 x 262 por cuadro */

void *cps1_drv_abrir(const char *roms, const char *set, int interprete, char *err, size_t errn);
void cps1_drv_cerrar(void *m);
int cps1_drv_recompilado(const void *m);
void cps1_drv_encender(void *m, const uint8_t *nv, size_t n);
void cps1_drv_reiniciar(void *m);
void cps1_drv_cuadro(void *m, const ArcadeEntradas *e);
const uint32_t *cps1_drv_imagen(void *m);
size_t cps1_drv_audio(void *m, int16_t *dst, size_t max);
size_t cps1_drv_estado_tam(const void *m);
size_t cps1_drv_estado_guardar(const void *m, uint8_t *dst, size_t n);
int cps1_drv_estado_cargar(void *m, const uint8_t *src, size_t n, char *err, size_t errn);
size_t cps1_drv_nv(const void *m, uint8_t *dst, size_t max);
int cps1_drv_servicio(void *m);
const char *cps1_drv_error(const void *m);

#define CPS1_ARCADE_(id_, botones_, servicio_) \
    const ArcadeJuego arcade_juego = { \
        id_, CPS1_SET_RECOMP, CPS1_ANCHO, CPS1_ALTO, CPS1_CUADROS_POR_SEGUNDO, (int)CPS1_AUD_HZ, \
        cps1_drv_abrir, cps1_drv_cerrar, cps1_drv_recompilado, cps1_drv_encender, cps1_drv_reiniciar, cps1_drv_cuadro, \
        cps1_drv_imagen, cps1_drv_audio, cps1_drv_estado_tam, cps1_drv_estado_guardar, cps1_drv_estado_cargar, cps1_drv_nv, \
        .servicio = servicio_, .error = cps1_drv_error, .botones = botones_ }

#define CPS1_ARCADE_JUEGO(id_, botones_) CPS1_ARCADE_(id_, botones_, cps1_drv_servicio)

/* El CPS Changer no tiene interruptor de prueba (F2 no hace nada) y su «moneda» es el botón Select */
#define CPS1_ARCADE_JUEGO_CHANGER(id_, botones_) CPS1_ARCADE_(id_, botones_, NULL)

#endif
