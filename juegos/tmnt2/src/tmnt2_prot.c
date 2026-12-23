/*
 * Chip de protección 053990 de TMNT2 (ver tmnt2_prot.h). Escrito de nuevo a partir de lo que hace tmnt2_prot_w de MAME 0.289.
 *
 * Los parámetros (16 palabras de `g->prot`):
 *   0-1  dirección de la entrada de origen (24 bits: la palabra 0 son los 16 bajos y el byte bajo de la palabra 1, los 8 altos)
 *   2-3  dirección del sprite de destino, en la RAM de sprites
 *   4-5  dirección de las variables del objeto (una tabla de 24 palabras, en la RAM principal)
 *   8    la orden: el byte alto tiene que ser 0x82; el bajo, 0x01 si el sprite es una sombra (la altura no se mueve con z)
 *   12   (0x1C0818) escribirla con el byte alto es el disparo
 * La entrada de origen son 4 palabras: código, banderas (tamaño, espejos, sombra y color base), x local e y local. Las variables del
 * objeto (24 palabras) traen las banderas del objeto, su posición global (x, y, z) y los dos zooms.
 */
#include <math.h>

#include "kt2_io.h"
#include "tmnt2_prot.h"

/* El 053990 es solo de escritura: no contesta ninguna lectura */
int kt2_prot_leer(Kt2 *g, u32 a, u16 *v)
{
    (void)g; (void)a; (void)v;
    return 0;
}

u16 tmnt2_prot_leer_palabra(const Kt2 *g, u32 w)
{
    if (w <= 0x07FFFFu / 2)                                   /* ROM del programa (los 512 KB con datos) */
        return (u16)((g->rom[2 * w] << 8) | g->rom[2 * w + 1]);
    if (w >= 0x104000u / 2 && w <= 0x107FFFu / 2) {           /* RAM principal */
        u32 o = 2 * (w - 0x104000u / 2);
        return (u16)((g->ram[o] << 8) | g->ram[o + 1]);
    }
    if (w >= 0x180000u / 2 && w <= 0x183FFFu / 2) {           /* RAM de sprites */
        u32 o = 2 * (w - 0x180000u / 2);
        return (u16)((g->spr[o] << 8) | g->spr[o + 1]);
    }
    return 0;
}

/* Escribe una palabra del sprite que arma el chip: solo cuenta la RAM de sprites (la RAM principal también la escribe MAME, pero
 * el chip nunca la usa de destino). El K053245 ve una parte de esa RAM; el búfer sale de ella al tocar el registro 6 del K053244. */
static void poner_palabra(Kt2 *g, u32 w, u16 dato)
{
    if (w >= 0x180000u / 2 && w <= 0x183FFFu / 2) {
        u32 o = 2 * (w - 0x180000u / 2);
        g->spr[o] = (u8)(dato >> 8);
        g->spr[o + 1] = (u8)dato;
    } else if (w >= 0x104000u / 2 && w <= 0x107FFFu / 2) {
        u32 o = 2 * (w - 0x104000u / 2);
        g->ram[o] = (u8)(dato >> 8);
        g->ram[o + 1] = (u8)dato;
    }
}

static u16 par(const Kt2 *g, int i)
{
    return (u16)((g->prot[2 * i] << 8) | g->prot[2 * i + 1]);
}

/* El desplazamiento local de un sprite según su zoom (la curva que aproxima MAME: no es lineal y la del chip real es otra). `zoom` es
 * el valor de 16 bits del objeto y `off` el desplazamiento sin escalar. */
static int escalar(int off, int zoom)
{
    int z = zoom - 0x4F00;
    if (z > 0) {
        z >>= 8;
        off += (int)(pow(z, 1.891292) * off / 599.250121);
    } else if (z < 0) {
        z = (z >> 3) + (z >> 4) + (z >> 5) + (z >> 6) + zoom;
        off = z > 0 ? off * z / 0x4F00 : 0;
    }
    return off;
}

void kt2_prot_escribir(Kt2 *g, u32 palabra, u16 dato, u16 lanes)
{
    g->est_prot_escrituras++;
    if (lanes & KT2_LANE_PAR)   g->prot[2 * palabra]     = (u8)(dato >> 8);
    if (lanes & KT2_LANE_IMPAR) g->prot[2 * palabra + 1] = (u8)dato;

    if (palabra != 12 || !(lanes & KT2_LANE_PAR)) return;
    if ((par(g, 8) & 0xFF00u) != 0x8200u) { g->est_prot_ignoradas++; return; }

    u32 origen = (u32)(par(g, 0) | (par(g, 1) & 0xFFu) << 16) >> 1;
    u32 destino = (u32)(par(g, 2) | (par(g, 3) & 0xFFu) << 16) >> 1;
    u32 vars = (u32)(par(g, 4) | (par(g, 5) & 0xFFu) << 16) >> 1;
    int zlock = (par(g, 8) & 0xFFu) == 0x0001u;

    u16 src[4], mod[24];
    for (int i = 0; i < 4; i++) src[i] = tmnt2_prot_leer_palabra(g, origen + (u32)i);
    for (int i = 0; i < 24; i++) mod[i] = tmnt2_prot_leer_palabra(g, vars + (u32)i);

    u32 codigo = src[0];
    u32 f1 = src[1];
    u32 attr1 = f1 >> 2 & 0x3F00u;                  /* flip y, flip x y tamaño */
    u32 attr2 = f1 & 0x380u;                        /* espejo y, espejo x y sombra */
    u32 base = f1 & 0x01Fu;                         /* color base */
    u32 cmod = (u32)(mod[0x2A / 2] >> 8);           /* modificador del color base */
    u32 color = (base != 0x0F && cmod <= 0x1F && !zlock) ? cmod : base;

    int xoffs = (int16_t)src[2];                    /* x local */
    int yoffs = (int16_t)src[3];                    /* y local */

    u32 f2 = mod[0];
    attr2 |= f2 & 0x0060u;                          /* prioridad */
    int mantener = (f2 & 0x0014u) == 0x0014u;       /* mantener la proporción: los dos zooms son el mismo */
    if (f2 & 0x8000u) attr1 |= 0x8000u;             /* activo */
    if (mantener) attr1 |= 0x4000u;
    if (f2 & 0x4000u) { attr1 ^= 0x1000u; xoffs = -xoffs; }     /* flip x */

    int xmod = (int16_t)mod[6];                     /* x global */
    int ymod = (int16_t)mod[7];                     /* y global */
    int zmod = (int16_t)mod[8];                     /* z global */
    int xzoom = mod[0x1C / 2];
    int yzoom = mantener ? xzoom : mod[0x1E / 2];
    int bloqueado = (f2 & 0x003Bu) == 0x0020u;      /* sin escala ni en x ni en y */

    if (!bloqueado) {
        xoffs = escalar(xoffs, xzoom);
        yoffs = escalar(yoffs, yzoom);
    }
    if (!zlock) yoffs += zmod;
    xoffs += xmod;
    yoffs += ymod;

    poner_palabra(g, destino + 0, (u16)attr1);
    poner_palabra(g, destino + 2, (u16)codigo);
    poner_palabra(g, destino + 4, (u16)yoffs);
    poner_palabra(g, destino + 6, (u16)xoffs);
    poner_palabra(g, destino + 12, (u16)(attr2 | color));
    g->est_prot_sprites++;
}
