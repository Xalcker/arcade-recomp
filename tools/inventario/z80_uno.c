/*
 * Una instrucción por prueba del Z80, para comparar dos núcleos: el de Simpsons (CORE_SIMPSONS) y el común de retrorecomp
 * que usa Sunset Riders (CORE_COMUN). Cada prueba parte de un estado aleatorio y una memoria que es función de la semilla,
 * ejecuta UNA instrucción (sin interrupciones) y escribe el estado final, las escrituras y los accesos a puertos.
 * Ambos ejecutables generan las mismas pruebas con la misma semilla; z80_diff.py las compara.
 *
 *   z80_uno SEMILLA PRUEBAS
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(CORE_SIMPSONS)
#include "z80.h"
#elif defined(CORE_COMUN)
#include "z80.h"
#else
#error "define CORE_SIMPSONS o CORE_COMUN"
#endif

static uint64_t rng_s = 88172645463325252ULL;
static uint64_t rnd(void)
{
    rng_s ^= rng_s >> 12;
    rng_s ^= rng_s << 25;
    rng_s ^= rng_s >> 27;
    return rng_s * 0x2545F4914F6CDD1DULL;
}

/* Memoria: el byte en una dirección es función de (semilla de la prueba, dirección); las escrituras la tapan */
static uint64_t mem_sem;
static uint16_t pc0;
static uint8_t code[4];
static struct { uint16_t a; uint8_t v; } wr[32];
static int nwr;
static struct { uint16_t p; uint8_t v; int sal; } io[16];
static int nio;

static uint8_t base_byte(uint16_t a)
{
    uint64_t x = (mem_sem + a) * 0x9E3779B97F4A7C15ULL;
    x ^= x >> 29;
    x *= 0xBF58476D1CE4E5B9ULL;
    x ^= x >> 32;
    return (uint8_t)x;
}

static uint8_t mem_rd(uint16_t a)
{
    for (int i = nwr - 1; i >= 0; i--)
        if (wr[i].a == a) return wr[i].v;
    if ((uint16_t)(a - pc0) < 4) return code[(uint16_t)(a - pc0)];
    return base_byte(a);
}

static void mem_wr(uint16_t a, uint8_t v)
{
    if (nwr < 32) { wr[nwr].a = a; wr[nwr].v = v; nwr++; }
}

static uint8_t puerto_rd(uint16_t p)
{
    uint8_t v = (uint8_t)(p * 7u + 13u + (p >> 8));
    if (nio < 16) { io[nio].p = p; io[nio].v = v; io[nio].sal = 0; nio++; }
    return v;
}

static void puerto_wr(uint16_t p, uint8_t v)
{
    if (nio < 16) { io[nio].p = p; io[nio].v = v; io[nio].sal = 1; nio++; }
}

#if defined(CORE_SIMPSONS)
/* Bus de la máquina (src/cpu/z80.h de Simpsons) */
uint8_t z80_rd(uint16_t a) { return mem_rd(a); }
void z80_wr(uint16_t a, uint8_t v) { mem_wr(a, v); }
uint8_t z80_in(uint16_t p) { return puerto_rd(p); }
void z80_out(uint16_t p, uint8_t v) { puerto_wr(p, v); }
#else
struct Host { int x; };   /* el tipo de la consola (z80_host.h define Z80_HOST como Host) */
/* Bus que pide el núcleo común (z80.h de retrorecomp/shared) */
uint8_t z80_read(struct Z80_HOST *g, uint16_t a) { (void)g; return mem_rd(a); }
void z80_write(struct Z80_HOST *g, uint16_t a, uint8_t v) { (void)g; mem_wr(a, v); }
uint8_t z80_in(struct Z80_HOST *g, uint16_t p) { (void)g; return puerto_rd(p); }
void z80_out(struct Z80_HOST *g, uint16_t p, uint8_t v) { (void)g; puerto_wr(p, v); }
#endif

#if defined(CORE_SIMPSONS)
/* Copia de z80_init_tables y de lo que hace z80_reset (src/cpu/zruntime.c de Simpsons), que arrastra el despachador
 * del recompilador y no se enlaza aquí. Las tablas de banderas son las mismas. */
uint8_t z80_szp[256];
uint8_t z80_sz[256];
#include "z80_ops.h"
static void iniciar_tablas(void)
{
    for (int i = 0; i < 256; i++) {
        int p = 0;
        for (int b = 0; b < 8; b++) p ^= (i >> b) & 1;
        z80_sz[i] = (uint8_t)((i & 0x80 ? FS : 0) | (i == 0 ? FZ : 0) | (i & (FX | FY)));
        z80_szp[i] = (uint8_t)(z80_sz[i] | (p ? 0 : FP));
    }
}
#endif

static void escribir_estado(int cyc, const uint8_t *b4,
                            uint8_t a, uint8_t f, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t h, uint8_t l,
                            uint16_t af2, uint16_t bc2, uint16_t de2, uint16_t hl2,
                            uint16_t ix, uint16_t iy, uint16_t sp, uint16_t pc, uint8_t i, uint8_t r,
                            int iff1, int iff2, int im, int halted)
{
    printf("%02x%02x%02x%02x %d %02x%02x %02x%02x %02x%02x %02x%02x %04x %04x %04x %04x %04x %04x %04x %04x %02x %02x %d %d %d %d",
           b4[0], b4[1], b4[2], b4[3], cyc, a, f, b, c, d, e, h, l, af2, bc2, de2, hl2, ix, iy, sp, pc, i, r,
           iff1, iff2, im, halted);
    printf(" W%d", nwr);
    for (int k = 0; k < nwr; k++) printf(" %04x=%02x", wr[k].a, wr[k].v);
    printf(" P%d", nio);
    for (int k = 0; k < nio; k++) printf(" %c%04x=%02x", io[k].sal ? 'o' : 'i', io[k].p, io[k].v);
    printf("\n");
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "uso: z80_uno SEMILLA PRUEBAS\n"); return 2; }
    rng_s ^= strtoull(argv[1], NULL, 10) * 0x9E3779B97F4A7C15ULL;
    long n = strtol(argv[2], NULL, 10);
#if defined(CORE_SIMPSONS)
    iniciar_tablas();
    static struct Z80 z;
#else
    static struct Host host;
    static Z80 z;
#endif
    for (long t = 0; t < n; t++) {
        mem_sem = rnd();
        nwr = nio = 0;
        uint64_t r0 = rnd(), r1 = rnd(), r2 = rnd(), r3 = rnd(), r4 = rnd();
        /* categoría de instrucción: llana, CB, ED, DD, FD, DD CB d op, FD CB d op */
        int cat = (int)(rnd() % 8);
        uint8_t bytes[4];
        for (int k = 0; k < 4; k++) bytes[k] = (uint8_t)rnd();
        switch (cat) {
        case 1: bytes[0] = 0xCB; break;
        case 2: bytes[0] = 0xED; break;
        case 3: bytes[0] = 0xDD; break;
        case 4: bytes[0] = 0xFD; break;
        case 5: bytes[0] = 0xDD; bytes[1] = 0xCB; break;
        case 6: bytes[0] = 0xFD; bytes[1] = 0xCB; break;
        default: break;
        }
        pc0 = (uint16_t)r0;
        memcpy(code, bytes, 4);
        uint8_t a = (uint8_t)r1, f = (uint8_t)(r1 >> 8), b = (uint8_t)(r1 >> 16), c = (uint8_t)(r1 >> 24);
        uint8_t d = (uint8_t)(r1 >> 32), e = (uint8_t)(r1 >> 40), h = (uint8_t)(r1 >> 48), l = (uint8_t)(r1 >> 56);
        uint16_t af2 = (uint16_t)r2, bc2 = (uint16_t)(r2 >> 16), de2 = (uint16_t)(r2 >> 32), hl2 = (uint16_t)(r2 >> 48);
        uint16_t ix = (uint16_t)r3, iy = (uint16_t)(r3 >> 16), sp = (uint16_t)(r3 >> 32);
        uint8_t ireg = (uint8_t)(r3 >> 48), rreg = (uint8_t)(r3 >> 56);
        int iff1 = (int)(r4 & 1), iff2 = (int)((r4 >> 1) & 1), im = (int)((r4 >> 2) % 3);
        uint16_t wz = (uint16_t)(r4 >> 16);
#if defined(CORE_SIMPSONS)
        (void)wz;
        memset(&z, 0, sizeof z);
        z.a = a; z.f = f; z.b = b; z.c = c; z.d = d; z.e = e; z.h = h; z.l = l;
        z.a2 = (uint8_t)(af2 >> 8); z.f2 = (uint8_t)af2; z.b2 = (uint8_t)(bc2 >> 8); z.c2 = (uint8_t)bc2;
        z.d2 = (uint8_t)(de2 >> 8); z.e2 = (uint8_t)de2; z.h2 = (uint8_t)(hl2 >> 8); z.l2 = (uint8_t)hl2;
        z.ix = ix; z.iy = iy; z.sp = sp; z.pc = pc0; z.i = ireg; z.r = rreg;
        z.iff1 = (uint8_t)iff1; z.iff2 = (uint8_t)iff2; z.im = (uint8_t)im;
        int cyc = z80_exec(&z);
        escribir_estado(cyc, bytes, z.a, z.f, z.b, z.c, z.d, z.e, z.h, z.l,
                        (uint16_t)(z.a2 << 8 | z.f2), (uint16_t)(z.b2 << 8 | z.c2), (uint16_t)(z.d2 << 8 | z.e2),
                        (uint16_t)(z.h2 << 8 | z.l2), z.ix, z.iy, z.sp, z.pc, z.i, z.r, z.iff1, z.iff2, z.im, z.halted);
#else
        memset(&z, 0, sizeof z);
        z.a = a; z.f = f; z.b = b; z.c = c; z.d = d; z.e = e; z.h = h; z.l = l;
        z.af_ = af2; z.bc_ = bc2; z.de_ = de2; z.hl_ = hl2;
        z.ix = ix; z.iy = iy; z.sp = sp; z.pc = pc0; z.i = ireg; z.r = rreg; z.wz = wz;
        z.iff1 = (uint8_t)iff1; z.iff2 = (uint8_t)iff2; z.im = (uint8_t)im;
        int cyc = z80_step((struct Z80_HOST *)&host, &z);
        escribir_estado(cyc, bytes, z.a, z.f, z.b, z.c, z.d, z.e, z.h, z.l, z.af_, z.bc_, z.de_, z.hl_,
                        z.ix, z.iy, z.sp, z.pc, z.i, z.r, z.iff1, z.iff2, z.im, z.halted);
#endif
    }
    return 0;
}
