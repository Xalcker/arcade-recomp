/*
 * Los formatos de archivo de TMNT2: el estado guardado (kt2_estado.h), que es el envoltorio común (nucleos/estado) con la
 * magia «TM2S» y la versión 1, y la cabecera del volcado del oráculo (kt2_oraculo.h).
 */
#include "estado.h"
#include "kt2_estado.h"
#include "kt2_oraculo.h"

#define MAGIA    0x53324D54u    /* «TM2S» */
#define VERSION  1u

void kt2_oraculo_cabecera(FILE *f, const Kt2 *g, const char *set)
{
    u32 irq = ((u32)g->rom[0x70] << 24) | ((u32)g->rom[0x71] << 16) | ((u32)g->rom[0x72] << 8) | g->rom[0x73];
    fprintf(f, "# oraculo 1\n# juego tmnt2\n# set %s\n# emisor recomp tmnt2run\n# irq main %06x\n# hash adler32\n", set, (unsigned)irq);
    fprintf(f, "# region ram main 104000 4000\n# region spr main 180000 4000\n# region pal main 140000 1000\n# region zram audio f000 800\n");
    fprintf(f, "# region ram_baja_sin_pila main 104000 440\n# region ram_media_sin_pila main 10447c 284\n"
               "# region ram_alta_sin_pila main 104b00 3500\n");
    fprintf(f, "# nota las pilas (USP 104900 y SSP 104b00, 200 bytes cada una) y los registros que guarda el manejador de la IRQ "
               "(104440-10447b) quedan fuera de las tres regiones *_sin_pila: dependen del punto exacto donde llega la IRQ\n");
    fprintf(f, "# entrada moneda 1 en los fotogramas 100-102 de cada 500, P1 con la regla de la ficha\n");
    fprintf(f, "# observa W main 5c0600 5c0605\n# observa W main 1c0200 1c0201\n# observa W main 1c0300 1c0301\n");
    fprintf(f, "# observa W audio f800 f801\n# observa W audio fa00 fa2f\n# observa W audio fc00 fc00\n");
    fprintf(f, "# observa R main 1c0100 1c0103 primeras %u\n", KT2_ORACULO_LECTURAS);
}

size_t kt2_formato_escribir(u8 *dst, size_t cabe, u32 crc_programa, const u8 *datos, size_t n)
{
    return estado_empaquetar(dst, cabe, MAGIA, VERSION, crc_programa, datos, n);
}

int kt2_formato_leer(u8 *datos, size_t n, const u8 *src, size_t tam, u32 crc_programa, char *err, size_t errn)
{
    return estado_desempaquetar(datos, n, src, tam, MAGIA, VERSION, crc_programa, err, errn);
}
