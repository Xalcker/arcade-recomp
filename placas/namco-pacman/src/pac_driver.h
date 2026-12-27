/*
 * El driver de la placa de Pac-Man para la ventana común (frontal/arcade_juego.h). Es el mismo para sus juegos: cada juegos/<id>/driver.c
 * solo pone PAC_ARCADE_JUEGO("<id>"). Aquí no hay ventana, teclas ni archivos de datos.
 */
#ifndef PAC_DRIVER_H
#define PAC_DRIVER_H

#include "arcade_juego.h"
#include "pac_load.h"

/* El set del código recompilado (lo define la compilación), o el padre si no lo hay */
#ifdef PAC_SET_RECOMP
#define PAC_RECOMPILADO(padre) PAC_SET_RECOMP
#else
#define PAC_RECOMPILADO(padre) padre
#endif

void pac_drv_cerrar(void *p);
void *pac_drv_abrir(const char *roms, const char *set, int interprete, char *err, size_t errn);
int pac_drv_recompilado(const void *p);
void pac_drv_encender(void *p, const uint8_t *nv, size_t n);
size_t pac_drv_nv(const void *p, uint8_t *dst, size_t max);
void pac_drv_reiniciar(void *p);
void pac_drv_cuadro(void *p, const ArcadeEntradas *e);
const uint32_t *pac_drv_imagen(void *p);
size_t pac_drv_audio(void *p, int16_t *dst, size_t max);
size_t pac_drv_estado_tam(const void *p);
size_t pac_drv_estado_guardar(const void *p, uint8_t *dst, size_t n);
int pac_drv_estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn);
int pac_drv_servicio(void *p);
void pac_drv_resumen(const void *p, char *dst, size_t n);
uint8_t *pac_drv_interruptor(void *p, int banco);

/* De lo demás opcional no usa nada: queda en NULL */
#define PAC_ARCADE_JUEGO(padre)                                                                                                   \
    const ArcadeJuego arcade_juego = {                                                                                            \
        &pac_roms, PAC_RECOMPILADO(padre), pac_drv_abrir, pac_drv_cerrar, pac_drv_recompilado, pac_drv_encender,                  \
        pac_drv_reiniciar, pac_drv_cuadro, pac_drv_imagen, pac_drv_audio, pac_drv_estado_tam, pac_drv_estado_guardar,             \
        pac_drv_estado_cargar, pac_drv_nv, pac_drv_resumen,                                                                       \
        .servicio = pac_drv_servicio, .interruptor = pac_drv_interruptor }

#endif
