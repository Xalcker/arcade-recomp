/*
 * El estado guardado de la placa konami-tmnt2 (ver kt2_estado.h).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crc32.h"
#include "kt2_estado.h"

size_t kt2_estado_tam(void)
{
    return KT2_ESTADO_TAM;
}

size_t kt2_estado_escribir(const Kt2 *g, u8 *buf, size_t cabe)
{
    if (cabe < kt2_estado_tam()) return 0;
    Kt2 *copia = malloc(sizeof *copia);
    if (!copia) return 0;
    memcpy(copia, g, sizeof *copia);
    /* Lo que el estado no lleva: las ROM (del set) y los punteros (de quien usa la placa) */
    memset(copia->rom, 0, sizeof copia->rom);
    memset(copia->zrom, 0, sizeof copia->zrom);
    memset(copia->kmuestras, 0, sizeof copia->kmuestras);
    copia->jb = NULL;
    copia->trace = NULL;
    copia->video = NULL;

    size_t o = kt2_formato_escribir(buf, cabe, crc32_calcular(g->rom, sizeof g->rom), (const u8 *)copia, sizeof *copia);
    free(copia);
    return o;
}

int kt2_estado_guardar(const Kt2 *g, const char *ruta, char *err, size_t errn)
{
    size_t cabe = kt2_estado_tam();
    u8 *buf = malloc(cabe);
    size_t o = buf ? kt2_estado_escribir(g, buf, cabe) : 0;
    if (!o) { free(buf); snprintf(err, errn, "sin memoria"); return 1; }

    FILE *f = fopen(ruta, "wb");
    int malo = 0;
    if (!f) { snprintf(err, errn, "no se pudo crear %s", ruta); malo = 1; }
    else {
        if (fwrite(buf, 1, o, f) != o) { snprintf(err, errn, "error al escribir %s", ruta); malo = 1; }
        if (fclose(f) != 0 && !malo) { snprintf(err, errn, "error al cerrar %s", ruta); malo = 1; }
    }
    free(buf);
    return malo;
}

int kt2_estado_leer(Kt2 *g, const u8 *buf, size_t tam, char *err, size_t errn)
{
    Kt2 *nuevo = malloc(sizeof *nuevo);
    if (!nuevo) { snprintf(err, errn, "sin memoria"); return 1; }
    if (kt2_formato_leer((u8 *)nuevo, sizeof *nuevo, buf, tam, crc32_calcular(g->rom, sizeof g->rom), err, errn)) {
        free(nuevo);
        return 1;
    }

    /* Lo que no se carga: se conserva el de g */
    memcpy(nuevo->rom, g->rom, sizeof g->rom);
    memcpy(nuevo->zrom, g->zrom, sizeof g->zrom);
    memcpy(nuevo->kmuestras, g->kmuestras, sizeof g->kmuestras);
    nuevo->jb = g->jb;
    nuevo->trace = g->trace;
    nuevo->video = g->video;
    memcpy(g, nuevo, sizeof *g);
    free(nuevo);
    return 0;
}

int kt2_estado_cargar(Kt2 *g, const char *ruta, char *err, size_t errn)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) { snprintf(err, errn, "no se pudo abrir %s", ruta); return 1; }
    fseek(f, 0, SEEK_END);
    long tam = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (tam < (long)KT2_ESTADO_MINIMO || tam > (long)KT2_ESTADO_MAXIMO) {
        fclose(f);
        snprintf(err, errn, "%s no es un estado guardado", ruta);
        return 1;
    }
    u8 *buf = malloc((size_t)tam);
    if (!buf || fread(buf, 1, (size_t)tam, f) != (size_t)tam) {
        free(buf);
        fclose(f);
        snprintf(err, errn, "no se pudo leer %s", ruta);
        return 1;
    }
    fclose(f);

    char mal[200];
    int resultado = kt2_estado_leer(g, buf, (size_t)tam, mal, sizeof mal);
    if (resultado) snprintf(err, errn, "%s: %s", ruta, mal);
    free(buf);
    return resultado;
}
