/*
 * Pruebas del Z80 común (z80.c, z80.h, z80_ops.h). No necesitan ROM de ningún juego ni las SingleStepTests: usan una RAM
 * de 64 KB inventada y valores que salen de la documentación del chip (ciclos T, orden de las escrituras a la pila, banderas,
 * interrupciones, HALT, R, instrucciones de bloque y puertos). Son una comprobación rápida de que el núcleo está entero; la
 * conformidad completa son las SingleStepTests (ver PROCEDENCIA.md).
 *
 *     cc -I pruebas -o test_z80 test_z80.c z80.c && ./test_z80
 *
 * Termina con código 0 si todo pasa y 1 si algo falla.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "z80.h"

struct Placa { int x; };   /* el tipo de la placa (pruebas/z80_host.h define Z80_HOST como Placa) */

static int fallos, comprobaciones;

#define VERIFICAR(cond, ...)                                            \
    do {                                                                \
        comprobaciones++;                                               \
        if (!(cond)) {                                                  \
            fallos++;                                                   \
            printf("FALLO %s:%d: ", __FILE__, __LINE__);                \
            printf(__VA_ARGS__);                                        \
            printf("\n");                                               \
        }                                                               \
    } while (0)

static uint8_t mem[65536];
static struct { uint16_t dir; uint8_t val; } escrituras[32];
static int nesc;
static struct { uint16_t puerto; uint8_t val; int sal; } es[8];
static int nes;
static uint8_t valor_de_entrada = 0xA5;
static struct Placa placa;

uint8_t z80_read(struct Z80_HOST *g, uint16_t a) { (void)g; return mem[a]; }
void z80_write(struct Z80_HOST *g, uint16_t a, uint8_t v)
{
    (void)g;
    mem[a] = v;
    if (nesc < 32) { escrituras[nesc].dir = a; escrituras[nesc].val = v; nesc++; }
}
uint8_t z80_in(struct Z80_HOST *g, uint16_t p)
{
    (void)g;
    if (nes < 8) { es[nes].puerto = p; es[nes].val = valor_de_entrada; es[nes].sal = 0; nes++; }
    return valor_de_entrada;
}
void z80_out(struct Z80_HOST *g, uint16_t p, uint8_t v)
{
    (void)g;
    if (nes < 8) { es[nes].puerto = p; es[nes].val = v; es[nes].sal = 1; nes++; }
}

/* Memoria limpia, registros en el estado de reinicio y el programa `prog` en `dir` */
static void iniciar(Z80 *z, uint16_t dir, const uint8_t *prog, int n)
{
    memset(mem, 0, sizeof mem);
    nesc = nes = 0;
    z80_reset(z);
    z->pc = dir;
    z->sp = 0x8000;
    memcpy(mem + dir, prog, (size_t)n);
}

static int paso(Z80 *z) { return z80_step(&placa, z); }

#define PROGRAMA(z, dir, ...)                                           \
    do {                                                                \
        static const uint8_t p_[] = { __VA_ARGS__ };                    \
        iniciar((z), (dir), p_, (int)sizeof p_);                        \
    } while (0)

static void prueba_reinicio(void)
{
    Z80 z;
    memset(&z, 0xAA, sizeof z);
    z80_reset(&z);
    VERIFICAR(z.a == 0xFF && z.f == 0xFF && z.sp == 0xFFFF && z.pc == 0, "reinicio: A, F, SP y PC (%02X %02X %04X %04X)", z.a, z.f, z.sp, z.pc);
    VERIFICAR(z.b == 0 && z.ix == 0 && z.iff1 == 0 && z.iff2 == 0 && z.im == 0 && z.halted == 0 && z.irq == 0 && z.nmi == 0 && z.r == 0 && z.i == 0,
              "reinicio: el resto en cero");
}

static void prueba_ciclos_basicos(void)
{
    Z80 z;
    int t;
    PROGRAMA(&z, 0, 0x00);                 /* NOP */
    t = paso(&z);
    VERIFICAR(t == 4 && z.pc == 1, "NOP: %d T, PC %04X", t, z.pc);
    PROGRAMA(&z, 0, 0x3E, 0x42);           /* LD A,n */
    t = paso(&z);
    VERIFICAR(t == 7 && z.a == 0x42 && z.pc == 2, "LD A,n: %d T, A %02X, PC %04X", t, z.a, z.pc);
    PROGRAMA(&z, 0, 0xDD, 0x36, 0x05, 0x99);   /* LD (IX+5),n: 19 T (el Z80 de Simpsons antes del núcleo común contaba 22) */
    z.ix = 0x2000;
    t = paso(&z);
    VERIFICAR(t == 19 && mem[0x2005] == 0x99 && z.pc == 4, "LD (IX+d),n: %d T, memoria %02X, PC %04X", t, mem[0x2005], z.pc);
}

static void prueba_suma_y_banderas(void)
{
    Z80 z;
    int t;
    PROGRAMA(&z, 0, 0xC6, 0x01);           /* ADD A,1 con A = 0x7F: 0x80, con desbordamiento y acarreo de medio byte */
    z.a = 0x7F;
    z.f = 0;
    t = paso(&z);
    VERIFICAR(t == 7 && z.a == 0x80 && z.f == 0x94, "ADD A,n: %d T, A %02X, F %02X (esperado 80 y 94: S, H y P/V)", t, z.a, z.f);
    PROGRAMA(&z, 0, 0xC6, 0x01);           /* 0xFF + 1 = 0: Z, H y C */
    z.a = 0xFF;
    z.f = 0;
    paso(&z);
    VERIFICAR(z.a == 0 && z.f == 0x51, "ADD A,n con acarreo: A %02X, F %02X (esperado 00 y 51: Z, H y C)", z.a, z.f);
}

/* La pila escribe primero el byte alto, en SP-1, y luego el bajo, en SP-2 */
static void prueba_orden_de_la_pila(void)
{
    Z80 z;
    int t;
    PROGRAMA(&z, 0x100, 0xC5);             /* PUSH BC */
    z.b = 0x12;
    z.c = 0x34;
    t = paso(&z);
    VERIFICAR(t == 11 && z.sp == 0x7FFE, "PUSH: %d T, SP %04X", t, z.sp);
    VERIFICAR(nesc == 2 && escrituras[0].dir == 0x7FFF && escrituras[0].val == 0x12 && escrituras[1].dir == 0x7FFE && escrituras[1].val == 0x34,
              "PUSH: el byte alto va primero (escrituras %d: %04X=%02X, %04X=%02X)", nesc, escrituras[0].dir, escrituras[0].val, escrituras[1].dir, escrituras[1].val);
    PROGRAMA(&z, 0x100, 0xCD, 0x00, 0x40); /* CALL 4000h */
    t = paso(&z);
    VERIFICAR(t == 17 && z.pc == 0x4000 && z.sp == 0x7FFE, "CALL: %d T, PC %04X, SP %04X", t, z.pc, z.sp);
    VERIFICAR(nesc == 2 && escrituras[0].dir == 0x7FFF && escrituras[0].val == 0x01 && escrituras[1].dir == 0x7FFE && escrituras[1].val == 0x03,
              "CALL: apila 0103h con el byte alto primero");
    PROGRAMA(&z, 0x200, 0xFF);             /* RST 38h */
    t = paso(&z);
    VERIFICAR(t == 11 && z.pc == 0x38 && nesc == 2 && escrituras[0].dir == 0x7FFF && escrituras[0].val == 0x02 && escrituras[1].val == 0x01,
              "RST 38h: %d T, PC %04X, apila 0201h", t, z.pc);
}

/* EX (SP),HL: solo el estado final. El orden de sus dos escrituras es un defecto conocido del núcleo común, aguas arriba (ver
 * PROCEDENCIA.md): escribe SP y luego SP+1 y el chip escribe primero SP+1. */
static void prueba_ex_sp_hl(void)
{
    Z80 z;
    int t;
    PROGRAMA(&z, 0, 0xE3);
    mem[0x8000] = 0x34;
    mem[0x8001] = 0x12;
    z.h = 0xAB;
    z.l = 0xCD;
    t = paso(&z);
    VERIFICAR(t == 19 && z.h == 0x12 && z.l == 0x34 && mem[0x8000] == 0xCD && mem[0x8001] == 0xAB,
              "EX (SP),HL: %d T, HL %02X%02X, pila %02X%02X", t, z.h, z.l, mem[0x8001], mem[0x8000]);
}

static void prueba_interrupciones(void)
{
    Z80 z;
    int t;
    /* IM 1: entra en 0038h con 13 T, apila el PC y borra IFF1 y IFF2 */
    PROGRAMA(&z, 0x1234, 0x00);
    z.irq = 1; z.iff1 = z.iff2 = 1; z.im = 1;
    t = paso(&z);
    VERIFICAR(t == 13 && z.pc == 0x38 && z.iff1 == 0 && z.iff2 == 0 && mem[0x7FFF] == 0x12 && mem[0x7FFE] == 0x34 && z.sp == 0x7FFE,
              "IM 1: %d T, PC %04X, IFF %d%d, apila %02X%02X", t, z.pc, z.iff1, z.iff2, mem[0x7FFF], mem[0x7FFE]);
    /* IM 2: el vector sale de I y del bus (FFh), 19 T */
    PROGRAMA(&z, 0x1234, 0x00);
    z.irq = 1; z.iff1 = z.iff2 = 1; z.im = 2; z.i = 0x40;
    mem[0x40FF] = 0x00;
    mem[0x4100] = 0x90;
    t = paso(&z);
    VERIFICAR(t == 19 && z.pc == 0x9000, "IM 2: %d T, PC %04X", t, z.pc);
    /* Con IFF1 en cero no se atiende y la instrucción corre */
    PROGRAMA(&z, 0, 0x00);
    z.irq = 1; z.iff1 = 0; z.im = 1;
    t = paso(&z);
    VERIFICAR(t == 4 && z.pc == 1, "INT enmascarada: %d T, PC %04X", t, z.pc);
    /* La instrucción que sigue a EI no se interrumpe */
    PROGRAMA(&z, 0, 0xFB, 0x00, 0x00);     /* EI; NOP; NOP */
    z.irq = 1; z.im = 1;
    t = paso(&z);
    VERIFICAR(t == 4 && z.iff1 == 1 && z.pc == 1, "EI: %d T, IFF1 %d, PC %04X", t, z.iff1, z.pc);
    t = paso(&z);
    VERIFICAR(t == 4 && z.pc == 2, "la instrucción tras EI corre sin interrupción: %d T, PC %04X", t, z.pc);
    t = paso(&z);
    VERIFICAR(t == 13 && z.pc == 0x38, "y la siguiente sí se interrumpe: %d T, PC %04X", t, z.pc);
    /* NMI: 11 T, a 0066h, borra IFF1 y deja IFF2 */
    PROGRAMA(&z, 0x1234, 0x00);
    z.nmi = 1; z.iff1 = z.iff2 = 1;
    t = paso(&z);
    VERIFICAR(t == 11 && z.pc == 0x66 && z.iff1 == 0 && z.iff2 == 1 && z.nmi == 0 && mem[0x7FFF] == 0x12 && mem[0x7FFE] == 0x34,
              "NMI: %d T, PC %04X, IFF %d%d, NMI %d", t, z.pc, z.iff1, z.iff2, z.nmi);
}

/* HALT deja el PC en la instrucción siguiente; con la interrupción se apila esa */
static void prueba_halt(void)
{
    Z80 z;
    int t;
    PROGRAMA(&z, 0x100, 0x76);
    t = paso(&z);
    VERIFICAR(t == 4 && z.halted == 1 && z.pc == 0x101, "HALT: %d T, halted %d, PC %04X", t, z.halted, z.pc);
    t = paso(&z);
    VERIFICAR(t == 4 && z.halted == 1 && z.pc == 0x101, "HALT sigue: %d T, PC %04X", t, z.pc);
    z.irq = 1; z.iff1 = z.iff2 = 1; z.im = 1;
    t = paso(&z);
    VERIFICAR(t == 13 && z.halted == 0 && z.pc == 0x38 && mem[0x7FFF] == 0x01 && mem[0x7FFE] == 0x01,
              "HALT con INT: %d T, halted %d, PC %04X, apila %02X%02X (esperado 0101)", t, z.halted, z.pc, mem[0x7FFF], mem[0x7FFE]);
}

/* R cuenta una por cada byte de código de operación: dos con los prefijos CB, ED, DD y FD; mantiene el bit 7 */
static void prueba_registro_r(void)
{
    Z80 z;
    PROGRAMA(&z, 0, 0x00);
    paso(&z);
    VERIFICAR(z.r == 1, "R tras NOP: %02X", z.r);
    PROGRAMA(&z, 0, 0xCB, 0x00);           /* RLC B */
    paso(&z);
    VERIFICAR(z.r == 2, "R tras un CB: %02X (el Z80 de Simpsons antes del núcleo común sumaba 1)", z.r);
    PROGRAMA(&z, 0, 0xDD, 0x21, 0x00, 0x10);   /* LD IX,nn */
    paso(&z);
    VERIFICAR(z.r == 2, "R tras un DD: %02X", z.r);
    PROGRAMA(&z, 0, 0x00);
    z.r = 0xFF;
    paso(&z);
    VERIFICAR(z.r == 0x80, "R conserva el bit 7: %02X", z.r);
    PROGRAMA(&z, 0, 0x00);
    z.r = 0x7F;
    paso(&z);
    VERIFICAR(z.r == 0x00, "R da la vuelta en 7 bits: %02X", z.r);
}

static void prueba_ldir(void)
{
    Z80 z;
    int t;
    PROGRAMA(&z, 0, 0xED, 0xB0);           /* LDIR */
    mem[0x1000] = 0xAA;
    mem[0x1001] = 0xBB;
    z.h = 0x10; z.l = 0x00; z.d = 0x20; z.e = 0x00; z.b = 0; z.c = 2;
    t = paso(&z);
    VERIFICAR(t == 21 && z.pc == 0 && z.c == 1 && mem[0x2000] == 0xAA, "LDIR, primera vuelta: %d T, PC %04X, BC %02X%02X", t, z.pc, z.b, z.c);
    t = paso(&z);
    VERIFICAR(t == 16 && z.pc == 2 && z.b == 0 && z.c == 0 && mem[0x2001] == 0xBB, "LDIR, última vuelta: %d T, PC %04X, BC %02X%02X", t, z.pc, z.b, z.c);
}

static void prueba_puertos(void)
{
    Z80 z;
    int t;
    PROGRAMA(&z, 0, 0xD3, 0x7F);           /* OUT (7Fh),A */
    z.a = 0x55;
    t = paso(&z);
    VERIFICAR(t == 11 && nes == 1 && es[0].sal == 1 && (es[0].puerto & 0xFF) == 0x7F && es[0].val == 0x55,
              "OUT (n),A: %d T, %d accesos, puerto %04X, valor %02X", t, nes, es[0].puerto, es[0].val);
    PROGRAMA(&z, 0, 0xDB, 0x7F);           /* IN A,(7Fh) */
    z.a = 0x00;
    valor_de_entrada = 0xC3;
    t = paso(&z);
    VERIFICAR(t == 11 && nes == 1 && es[0].sal == 0 && (es[0].puerto & 0xFF) == 0x7F && z.a == 0xC3,
              "IN A,(n): %d T, %d accesos, A %02X", t, nes, z.a);
}

int main(void)
{
    prueba_reinicio();
    prueba_ciclos_basicos();
    prueba_suma_y_banderas();
    prueba_orden_de_la_pila();
    prueba_ex_sp_hl();
    prueba_interrupciones();
    prueba_halt();
    prueba_registro_r();
    prueba_ldir();
    prueba_puertos();
    printf("%d comprobaciones, %d fallos\n", comprobaciones, fallos);
    return fallos ? 1 : 0;
}
