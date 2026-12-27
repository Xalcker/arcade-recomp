/*
 * Pruebas del 68000 común (nucleos/m68k), sin ROM de ningún juego ni SingleStepTests: lo que tiene que cumplir el núcleo
 * en una placa mínima con 16 MB de memoria plana (pruebas/placa.h). Cada instrucción se mide en ciclos del 68000 con las
 * cifras del manual de Motorola (el 4 por acceso al bus ya viene en el bus de prueba) y las excepciones, con el orden en
 * que apilan el PC y el SR. Las SingleStepTests (test_m68k.py, con SST_M68K) comprueban lo mismo a escala, con 1 000 058 casos.
 *
 *   clang -std=c99 -Wall -Wextra -I pruebas -o test_m68k test_m68k.c m68k.c m68k_dis.c && ./test_m68k
 */
#include <stdio.h>
#include <string.h>

#include "m68k_dis.h"
#include "m68k_ops.h"

/* --- Bus de prueba: 16 MB planos, con registro de escrituras y de reconocimientos de interrupción --- */

static u8 mem[1 << 24];
static Placa g;

typedef struct { u32 addr; int palabra; u32 val; int tas; } Esc;
static Esc esc[256];
static int nesc;
static int n_reset_line, n_ack, ultimo_ack;

static u16 r16(u32 a) { return (u16)(mem[a & 0xFFFFFF] << 8 | mem[(a + 1) & 0xFFFFFF]); }
static u32 r32(u32 a) { return (u32)r16(a) << 16 | r16(a + 2); }
static void w16(u32 a, u16 v) { mem[a & 0xFFFFFF] = (u8)(v >> 8); mem[(a + 1) & 0xFFFFFF] = (u8)v; }
static void w32(u32 a, u32 v) { w16(a, (u16)(v >> 16)); w16(a + 2, (u16)v); }

uint16_t m68k_fetch(Placa *p, uint32_t a) { p->cyc += 4; return r16(a); }
uint16_t m68k_rd16(Placa *p, uint32_t a) { p->cyc += 4; return r16(a); }
uint8_t  m68k_rd8(Placa *p, uint32_t a) { p->cyc += 4; return mem[a & 0xFFFFFF]; }
uint16_t m68k_peek16(Placa *p, uint32_t a) { (void)p; return r16(a); }
void m68k_wr16(Placa *p, uint32_t a, uint16_t v)
{
    p->cyc += 4;
    if (nesc < 256) esc[nesc++] = (Esc){ a, 1, v, 0 };
    w16(a, v);
}
void m68k_wr8(Placa *p, uint32_t a, uint8_t v)
{
    p->cyc += 4;
    if (nesc < 256) esc[nesc++] = (Esc){ a, 0, v, p->cpu.tas };
    mem[a & 0xFFFFFF] = v;
}
void m68k_reset_line(Placa *p) { (void)p; n_reset_line++; }
void m68k_int_ack(Placa *p, int level) { (void)p; n_ack++; ultimo_ack = level; }

/* --- Comprobaciones --- */

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

/* Memoria y CPU en limpio, con la pila en `ssp`, el programa en `pc` y el reset hecho (40 ciclos, que no cuentan) */
static void arranque(u32 ssp, u32 pc, const u16 *prog, int n)
{
    memset(mem, 0, sizeof mem);
    memset(&g, 0, sizeof g);
    w32(0, ssp);
    w32(4, pc);
    for (int i = 0; i < n; i++) w16(pc + 2u * (u32)i, prog[i]);
    m68k_reset(&g);
    g.cyc = 0;
    nesc = 0;
}
#define PROG(...) (const u16[]){ __VA_ARGS__ }
#define ARRANQUE(ssp, pc, ...) arranque((ssp), (pc), PROG(__VA_ARGS__), (int)(sizeof PROG(__VA_ARGS__) / sizeof(u16)))

static void vector(int n, u32 manejador) { w32((u32)n * 4u, manejador); }
static int paso(void) { return m68k_step(&g); }

/* --- Reinicio --- */

static void t_reinicio(void)
{
    memset(mem, 0, sizeof mem);
    memset(&g, 0, sizeof g);
    w32(0, 0x2000);
    w32(4, 0x400);
    w16(0x400, 0x4E71);
    w16(0x402, 0x7001);
    m68k_reset(&g);
    CHECK(g.cpu.a[7] == 0x2000 && g.cpu.pc == 0x400, "SSP %X, PC %X", g.cpu.a[7], g.cpu.pc);
    CHECK(g.cpu.s == 1 && g.cpu.ipm == 7 && g.cpu.t == 0 && g.cpu.halted == 0 && g.cpu.stopped == 0, "estado tras el reset");
    CHECK(g.cpu.ir == 0x4E71 && g.cpu.irc == 0x7001, "la cola de prefetch: %04X %04X", g.cpu.ir, g.cpu.irc);
    CHECK(g.cyc == 40, "el reset son 40 ciclos, salen %llu", (unsigned long long)g.cyc);
}

/* --- Instrucciones: ciclos, resultado y banderas --- */

static void t_nop_y_moveq(void)
{
    ARRANQUE(0x2000, 0x400, 0x4E71, 0x70FF, 0x7600);
    CHECK(paso() == 4 && g.cpu.pc == 0x402, "NOP: 4 ciclos y PC 402 (PC %X)", g.cpu.pc);
    CHECK(paso() == 4 && g.cpu.d[0] == 0xFFFFFFFFu, "MOVEQ #-1,D0: 4 ciclos (D0 %X)", g.cpu.d[0]);
    CHECK(g.cpu.fn == 1 && g.cpu.fz == 0 && g.cpu.fv == 0 && g.cpu.fc == 0, "MOVEQ: N=1, Z=0");
    g.cpu.d[3] = 0x1234;
    paso();
    CHECK(g.cpu.d[3] == 0 && g.cpu.fz == 1 && g.cpu.fn == 0, "MOVEQ #0,D3: Z=1");
}

static void t_aritmetica(void)
{
    /* ADD.W D1,D0 con desbordamiento: solo la palabra baja, V y N, sin acarreo */
    ARRANQUE(0x2000, 0x400, 0xD041);
    g.cpu.d[0] = 0x12347FFFu; g.cpu.d[1] = 1;
    CHECK(paso() == 4, "ADD.W Dn,Dn: 4 ciclos");
    CHECK(g.cpu.d[0] == 0x12348000u, "ADD.W conserva la palabra alta: %X", g.cpu.d[0]);
    CHECK(g.cpu.fv == 1 && g.cpu.fn == 1 && g.cpu.fz == 0 && g.cpu.fc == 0 && g.cpu.fx == 0, "ADD.W: V=1 N=1");

    /* ADD.L: acarreo, X y Z */
    ARRANQUE(0x2000, 0x400, 0xD081);
    g.cpu.d[0] = 0xFFFFFFFFu; g.cpu.d[1] = 1;
    CHECK(paso() == 8, "ADD.L Dn,Dn: 8 ciclos");
    CHECK(g.cpu.d[0] == 0 && g.cpu.fc == 1 && g.cpu.fx == 1 && g.cpu.fz == 1 && g.cpu.fv == 0, "ADD.L: C=1 X=1 Z=1");

    /* SUBQ.W #1,D0: préstamo en la palabra baja, la alta no se toca */
    ARRANQUE(0x2000, 0x400, 0x5340);
    g.cpu.d[0] = 0x00010000u;
    CHECK(paso() == 4, "SUBQ.W: 4 ciclos");
    CHECK(g.cpu.d[0] == 0x0001FFFFu && g.cpu.fc == 1 && g.cpu.fx == 1 && g.cpu.fn == 1, "SUBQ.W #1: %X", g.cpu.d[0]);

    /* ADDQ.L #1,D0: 8 ciclos */
    ARRANQUE(0x2000, 0x400, 0x5280);
    g.cpu.d[0] = 0x7FFFFFFFu;
    CHECK(paso() == 8 && g.cpu.d[0] == 0x80000000u && g.cpu.fv == 1 && g.cpu.fn == 1, "ADDQ.L #1,Dn: 8 ciclos y desbordamiento");

    /* ADDQ.L #1,A0: suma los 32 bits y no toca las banderas. Los ciclos (6 en las SingleStepTests, que el núcleo cumple;
     * el manual de Motorola da 8) no se comprueban aquí */
    ARRANQUE(0x2000, 0x400, 0x5288);
    g.cpu.a[0] = 0x1000; g.cpu.fc = 1; g.cpu.fz = 1;
    paso();
    CHECK(g.cpu.a[0] == 0x1001 && g.cpu.fc == 1 && g.cpu.fz == 1 && g.cpu.fn == 0, "ADDQ a An no toca las banderas");

    /* CMP.W D1,D0: no cambia D0 */
    ARRANQUE(0x2000, 0x400, 0xB041);
    g.cpu.d[0] = 5; g.cpu.d[1] = 5;
    CHECK(paso() == 4 && g.cpu.d[0] == 5 && g.cpu.fz == 1 && g.cpu.fc == 0, "CMP.W: Z=1 y D0 igual");

    /* MULU: 38 + 2n ciclos, con n los unos del origen */
    ARRANQUE(0x2000, 0x400, 0xC0C1);
    g.cpu.d[0] = 3; g.cpu.d[1] = 4;
    CHECK(paso() == 40 && g.cpu.d[0] == 12, "MULU #4: 40 ciclos y 12 (D0 %u)", g.cpu.d[0]);

    /* DIVU: cociente en la palabra baja y resto en la alta */
    ARRANQUE(0x2000, 0x400, 0x80C1);
    g.cpu.d[0] = 100; g.cpu.d[1] = 7;
    paso();
    CHECK(g.cpu.d[0] == 0x0002000Eu, "DIVU 100/7: resto 2, cociente 14 (D0 %08X)", g.cpu.d[0]);
}

static void t_datos(void)
{
    ARRANQUE(0x2000, 0x400, 0x4840, 0x4880, 0xC141);
    g.cpu.d[0] = 0x12345678u;
    CHECK(paso() == 4 && g.cpu.d[0] == 0x56781234u, "SWAP: 4 ciclos y las mitades cambiadas (%X)", g.cpu.d[0]);
    g.cpu.d[0] = 0xFFFF0080u;
    CHECK(paso() == 4 && g.cpu.d[0] == 0xFFFFFF80u && g.cpu.fn == 1, "EXT.W: signo del byte (%X)", g.cpu.d[0]);
    g.cpu.d[0] = 1; g.cpu.d[1] = 2;
    CHECK(paso() == 6 && g.cpu.d[0] == 2 && g.cpu.d[1] == 1, "EXG: 6 ciclos");

    /* LEA 8(A0),A1 */
    ARRANQUE(0x2000, 0x400, 0x43E8, 0x0008);
    g.cpu.a[0] = 0x3000;
    CHECK(paso() == 8 && g.cpu.a[1] == 0x3008, "LEA d16(An),An: 8 ciclos (A1 %X)", g.cpu.a[1]);
}

static void t_escrituras(void)
{
    /* MOVE.L D0,(A0): primero la palabra alta, después la baja */
    ARRANQUE(0x2000, 0x400, 0x2080);
    g.cpu.d[0] = 0xAABBCCDDu; g.cpu.a[0] = 0x3000;
    CHECK(paso() == 12, "MOVE.L Dn,(An): 12 ciclos");
    CHECK(nesc == 2 && esc[0].addr == 0x3000 && esc[0].val == 0xAABB && esc[1].addr == 0x3002 && esc[1].val == 0xCCDD,
          "MOVE.L escribe la palabra alta y luego la baja (%d escrituras)", nesc);

    /* MOVE.B D0,(A0) */
    ARRANQUE(0x2000, 0x400, 0x1080);
    g.cpu.d[0] = 0x1234AB; g.cpu.a[0] = 0x3001;
    CHECK(paso() == 8 && mem[0x3001] == 0xAB && nesc == 1 && !esc[0].palabra, "MOVE.B Dn,(An): 8 ciclos, un byte");

    /* TAS: la escritura va marcada (la placa decide si la hace) y sube el bit 7 */
    ARRANQUE(0x2000, 0x400, 0x4AD0);
    g.cpu.a[0] = 0x3000; mem[0x3000] = 0x05;
    paso();
    CHECK(mem[0x3000] == 0x85 && nesc == 1 && esc[0].tas == 1, "TAS: escribe 85 con la marca tas (%02X, %d)", mem[0x3000], nesc ? esc[0].tas : -1);
    CHECK(g.cpu.fn == 0 && g.cpu.fz == 0, "TAS: banderas del valor leído (05)");
    CHECK(g.cpu.tas == 0, "TAS: la marca vuelve a 0");
}

static void t_saltos(void)
{
    /* BRA.B */
    ARRANQUE(0x2000, 0x400, 0x6004);
    CHECK(paso() == 10 && g.cpu.pc == 0x406, "BRA.B: 10 ciclos y PC 406 (PC %X)", g.cpu.pc);

    /* Bcc no tomado (8) y tomado (10) */
    ARRANQUE(0x2000, 0x400, 0x6704);
    CHECK(paso() == 8 && g.cpu.pc == 0x402, "BEQ.B no tomado: 8 ciclos");
    ARRANQUE(0x2000, 0x400, 0x6704);
    g.cpu.fz = 1;
    CHECK(paso() == 10 && g.cpu.pc == 0x406, "BEQ.B tomado: 10 ciclos");

    /* BSR.B y RTS */
    ARRANQUE(0x2000, 0x400, 0x6104);
    w16(0x406, 0x4E75);
    g.cpu.ir = 0x6104;
    CHECK(paso() == 18 && g.cpu.pc == 0x406, "BSR.B: 18 ciclos y PC 406");
    CHECK(g.cpu.a[7] == 0x1FFC && r32(0x1FFC) == 0x402, "BSR apila la dirección de vuelta 402 (SP %X, [SP] %X)", g.cpu.a[7], r32(g.cpu.a[7]));
    CHECK(paso() == 16 && g.cpu.pc == 0x402 && g.cpu.a[7] == 0x2000, "RTS: 16 ciclos y vuelve a 402");

    /* JMP (A0) y JSR (A0) */
    ARRANQUE(0x2000, 0x400, 0x4ED0);
    g.cpu.a[0] = 0x800;
    CHECK(paso() == 8 && g.cpu.pc == 0x800, "JMP (An): 8 ciclos");
    ARRANQUE(0x2000, 0x400, 0x4E90);
    g.cpu.a[0] = 0x800;
    CHECK(paso() == 16 && g.cpu.pc == 0x800 && r32(0x1FFC) == 0x402, "JSR (An): 16 ciclos y apila 402");

    /* DBF D0,(sí mismo): tomado con 10 ciclos mientras D0 no llegue a -1; al salir, 14 */
    ARRANQUE(0x2000, 0x400, 0x51C8, 0xFFFE);
    g.cpu.d[0] = 0x00010001u;
    CHECK(paso() == 10 && g.cpu.pc == 0x400 && (g.cpu.d[0] & 0xFFFF) == 0, "DBF tomado: 10 ciclos");
    CHECK(paso() == 14 && g.cpu.pc == 0x404 && (g.cpu.d[0] & 0xFFFF) == 0xFFFF && g.cpu.d[0] >> 16 == 1, "DBF al salir: 14 ciclos, D0.W = FFFF y la palabra alta intacta");
}

/* --- Excepciones: vectores, pila y ciclos --- */

static void t_excepciones(void)
{
    /* TRAP #3: 34 ciclos, vector 35, pila con el SR y el PC de vuelta */
    ARRANQUE(0x2000, 0x400, 0x4E43);
    vector(VEC_TRAP0 + 3, 0x900);
    CHECK(paso() == 34, "TRAP: 34 ciclos");
    CHECK(g.cpu.pc == 0x900 && g.cpu.a[7] == 0x1FFA && g.cpu.s == 1, "TRAP: salta a 900 con SP 1FFA (PC %X, SP %X)", g.cpu.pc, g.cpu.a[7]);
    CHECK(r16(0x1FFA) == 0x2700 && r32(0x1FFC) == 0x402, "TRAP apila el SR (2700) y la vuelta (402): %04X %08X", r16(0x1FFA), r32(0x1FFC));
    CHECK(g.exc_count[VEC_TRAP0 + 3] == 1, "TRAP: una excepción contada");
    /* orden de las tres escrituras: PC bajo, SR, PC alto */
    CHECK(nesc == 3 && esc[0].addr == 0x1FFE && esc[1].addr == 0x1FFA && esc[2].addr == 0x1FFC, "orden de la pila: PC bajo, SR, PC alto (%d)", nesc);

    /* División por cero, instrucción ilegal, línea A y línea F */
    ARRANQUE(0x2000, 0x400, 0x80C1);
    vector(VEC_ZERODIV, 0x900);
    g.cpu.d[0] = 10; g.cpu.d[1] = 0;
    paso();
    CHECK(g.cpu.pc == 0x900 && g.exc_count[VEC_ZERODIV] == 1, "DIVU entre cero: vector 5");
    CHECK(r32(g.cpu.a[7] + 2) == 0x402, "DIVU entre cero: se apila la instrucción siguiente (%X)", r32(g.cpu.a[7] + 2));
    static const struct { u16 op; int vec; } ilegales[] = {
        { 0x4AFC, VEC_ILLEGAL }, { 0xA123, VEC_LINEA }, { 0xF123, VEC_LINEF }
    };
    for (int i = 0; i < 3; i++) {
        ARRANQUE(0x2000, 0x400, ilegales[i].op);
        vector(ilegales[i].vec, 0x900);
        paso();
        CHECK(g.cpu.pc == 0x900 && g.exc_count[ilegales[i].vec] == 1, "opcode %04X: vector %d", ilegales[i].op, ilegales[i].vec);
    }

    /* CHK: fuera de rango por arriba (N=0) y negativo (N=1) */
    ARRANQUE(0x2000, 0x400, 0x4181);
    vector(VEC_CHK, 0x900);
    g.cpu.d[0] = 5; g.cpu.d[1] = 3;
    paso();
    CHECK(g.cpu.pc == 0x900 && g.exc_count[VEC_CHK] == 1 && g.cpu.fn == 0, "CHK por arriba: vector 6 y N=0");
    ARRANQUE(0x2000, 0x400, 0x4181);
    vector(VEC_CHK, 0x900);
    g.cpu.d[0] = 0xFFFF; g.cpu.d[1] = 3;
    paso();
    CHECK(g.cpu.pc == 0x900 && g.cpu.fn == 1, "CHK negativo: N=1");

    /* TRAPV: solo con V */
    ARRANQUE(0x2000, 0x400, 0x4E76);
    vector(VEC_TRAPV, 0x900);
    CHECK(paso() == 4 && g.cpu.pc == 0x402, "TRAPV sin V: 4 ciclos, no hace nada");
    ARRANQUE(0x2000, 0x400, 0x4E76);
    vector(VEC_TRAPV, 0x900);
    g.cpu.fv = 1;
    paso();
    CHECK(g.cpu.pc == 0x900 && g.exc_count[VEC_TRAPV] == 1, "TRAPV con V: vector 7");

    /* Privilegio: STOP en modo usuario */
    ARRANQUE(0x2000, 0x400, 0x4E72, 0x2000);
    vector(VEC_PRIV, 0x900);
    g.cpu.a[7] = 0x1800;
    m68k_set_sr(&g.cpu, 0x0004);              /* usuario, con Z; la pila de supervisor pasa a ser la de arriba */
    g.cpu.osp = 0x2000;
    paso();
    CHECK(g.cpu.pc == 0x900 && g.exc_count[VEC_PRIV] == 1 && g.cpu.s == 1, "STOP en usuario: violación de privilegio (vector 8)");
    CHECK(r16(g.cpu.a[7]) == 0x0004, "la violación apila el SR de usuario (0004): %04X", r16(g.cpu.a[7]));

    /* Traza: tras una instrucción con T=1, la excepción del vector 9 */
    ARRANQUE(0x2000, 0x400, 0x4E71, 0x4E71);
    vector(VEC_TRACE, 0x900);
    m68k_set_sr(&g.cpu, 0xA000);
    paso();
    CHECK(g.cpu.pc == 0x900 && g.exc_count[VEC_TRACE] == 1 && g.cpu.t == 0, "traza: tras el NOP, vector 9 y T=0");
    CHECK(r16(g.cpu.a[7]) == 0xA000 && r32(g.cpu.a[7] + 2) == 0x402, "la traza apila el SR con T (A000) y el PC siguiente (402)");

    /* RTE: SR y PC desde la pila, 20 ciclos */
    ARRANQUE(0x2000, 0x400, 0x4E73);
    g.cpu.a[7] = 0x1FFA;
    w16(0x1FFA, 0x0015); w32(0x1FFC, 0x800);
    CHECK(paso() == 20, "RTE: 20 ciclos");
    CHECK(g.cpu.pc == 0x800 && m68k_get_sr(&g.cpu) == 0x0015 && g.cpu.s == 0, "RTE: vuelve a 800 en usuario con el CCR 15");

    /* RESET: reinicia los periféricos, 132 ciclos */
    ARRANQUE(0x2000, 0x400, 0x4E70);
    CHECK(paso() == 132 && n_reset_line == 1, "RESET: 132 ciclos y la línea de reset a los periféricos");
}

static void t_error_de_direccion(void)
{
    /* MOVE.W (A0),D0 con A0 impar: error de dirección, marco de 14 bytes */
    ARRANQUE(0x2000, 0x400, 0x3010);
    vector(VEC_ADDRESS, 0x900);
    g.cpu.a[0] = 0x3001;
    paso();
    CHECK(g.exc_count[VEC_ADDRESS] == 1 && g.cpu.pc == 0x900, "error de dirección: vector 3 (PC %X)", g.cpu.pc);
    CHECK(g.cpu.a[7] == 0x2000 - 14, "marco de 14 bytes (SP %X)", g.cpu.a[7]);
    CHECK(r16(g.cpu.a[7] + 2) == 0 && r16(g.cpu.a[7] + 4) == 0x3001, "dirección que falló: 003001 (%04X %04X)", r16(g.cpu.a[7] + 2), r16(g.cpu.a[7] + 4));
    CHECK(r16(g.cpu.a[7] + 6) == 0x3010, "la instrucción que falló en el marco: %04X", r16(g.cpu.a[7] + 6));
    CHECK((r16(g.cpu.a[7]) & 0x1F) == (0x10 | 4 | 1), "palabra de estado: lectura, supervisor, datos (%04X)", r16(g.cpu.a[7]));
    CHECK(g.cpu.d[0] == 0, "D0 no cambia");

    /* El PC que se apila va por delante de la instrucción según lo que lleve leído: medido en MAME, un caso de cada clase */
    static const struct { u16 op, e1; u32 dir; int adelanto; u16 ir; u32 a0; } marcos[] = {
        { 0x3010, 0, 0x3001, 2, 0x3010, 0x3001 },               /* MOVE.W (A0),D0 */
        { 0x3020, 0, 0x2FFF, 4, 0x3020, 0x2FFF },               /* MOVE.W -(A0),D0 */
        { 0x3038, 0x3001, 0x3001, 4, 0x3038, 0x3001 },          /* MOVE.W ($3001).W,D0 */
        { 0x3080, 0, 0x3001, 4, 0x3080, 0x3001 },               /* MOVE.W D0,(A0) */
        { 0x3100, 0x4E71, 0x2FFF, 4, 0x4E71, 0x2FFF },          /* MOVE.W D0,-(A0): apila ya la instrucción siguiente */
        { 0x2100, 0, 0x2FFF, 4, 0x2100, 0x3001 },               /* MOVE.L D0,-(A0): el registro no cambia */
        { 0x4C98, 1, 0x3001, 6, 0x4C98, 0x3001 },               /* MOVEM.W (A0)+,D0 */
        { 0x4ED0, 0, 0x3001, 2, 0x4ED0, 0x3001 },               /* JMP (A0) */
        { 0x51C8, 1, 0x403, 4, 0x51C8, 0x3001 },                /* DBRA D0,*+3 */
    };
    for (size_t i = 0; i < sizeof marcos / sizeof marcos[0]; i++) {
        ARRANQUE(0x2000, 0x400, marcos[i].op, marcos[i].e1);
        vector(VEC_ADDRESS, 0x900);
        g.cpu.a[0] = 0x3001;
        g.cpu.d[0] = 0x10;
        paso();
        const u32 sp = g.cpu.a[7];
        CHECK(r32(sp + 10) == 0x400u + (u32)marcos[i].adelanto && r32(sp + 2) == marcos[i].dir && r16(sp + 6) == marcos[i].ir && g.cpu.a[0] == marcos[i].a0,
              "marco de %04X: PC %X, dirección %X, IR %04X, A0 %X", marcos[i].op, r32(sp + 10), r32(sp + 2), r16(sp + 6), g.cpu.a[0]);
    }

    /* Una escritura impar llega a la memoria, sin el bit 0, y al manejador van 58 ciclos */
    ARRANQUE(0x2000, 0x400, 0x3080);
    vector(VEC_ADDRESS, 0x900);
    g.cpu.a[0] = 0x3001;
    g.cpu.d[0] = 0x1234;
    CHECK(paso() == 58 && r16(0x3000) == 0x1234, "MOVE.W D0,(A0) impar: escribe %04X", r16(0x3000));

    /* Saltar a una dirección impar es otro error de dirección (de programa) */
    ARRANQUE(0x2000, 0x400, 0x4ED0);
    vector(VEC_ADDRESS, 0x900);
    g.cpu.a[0] = 0x801;
    paso();
    CHECK(g.exc_count[VEC_ADDRESS] == 1 && g.cpu.pc == 0x900, "JMP a una dirección impar: vector 3");

    /* Una segunda falta con la pila impar detiene el CPU */
    ARRANQUE(0x2001, 0x400, 0x3010);
    vector(VEC_ADDRESS, 0x900);
    g.cpu.a[0] = 0x3001;
    paso();
    CHECK(g.cpu.halted == 1, "doble falta: el CPU se detiene");
    CHECK(paso() == 4 && g.cpu.halted == 1, "detenido: solo gasta 4 ciclos");
}

/* --- Interrupciones, STOP y el registro de estado --- */

static void t_interrupciones(void)
{
    /* Nivel 4 con la máscara en 0: 44 ciclos, autovector 28, SR y PC apilados en el orden del chip */
    ARRANQUE(0x2000, 0x400, 0x4E71);
    vector(VEC_AUTO1 + 3, 0x900);
    m68k_set_sr(&g.cpu, 0x2000);
    g.cpu.ipl = 4;
    n_ack = 0;
    CHECK(paso() == 44, "interrupción: 44 ciclos");
    CHECK(g.cpu.pc == 0x900 && g.cpu.ipm == 4 && g.cpu.s == 1 && g.exc_count[VEC_AUTO1 + 3] == 1, "nivel 4: vector 28 y máscara 4");
    CHECK(n_ack == 1 && ultimo_ack == 4, "m68k_int_ack con el nivel 4");
    CHECK(r16(g.cpu.a[7]) == 0x2000 && r32(g.cpu.a[7] + 2) == 0x400, "apila el SR (2000) y el PC de la instrucción que no corrió (400)");
    CHECK(nesc == 3 && esc[0].addr == 0x1FFE && esc[1].addr == 0x1FFA && esc[2].addr == 0x1FFC, "orden de la pila: PC bajo, SR, PC alto");

    /* Enmascarada: nivel 4 con máscara 4 no entra */
    ARRANQUE(0x2000, 0x400, 0x4E71);
    vector(VEC_AUTO1 + 3, 0x900);
    m68k_set_sr(&g.cpu, 0x2400);
    g.cpu.ipl = 4;
    CHECK(paso() == 4 && g.cpu.pc == 0x402, "nivel 4 con la máscara en 4: se ejecuta el NOP");

    /* El nivel 7 no se enmascara: entra por flanco y solo una vez */
    ARRANQUE(0x2000, 0x400, 0x4E71, 0x4E71);
    vector(VEC_AUTO1 + 6, 0x900);
    g.cpu.ipl = 7; g.cpu.nmi_edge = 1;
    paso();
    CHECK(g.cpu.pc == 0x900 && g.exc_count[VEC_AUTO1 + 6] == 1 && g.cpu.nmi_edge == 0, "nivel 7: entra aunque la máscara sea 7");
    w16(0x900, 0x4E71); w16(0x902, 0x4E71);
    g.cpu.ir = 0x4E71; g.cpu.irc = 0x4E71;
    paso();
    CHECK(g.exc_count[VEC_AUTO1 + 6] == 1, "nivel 7 sin flanco nuevo: no vuelve a entrar");

    /* STOP #$2000: se detiene hasta una interrupción, gastando 4 ciclos por paso */
    ARRANQUE(0x2000, 0x400, 0x4E72, 0x2000, 0x4E71);
    vector(VEC_AUTO1, 0x900);
    /* Los ciclos de la propia instrucción no se comprueban: STOP no está en las SingleStepTests (no hay STOP.json.gz) */
    paso();
    CHECK(g.cpu.stopped == 1 && g.cpu.ipm == 0 && m68k_get_sr(&g.cpu) == 0x2000,
          "STOP: detenido y el SR cargado (stopped %d, ipm %d, SR %04X)", g.cpu.stopped, g.cpu.ipm, m68k_get_sr(&g.cpu));
    CHECK(paso() == 4 && g.cpu.stopped == 1, "detenido: 4 ciclos de espera por paso");
    CHECK(!m68k_native_ok(&g.cpu), "detenido: no puede seguir el código recompilado");
    g.cpu.ipl = 1;
    paso();
    CHECK(g.cpu.stopped == 0 && g.cpu.pc == 0x900 && g.exc_count[VEC_AUTO1] == 1, "una interrupción saca al CPU de STOP");
    CHECK(r32(g.cpu.a[7] + 2) == 0x404, "...y apila el PC que sigue al STOP (404): %X", r32(g.cpu.a[7] + 2));
}

static void t_registro_de_estado(void)
{
    M68k c;
    memset(&c, 0, sizeof c);
    c.s = 1; c.a[7] = 0x1000; c.osp = 0x2000;
    m68k_set_sr(&c, 0xA71F);
    CHECK(m68k_get_sr(&c) == 0xA71F && c.t == 1 && c.ipm == 7, "SR de ida y vuelta: A71F");
    m68k_set_sr(&c, 0xFFFF);
    CHECK(m68k_get_sr(&c) == 0xA71F, "los bits que no existen se pierden: FFFF da A71F (%04X)", m68k_get_sr(&c));
    m68k_set_sr(&c, 0x001F);
    CHECK(c.s == 0 && c.a[7] == 0x2000 && c.osp == 0x1000, "pasar a usuario cambia de pila (A7 %X, USP guardado %X)", c.a[7], c.osp);
    m68k_set_sr(&c, 0x2000);
    CHECK(c.s == 1 && c.a[7] == 0x1000 && c.osp == 0x2000, "y volver a supervisor, otra vez");
}

/* --- Decodificador, bucles y métrica --- */

static void t_decodificador(void)
{
    CHECK(m68k_decode(0x4E71) == K_NOP && m68k_decode(0x4E75) == K_RTS && m68k_decode(0x7000) == K_MOVEQ, "NOP, RTS y MOVEQ");
    CHECK(m68k_decode(0xA123) == K_LINEA && m68k_decode(0xF123) == K_LINEF && m68k_decode(0x4AFC) == K_ILLEGAL, "línea A, línea F e ILLEGAL");
    CHECK(m68k_decode(0x2080) == K_MOVE && m68k_decode(0x2040) == K_MOVEA && m68k_decode(0xD041) == K_ALU, "MOVE, MOVEA y ADD");
    CHECK(m68k_decode(0x1048) == K_ILLEGAL, "MOVEA.B no existe");
    CHECK(m68k_ext_words(0x4E71) == 0 && m68k_ext_words(0x6000) == 1 && m68k_ext_words(0x43E8) == 1, "palabras de extensión: NOP 0, BRA.W 1, LEA d16 1");
    CHECK(m68k_ext_words(0x23FC) == 4 && m68k_ext_words(0x48E7) == 1 && m68k_ext_words(0x4EB9) == 2, "MOVE.L #i,(xxx).L 4, MOVEM 1 y JSR (xxx).L 2");
    int validos = 0;
    for (unsigned op = 0; op < 65536; op++) {
        int k = m68k_decode((uint16_t)op);
        if (k != K_ILLEGAL && k != K_LINEA && k != K_LINEF) validos++;
    }
    CHECK(validos > 40000 && validos < 50000, "opcodes válidos: %d", validos);
}

static int despues_de_3(Placa *p) { return p->cyc >= 12; }

static int nativo_dos(Placa *p)
{
    static int llamadas;
    (void)p;
    llamadas++;
    return llamadas == 1 ? 1 : llamadas == 2 ? 1 : 2;      /* corrió, corrió, terminó el cuadro */
}

static void t_bucles(void)
{
    /* m68k_run: hasta que after() devuelva algo; tres ADDQ.W #1 de 4 ciclos */
    ARRANQUE(0x2000, 0x400, 0x5240, 0x5240, 0x5240, 0x5240, 0x5240);
    m68k_run(&g, despues_de_3);
    CHECK((g.cpu.d[0] & 0xFFFF) == 3 && g.cyc == 12, "m68k_run: tres instrucciones (D0 %u, %llu ciclos)", g.cpu.d[0], (unsigned long long)g.cyc);

    /* Un error de dirección dentro de m68k_run termina esa instrucción y sigue */
    ARRANQUE(0x2000, 0x400, 0x3010, 0x4E71);
    vector(VEC_ADDRESS, 0x900);
    w16(0x900, 0x4E71); w16(0x902, 0x4E71); w16(0x904, 0x4E71); w16(0x906, 0x4E71);
    g.cpu.a[0] = 0x3001;
    m68k_run(&g, despues_de_3);
    CHECK(g.exc_count[VEC_ADDRESS] == 1 && g.cpu.pc >= 0x900, "m68k_run atiende el error de dirección y sigue en el manejador (PC %X)", g.cpu.pc);

    /* m68k_run_hybrid: el código nativo manda mientras devuelva 1 y 2 corta; el intérprete no corre */
    ARRANQUE(0x2000, 0x400, 0x5240);
    m68k_run_hybrid(&g, despues_de_3, nativo_dos);
    CHECK(g.cyc == 0 && g.cpu.d[0] == 0, "m68k_run_hybrid: con el código nativo en marcha no corre el intérprete");
}

static void t_metrica(void)
{
    ARRANQUE(0x2000, 0x400, 0x4E71, 0x4E71, 0x4E71);
    metrica_reiniciar(&g);
    paso(); paso(); paso();
    CHECK(metrica.ins_int == 3 && metrica.rom == 12 && metrica.ram == 0, "métrica: 3 instrucciones y 12 ciclos de ROM (%llu, %llu)",
          metrica.ins_int, metrica.rom);
    /* con el PC fuera de la ROM de la placa de prueba (>= 800000), cuenta como RAM */
    ARRANQUE(0x2000, 0x900000, 0x4E71);
    metrica_reiniciar(&g);
    paso();
    CHECK(metrica.ins_int == 1 && metrica.ram == 4 && metrica.rom == 0, "métrica: la instrucción en RAM va a ram");
    metrica_reiniciar(NULL);
}

static void t_desensamblador(void)
{
    char s[64];
    uint16_t w[3];
    w[0] = 0x4E71;
    CHECK(m68k_dis(w, 0x400, s, sizeof s) == 1 && strcmp(s, "nop") == 0, "NOP: «%s»", s);
    w[0] = 0x70FF;
    CHECK(m68k_dis(w, 0x400, s, sizeof s) == 1 && strcmp(s, "moveq #-$1,d0") == 0, "MOVEQ: «%s»", s);
    w[0] = 0x2080;
    CHECK(m68k_dis(w, 0x400, s, sizeof s) == 1 && strcmp(s, "move.l d0,(a0)") == 0, "MOVE.L: «%s»", s);
    w[0] = 0x6004;
    CHECK(m68k_dis(w, 0x400, s, sizeof s) == 1 && strcmp(s, "bra.s $406") == 0, "BRA.B: «%s»", s);
    w[0] = 0x43E8; w[1] = 0x0008;
    CHECK(m68k_dis(w, 0x400, s, sizeof s) == 2 && strcmp(s, "lea $8(a0),a1") == 0, "LEA: «%s»", s);
}

int main(void)
{
    t_reinicio();
    t_nop_y_moveq();
    t_aritmetica();
    t_datos();
    t_escrituras();
    t_saltos();
    t_excepciones();
    t_error_de_direccion();
    t_interrupciones();
    t_registro_de_estado();
    t_decodificador();
    t_bucles();
    t_metrica();
    t_desensamblador();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
