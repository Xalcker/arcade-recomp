/*
 * Ejecuta una instrucción por cada prueba de las SingleStepTests del Z80 (github.com/SingleStepTests/z80) en uno de los dos núcleos:
 * el de Simpsons (CORE_SIMPSONS) o el común de retrorecomp que usa Sunset Riders (CORE_COMUN). No compara: lee el estado inicial,
 * ejecuta y escribe el estado final, las escrituras y los accesos a puertos; z80_sst.py los compara con lo que dice la prueba.
 *
 * Entrada, una prueba por línea, todo en decimal:
 *   pc sp a b c d e f h l i r ei wz ix iy af_ bc_ de_ hl_ im p q iff1 iff2  NR [dir val]*NR  NP [puerto val]*NP
 * (NR pares de la RAM inicial; NP lecturas de puerto que la prueba da al núcleo)
 * Salida, una línea por prueba:
 *   ciclos a f b c d e h l i r af_ bc_ de_ hl_ ix iy sp pc iff1 iff2 im wz q p ei halted  W n [dir val]*n  P n [e/s puerto val]*n
 * Los campos que el núcleo no modela (WZ, Q, P y EI en el de Simpsons) salen como -1.
 *
 *   z80_sst < pruebas.txt > resultados.txt
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(CORE_SIMPSONS) || defined(CORE_COMUN)
#include "z80.h"
#else
#error "define CORE_SIMPSONS o CORE_COMUN"
#endif

static uint8_t mem[65536];
static uint16_t cargadas[256];
static int ncarg;
static struct { uint16_t a; uint8_t v; } wr[64];
static int nwr;
static struct { uint16_t p; uint8_t v; int sal; } io[32];
static int nio;
static struct { uint16_t p; uint8_t v; int usado; } lect[32];
static int nlect;

static uint8_t mem_rd(uint16_t a) { return mem[a]; }
static void mem_wr(uint16_t a, uint8_t v)
{
    mem[a] = v;
    if (nwr < 64) { wr[nwr].a = a; wr[nwr].v = v; nwr++; }
}

static uint8_t puerto_rd(uint16_t p)
{
    uint8_t v = 0xFF;
    for (int k = 0; k < nlect; k++)
        if (!lect[k].usado && lect[k].p == p) { v = lect[k].v; lect[k].usado = 1; break; }
    if (nio < 32) { io[nio].p = p; io[nio].v = v; io[nio].sal = 0; nio++; }
    return v;
}

static void puerto_wr(uint16_t p, uint8_t v)
{
    if (nio < 32) { io[nio].p = p; io[nio].v = v; io[nio].sal = 1; nio++; }
}

#if defined(CORE_SIMPSONS)
/* Bus de la máquina (src/cpu/z80.h de Simpsons) */
uint8_t z80_rd(uint16_t a) { return mem_rd(a); }
void z80_wr(uint16_t a, uint8_t v) { mem_wr(a, v); }
uint8_t z80_in(uint16_t p) { return puerto_rd(p); }
void z80_out(uint16_t p, uint8_t v) { puerto_wr(p, v); }

/* Las tablas de banderas las llena z80_reset en zruntime.c de Simpsons, que arrastra el despachador del recompilador y no se
 * enlaza aquí: se llenan igual (z80_uno.c hace lo mismo). */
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
#else
struct Host { int x; };   /* el tipo de la consola (z80_host.h define Z80_HOST como Host) */
uint8_t z80_read(struct Z80_HOST *g, uint16_t a) { (void)g; return mem_rd(a); }
void z80_write(struct Z80_HOST *g, uint16_t a, uint8_t v) { (void)g; mem_wr(a, v); }
uint8_t z80_in(struct Z80_HOST *g, uint16_t p) { (void)g; return puerto_rd(p); }
void z80_out(struct Z80_HOST *g, uint16_t p, uint8_t v) { (void)g; puerto_wr(p, v); }
#endif

static char *cur;
static long sig(void)
{
    char *fin;
    long v = strtol(cur, &fin, 10);
    cur = fin;
    return v;
}

int main(void)
{
    static char linea[8192];
#if defined(CORE_SIMPSONS)
    iniciar_tablas();
    static struct Z80 z;
#else
    static struct Host host;
    static Z80 z;
#endif
    while (fgets(linea, sizeof linea, stdin)) {
        cur = linea;
        for (int k = 0; k < ncarg; k++) mem[cargadas[k]] = 0;
        ncarg = nwr = nio = nlect = 0;
        uint16_t pc = (uint16_t)sig(), sp = (uint16_t)sig();
        uint8_t a = (uint8_t)sig(), b = (uint8_t)sig(), c = (uint8_t)sig(), d = (uint8_t)sig(), e = (uint8_t)sig();
        uint8_t f = (uint8_t)sig(), h = (uint8_t)sig(), l = (uint8_t)sig(), ireg = (uint8_t)sig(), rreg = (uint8_t)sig();
        int ei = (int)sig();
        uint16_t wz = (uint16_t)sig(), ix = (uint16_t)sig(), iy = (uint16_t)sig();
        uint16_t af2 = (uint16_t)sig(), bc2 = (uint16_t)sig(), de2 = (uint16_t)sig(), hl2 = (uint16_t)sig();
        int im = (int)sig(), p = (int)sig(), q = (int)sig(), iff1 = (int)sig(), iff2 = (int)sig();
        int nr = (int)sig();
        for (int k = 0; k < nr; k++) {
            uint16_t ad = (uint16_t)sig();
            mem[ad] = (uint8_t)sig();
            if (ncarg < 256) cargadas[ncarg++] = ad;
        }
        int np = (int)sig();
        for (int k = 0; k < np && k < 32; k++) {
            lect[k].p = (uint16_t)sig();
            lect[k].v = (uint8_t)sig();
            lect[k].usado = 0;
            nlect++;
        }
        int cyc;
        long o_wz, o_q, o_p, o_ei;
#if defined(CORE_SIMPSONS)
        (void)wz; (void)ei; (void)p; (void)q;
        memset(&z, 0, sizeof z);
        z.a = a; z.f = f; z.b = b; z.c = c; z.d = d; z.e = e; z.h = h; z.l = l;
        z.a2 = (uint8_t)(af2 >> 8); z.f2 = (uint8_t)af2; z.b2 = (uint8_t)(bc2 >> 8); z.c2 = (uint8_t)bc2;
        z.d2 = (uint8_t)(de2 >> 8); z.e2 = (uint8_t)de2; z.h2 = (uint8_t)(hl2 >> 8); z.l2 = (uint8_t)hl2;
        z.ix = ix; z.iy = iy; z.sp = sp; z.pc = pc; z.i = ireg; z.r = rreg;
        z.iff1 = (uint8_t)iff1; z.iff2 = (uint8_t)iff2; z.im = (uint8_t)im;
        cyc = z80_exec(&z);
        o_wz = o_q = o_p = o_ei = -1;
        uint16_t o_af2 = (uint16_t)(z.a2 << 8 | z.f2), o_bc2 = (uint16_t)(z.b2 << 8 | z.c2);
        uint16_t o_de2 = (uint16_t)(z.d2 << 8 | z.e2), o_hl2 = (uint16_t)(z.h2 << 8 | z.l2);
#else
        memset(&z, 0, sizeof z);
        z.a = a; z.f = f; z.b = b; z.c = c; z.d = d; z.e = e; z.h = h; z.l = l;
        z.af_ = af2; z.bc_ = bc2; z.de_ = de2; z.hl_ = hl2;
        z.ix = ix; z.iy = iy; z.sp = sp; z.pc = pc; z.i = ireg; z.r = rreg; z.wz = wz;
        z.iff1 = (uint8_t)iff1; z.iff2 = (uint8_t)iff2; z.im = (uint8_t)im;
        z.ei = (uint8_t)ei; z.q = (uint8_t)q; z.p = (uint8_t)p;
        cyc = z80_step((struct Z80_HOST *)&host, &z);
        o_wz = z.wz; o_q = z.q; o_p = z.p; o_ei = z.ei;
        uint16_t o_af2 = z.af_, o_bc2 = z.bc_, o_de2 = z.de_, o_hl2 = z.hl_;
#endif
        printf("%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %ld %ld %ld %ld %d",
               cyc, z.a, z.f, z.b, z.c, z.d, z.e, z.h, z.l, z.i, z.r, o_af2, o_bc2, o_de2, o_hl2, z.ix, z.iy, z.sp, z.pc,
               z.iff1, z.iff2, z.im, o_wz, o_q, o_p, o_ei, z.halted);
        printf(" W %d", nwr);
        for (int k = 0; k < nwr; k++) printf(" %d %d", wr[k].a, wr[k].v);
        printf(" P %d", nio);
        for (int k = 0; k < nio; k++) printf(" %d %d %d", io[k].sal, io[k].p, io[k].v);
        printf("\n");
    }
    return 0;
}
