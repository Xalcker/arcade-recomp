/*
 * El driver de la placa technos-ddragon para la ventana común (frontal/arcade_juego.h). Es el mismo para sus juegos: cada juegos/<id>/driver.c
 * solo pone DD_ARCADE_JUEGO. Aquí no hay ventana, teclas ni archivos de datos.
 */
#ifndef DD_DRIVER_H
#define DD_DRIVER_H

#include "arcade_juego.h"
#include "dd_load.h"

/* El set del código recompilado (lo define la compilación), o el padre si no lo hay */
#ifndef DD_SET_RECOMP
#define DD_SET_RECOMP DD_ID
#endif

void *dd_drv_abrir(const char *roms, const char *set, int interprete, char *err, size_t errn);
void dd_drv_cerrar(void *m);
int dd_drv_recompilado(const void *m);
void dd_drv_encender(void *m, const uint8_t *nv, size_t n);
void dd_drv_reiniciar(void *m);
void dd_drv_cuadro(void *m, const ArcadeEntradas *e);
const uint32_t *dd_drv_imagen(void *m);
size_t dd_drv_audio(void *m, int16_t *dst, size_t max);
size_t dd_drv_estado_tam(const void *m);
size_t dd_drv_estado_guardar(const void *m, uint8_t *dst, size_t n);
int dd_drv_estado_cargar(void *m, const uint8_t *src, size_t n, char *err, size_t errn);
size_t dd_drv_nv(const void *m, uint8_t *dst, size_t max);
void dd_drv_resumen(const void *m, char *dst, size_t n);
uint8_t *dd_drv_interruptor(void *m, int banco);

#define DD_ARCADE_JUEGO                                                                                                           \
    const ArcadeJuego arcade_juego = {                                                                                            \
        &dd_roms, DD_SET_RECOMP, dd_drv_abrir, dd_drv_cerrar, dd_drv_recompilado, dd_drv_encender, dd_drv_reiniciar,              \
        dd_drv_cuadro, dd_drv_imagen, dd_drv_audio, dd_drv_estado_tam, dd_drv_estado_guardar, dd_drv_estado_cargar, dd_drv_nv,    \
        .resumen = dd_drv_resumen, .interruptor = dd_drv_interruptor }

#endif
