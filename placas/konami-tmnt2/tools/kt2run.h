/*
 * Lo que comparten los programas sin ventana de la placa konami-tmnt2 (tmnt2run y ssrun; placas/comun/src/run.h). Cada juego
 * escribe su run_placa con KT2_RUN más lo suyo: sus entradas de prueba, su protección y sus opciones.
 *
 *   static const RunOpcion OPCIONES[] = { KT2_RUN_OPCIONES };
 *   const RunPlaca run_placa = {
 *       KT2_RUN, .con_roms = "TMNT2_ROMS", .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS), .comparar = comparar,
 *       .resumen = resumen, .revisar = kt2_run_revisar, .antes = kt2_run_antes, .opciones = OPCIONES,
 *       .n_opciones = ROM_N(OPCIONES),
 *   };
 */
#ifndef KT2RUN_H
#define KT2RUN_H

#include "kt2_estado.h"
#include "kt2_io.h"
#include "kt2_load.h"
#include "kt2_oraculo.h"
#include "kt2_placa.h"
#include "kt2_sonido.h"
#include "kt2_video.h"
#include "run.h"
#ifdef KT2_CON_RECOMP
#include "kt2_recomp.h"
#ifndef KT2_SET_RECOMP
#define KT2_SET_RECOMP KT2_ID
#endif
#define KT2_RUN_RECOMP .set_recomp = KT2_SET_RECOMP, .cuadro_nativo = kt2_cuadro_nativo
#else
#define KT2_RUN_RECOMP .set_recomp = NULL
#endif

/* La EEPROM es la de fábrica del set (el .nv de MAME) o la de --nvram; con --imagen entra borrada */
int kt2_run_cargar(Kt2 *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn);

/* Cuántos jugadores tiene cableados el set, y si tienen botón Start (bit 7 de su puerto) */
int kt2_run_jugadores(const char *set);
extern int kt2_run_start;

/* Lo de la placa que tiene que ser igual con --mode validate: la llama el `comparar` del juego antes de mirar lo suyo */
const char *kt2_run_comparar(const Kt2 *a, const Kt2 *b);

/* El dibujo lleva sus propias fotos: además de la imagen, dice cuántos píxeles salieron en sombra, en resalte y atenuados */
int kt2_run_video(Kt2 *g, const RunOpciones *o, char *err, size_t errn);
const uint8_t *kt2_run_dibujar(Kt2 *g, long k);

/* Las líneas de la placa: la IRQ, el perro guardián, la EEPROM y el sonido */
void kt2_run_resumen(const Kt2 *g, const char *set);

/* Las opciones de la placa. --forzar-wd es la prueba del reinicio, que en una corrida normal no pasa (el mismo en las dos placas
 * de validate); --variantes repite la tabla de mame/variantes.lua */
extern long kt2_run_forzar_wd;
extern int kt2_run_variantes;
#define KT2_RUN_OPCIONES                                                                                                        \
    { "--forzar-wd", RUN_NUM, &kt2_run_forzar_wd, 0, "K", "el perro guardián caduca en el fotograma K" },                       \
    { "--variantes", RUN_SI, &kt2_run_variantes, 1, NULL,                                                                       \
      "con --png: desde el fotograma 1500, 36 combinaciones de atenuado y sombra de 10 fotogramas" }
const char *kt2_run_revisar(const RunOpciones *o);
void kt2_run_antes(Kt2 *g, long k);

void kt2_run_medir_irq(Kt2 *g);
void kt2_run_medir_watchdog(Kt2 *g);
uint8_t *kt2_run_nvram(Kt2 *g);

#define KT2_RUN                                                                                                                 \
    .roms = &kt2_roms, KT2_RUN_RECOMP, .frames = 1800, .ram_base = KT2_RAM_BASE, .irqs = 1u << 4,                               \
    .ancho = KT2_ANCHO, .alto = KT2_ALTO, .audio_hz = (int)KT2_AUD_FRECUENCIA,                                                  \
    .cargar = kt2_run_cargar, .cuadro = kt2_cuadro, .jugadores = kt2_run_jugadores, .oraculo = kt2_oraculo_abrir,               \
    .estado = kt2_estado, .audio = kt2_audio_leer, .dibujar = kt2_run_dibujar, .medir_irq = kt2_run_medir_irq,                  \
    .video = kt2_run_video, .medir_watchdog = kt2_run_medir_watchdog,                                                           \
    .nvram = kt2_run_nvram, .nvram_tam = KT2_EEPROM_TAM

#endif
