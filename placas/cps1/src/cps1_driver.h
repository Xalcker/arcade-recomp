/*
 * El driver de CPS1 para la ventana común (frontal/arcade_juego.h). Es el mismo para todos los juegos de la placa: cada
 * juegos/<id>/driver.c solo pone CPS1_ARCADE_JUEGO. Aquí no hay ventana, teclas ni archivos de datos.
 */
#ifndef CPS1_DRIVER_H
#define CPS1_DRIVER_H

#include "arcade_juego.h"
#include "cps1_juego.h"

#ifndef CPS1_SET_RECOMP
#error "CPS1_SET_RECOMP: el set del código recompilado, o el padre si no lo hay (lo define placas/cps1/cps1.cmake)"
#endif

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
uint8_t *cps1_drv_interruptor(void *m, int banco);

#define CPS1_ARCADE_(servicio_) \
    const ArcadeJuego arcade_juego = { \
        &cps1_roms, CPS1_SET_RECOMP, cps1_drv_abrir, cps1_drv_cerrar, cps1_drv_recompilado, cps1_drv_encender, \
        cps1_drv_reiniciar, cps1_drv_cuadro, cps1_drv_imagen, cps1_drv_audio, cps1_drv_estado_tam, cps1_drv_estado_guardar, \
        cps1_drv_estado_cargar, cps1_drv_nv, .servicio = servicio_, .error = cps1_drv_error, \
        .interruptor = cps1_drv_interruptor }

#define CPS1_ARCADE_JUEGO CPS1_ARCADE_(cps1_drv_servicio)

/* El CPS Changer no tiene interruptor de prueba (F2 no hace nada) y su «moneda» es el botón Select */
#define CPS1_ARCADE_JUEGO_CHANGER CPS1_ARCADE_(NULL)

#endif
