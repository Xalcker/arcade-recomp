/*
 * konami_gen: el recompilador estático de la CPU Konami (nucleos/konami) para las placas que la llevan como CPU principal. Lee el programa
 * de un set, con sus bancos, y escribe C99 con una función por tramo de código. Lo que hace cada instrucción es el texto de
 * konami_tabla.h, el mismo que compila el intérprete. Cada placa pone lo suyo en un KonamiGenPlaca y un programa de pocas líneas.
 * Procedencia en PROCEDENCIA.md.
 *
 * Se usa y escribe lo mismo que los otros (nucleos/gen/gen.h). El código generado incluye <prefijo>_recomp.h, que es de la placa e incluye
 * nucleos/konami_placa/konami_placa.h.
 *
 * El código que sale es del programa de tu set: no se versiona.
 */
#ifndef KONAMI_GEN_H
#define KONAMI_GEN_H

#include <stddef.h>
#include <stdint.h>

/* Dónde ve la CPU la ROM: una ventana con un banco, que eligen las líneas de SETLN, y una parte fija hasta FFFF */
typedef struct {
    uint16_t banco_dir, banco_tam;
    uint8_t  banco_mascara;     /* qué líneas eligen el banco; el banco n está en n * banco_tam de la ROM */
    uint16_t fija_dir;          /* desde ahí hasta FFFF, el final de la ROM */
} KonamiGenMapa;

typedef struct {
    const char *programa;       /* nombre del ejecutable, para los mensajes ("simpsonsrecomp") */
    const char *prefijo;        /* el código escribe <prefijo>_gen.h e incluye <prefijo>_recomp.h */
    const char *set_padre;      /* el set por omisión */
    KonamiGenMapa mapa;
    /* Carga el programa de un set, o una imagen cruda si `imagen` no es NULL. 0 si va bien, y deja la ROM y su tamaño. El puntero vale
     * hasta que el programa termina */
    int (*cargar)(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err, size_t errn);
    /* Los lugares de la ROM de ese set donde la placa puede pedir que una instrucción no se haga (konami_omitir, en konami_placa.h).
     * Devuelve cuántos. NULL si no usa ninguno */
    int (*ganchos)(const char *set, const uint32_t **donde);
} KonamiGenPlaca;

/* El main del recompilador de una placa */
int konami_gen(int argc, char **argv, const KonamiGenPlaca *placa);

#endif
