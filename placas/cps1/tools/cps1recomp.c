/*
 * Recompilador de un juego de CPS1: el generador común del 68000 (nucleos/m68k_gen) con lo de esta placa. Cada juego lo compila
 * con su tabla de sets (sf2recomp, sf2cerecomp...). Un código generado vale para un solo set.
 *
 *   <juego>recomp CARPETA -o SALIDA [--set NOMBRE] [--trace ARCHIVO]... [--no-tables] [--no-spec] [-v]
 *   <juego>recomp --imagen ARCHIVO -o SALIDA ...
 *
 * CARPETA es la del set padre; los clones, en CARPETA/<clon>/. SALIDA debe quedar fuera del repo: es código del juego.
 */
#include <stdio.h>
#include <string.h>

#include "cps1_load.h"
#include "m68k_gen.h"

static Cps1 g;          /* 4,5 MB: no cabe en la pila */

/* RAM de trabajo y de vídeo, E/S y la RAM extra de algunos piratas */
static int es_dispositivo(uint32_t a)
{
    return a - CPS1_ES_BASE < CPS1_ES_TAM || a - CPS1_VRAM_BASE < CPS1_VRAM_TAM || a - CPS1_EXT_BASE < CPS1_EXT_TAM ||
           a >= CPS1_EXT2_BASE;
}

static int sane_abs(uint32_t a, int es_largo)
{
    if (es_largo && (a >> 24) != 0x00 && (a >> 24) != 0xFF) return 0;
    a &= 0xFFFFFF;
    return a < CPS1_PROG_TAM || es_dispositivo(a);
}

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn)
{
    if (imagen) {
        if (cps1_cargar_imagen(&g, imagen, err, errn)) return 1;
        FILE *f = fopen(imagen, "rb");
        long n = f && !fseek(f, 0, SEEK_END) ? ftell(f) : -1;
        if (f) fclose(f);
        if (n < 0) { snprintf(err, errn, "no se pudo medir %s", imagen); return 1; }
        *tam = (size_t)n;
    } else {
        if (cps1_cargar_set(&g, &cps1_juego, carpeta, set, err, errn)) return 1;
        *tam = cps1_tam_programa(cps1_buscar_set(&cps1_juego, set));
    }
    *rom = g.rom;
    return 0;
}

/* Las rutinas ofuscadas que sf2ce arma en la RAM de vídeo y ejecuta (en $006538 y en $00666A de sf2ce). Con X, ORIGEN, N y K
 * constantes:
 *
 *   move.l #X,d0 / add.l d0,d0 o lsl.l #s,d0 / movea.l d0,a0 / movea.l #ORIGEN,a1 / move.w #N,d1
 *   move.b (a1)+,d0 / addq.b #K,d0 / move.b d0,(a0)+ / dbra d1        (por bytes)
 *   move.w (a1)+,d0 / addi.w #K,d0 / move.w d0,(a0)+ / dbra d1        (por palabras)
 *
 * Se reconoce el bucle, sin direcciones fijas: el destino es X desplazado y cada byte o palabra, el de ORIGEN más K */
#define W(o) ((uint32_t)(rom[o] << 8 | rom[(o) + 1]))

/* ¿El programa salta o llama en absoluto a algo de [ini, ini + largo)? */
static int se_llama(const uint8_t *rom, size_t tam, uint32_t ini, uint32_t largo)
{
    for (size_t p = 0; p + 6 <= tam; p += 2)
        if ((W(p) == 0x4EB9 || W(p) == 0x4EF9) && (W(p + 2) << 16 | W(p + 4)) - ini < largo) return 1;
    return 0;
}

/* Los piratas sf2koryu y sf2m6 llevan código de la ROM a la RAM de trabajo con un bucle de copia, y lo llaman allí:
 *
 *   movea.l #ORIGEN,Am / movea.l #DESTINO,An / move.w #N,Dz / [nop] / move.l o move.w (Am)+,(An)+ / dbra Dz
 *
 * Solo cuenta si el destino es la RAM de trabajo y el programa salta o llama a lo copiado: así no se toman datos por
 * código */
static int copia_de_bloque(const uint8_t *rom, size_t tam, size_t p, M68kGenCopia *c)
{
    if ((W(p) & 0xF1FF) != 0x207C || (W(p + 6) & 0xF1FF) != 0x207C || (W(p + 12) & 0xF1FF) != 0x303C) return 0;
    uint32_t am = W(p) >> 9 & 7, an = W(p + 6) >> 9 & 7, dz = W(p + 12) >> 9 & 7;
    size_t q = p + 16;
    if (W(q) == 0x4E71) q += 2;
    uint32_t mueve = W(q), ancho = mueve == (0x20D8u | an << 9 | am) ? 4u : mueve == (0x30D8u | an << 9 | am) ? 2u : 0u;
    if (!ancho || W(q + 2) != (0x51C8u | dz)) return 0;
    size_t vuelve = q + 4 + (size_t)(int16_t)W(q + 4);
    if (vuelve != q && vuelve != p + 16) return 0;
    uint32_t origen = W(p + 2) << 16 | W(p + 4), destino = W(p + 8) << 16 | W(p + 10);
    uint32_t largo = ancho * (W(p + 14) + 1);
    if (destino < CPS1_RAM_BASE || largo > sizeof c->bytes || origen > tam || largo > tam - origen ||
        !se_llama(rom, tam, destino, largo))
        return 0;
    c->destino = destino & 0xFFFFFF;
    c->largo = largo;
    memcpy(c->bytes, rom + origen, largo);
    return 1;
}

static int copias(const uint8_t *rom, size_t tam, M68kGenCopia *c)
{
    int n = 0;
    for (size_t p = 0; p + 32 <= tam && n < M68K_GEN_COPIAS; p += 2) {
        if (copia_de_bloque(rom, tam, p, &c[n])) { n++; continue; }

        uint32_t desplaza = W(p + 6);
        if (W(p) != 0x203C || (desplaza != 0xD080 && (desplaza & 0xF1FF) != 0xE188) || W(p + 8) != 0x2040 ||
            W(p + 10) != 0x227C || W(p + 16) != 0x323C)
            continue;
        uint32_t s = desplaza == 0xD080 ? 1 : desplaza >> 9 & 7;
        if (!s) s = 8;

        uint32_t lee = W(p + 20), suma, escribe, ancho, fin;
        if (lee == 0x1019 && (W(p + 22) & 0xF1FF) == 0x5000) {              /* addq.b #K,d0 */
            ancho = 1;
            suma = W(p + 22) >> 9 & 7;
            if (!suma) suma = 8;
            fin = 24;
            escribe = 0x10C0;
        } else if (lee == 0x3019 && W(p + 22) == 0x0640) {                  /* addi.w #K,d0 */
            ancho = 2;
            suma = W(p + 24);
            fin = 26;
            escribe = 0x30C0;
        } else {
            continue;
        }
        if (W(p + fin) != escribe || W(p + fin + 2) != 0x51C9) continue;

        uint32_t destino = (W(p + 2) << 16 | W(p + 4)) << s, origen = W(p + 12) << 16 | W(p + 14);
        uint32_t largo = ancho * (W(p + 18) + 1);
        if (largo > sizeof c->bytes || origen > tam || largo > tam - origen) continue;
        c[n].destino = destino & 0xFFFFFF;
        c[n].largo = largo;
        for (uint32_t i = 0; i + ancho <= largo; i += ancho) {
            uint32_t v = ancho == 2 ? W(origen + i) + suma : rom[origen + i] + suma;
            if (ancho == 2) c[n].bytes[i] = (uint8_t)(v >> 8);
            c[n].bytes[i + ancho - 1] = (uint8_t)v;
        }
        n++;
    }
    return n;
}
#undef W

int main(int argc, char **argv)
{
    char programa[64];
    snprintf(programa, sizeof programa, "%srecomp", cps1_juego.id);
    const M68kGenPlaca placa = {
        .programa = programa, .tipo = "Cps1", .prefijo = "cps1", .set_padre = cps1_juego.id, .vectores = VEC_COUNT,
        /* Los vectores 48-63 están reservados por Motorola y sf2ce pone ahí código (el arranque salta a 0x0000C0) */
        .codigo_desde = 0xC0,
        .sane_abs = sane_abs, .es_dispositivo = es_dispositivo, .cargar = cargar, .copias = copias,
    };
    return m68k_gen(argc, argv, &placa);
}
