/*
 * El driver de la placa Neo Geo para la ventana común (frontal/arcade_juego.h). Es el mismo para sus juegos: cada juegos/<id>/driver.c
 * solo pone NG_ARCADE_JUEGO(<id>). Aquí no hay ventana, teclas ni archivos de datos.
 */
#ifndef NEOGEO_DRIVER_H
#define NEOGEO_DRIVER_H

#include "arcade_juego.h"
#include "neogeo_load.h"

void *neogeo_drv_abrir(const char *roms, const char *set, int interprete, char *err, size_t errn);
void neogeo_drv_cerrar(void *m);
int neogeo_drv_recompilado(const void *m);
void neogeo_drv_encender(void *m, const uint8_t *nv, size_t n);
void neogeo_drv_reiniciar(void *m);
void neogeo_drv_cuadro(void *m, const ArcadeEntradas *e);
const uint32_t *neogeo_drv_imagen(void *m);
size_t neogeo_drv_audio(void *m, int16_t *dst, size_t max);
size_t neogeo_drv_estado_tam(const void *m);
size_t neogeo_drv_estado_guardar(const void *m, uint8_t *dst, size_t n);
int neogeo_drv_estado_cargar(void *m, const uint8_t *src, size_t n, char *err, size_t errn);
size_t neogeo_drv_nv(const void *m, uint8_t *dst, size_t max);
void neogeo_drv_resumen(const void *m, char *dst, size_t n);
uint8_t *neogeo_drv_interruptor(void *m, int banco);

/* El set del código recompilado lo define la compilación; sin él, el padre */
#define NG_ARCADE_JUEGO(set_recomp)                                                                                                  \
    const ArcadeJuego arcade_juego = {                                                                                               \
        &neogeo_roms, set_recomp, neogeo_drv_abrir, neogeo_drv_cerrar, neogeo_drv_recompilado, neogeo_drv_encender,                  \
        neogeo_drv_reiniciar, neogeo_drv_cuadro, neogeo_drv_imagen, neogeo_drv_audio, neogeo_drv_estado_tam,                         \
        neogeo_drv_estado_guardar, neogeo_drv_estado_cargar, neogeo_drv_nv,                                                          \
        .resumen = neogeo_drv_resumen, .interruptor = neogeo_drv_interruptor }

#endif
