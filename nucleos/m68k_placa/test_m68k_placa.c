/*
 * Pruebas de nucleos/m68k_placa, sin ROM de ningún juego: los tiempos de MAME (m68k_tiempo.h) y el paso entre el código
 * generado y el resto de la placa (m68k_placa.h), con una placa mínima y una función «generada» a mano. Que el código generado
 * de verdad se comporte como el intérprete se prueba con las placas (placas/cps1/tests/test_cps1_recomp.py).
 */
#include <stdio.h>
#include <string.h>

#include "m68k_tiempo.h"

static int despues(Placa *g, uint32_t npc);
#define M68K_PLACA_DESPUES(g, npc) despues(g, npc)
#define M68K_PLACA_REINICIO(g) ((g)->reinicio)
#include "m68k_placa.h"

static int pruebas, fallos;
#define CHECK(c, ...) do { pruebas++; if (!(c)) { fallos++; printf("FALLO (%d): ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static Placa g;

uint16_t m68k_peek16(Placa *p, uint32_t a) { a &= 0xFFFE; return (u16)(p->mem[a] << 8 | p->mem[a + 1]); }
uint16_t m68k_fetch(Placa *p, uint32_t a) { p->cyc += 4; return m68k_peek16(p, a); }
uint8_t  m68k_rd8(Placa *p, uint32_t a) { p->cyc += 4; return p->mem[a & 0xFFFF]; }
uint16_t m68k_rd16(Placa *p, uint32_t a) { return m68k_fetch(p, a); }
void     m68k_wr8(Placa *p, uint32_t a, uint8_t v) { p->cyc += 4; p->mem[a & 0xFFFF] = v; }
void     m68k_wr16(Placa *p, uint32_t a, uint16_t v)
{
    p->cyc += 4;
    p->mem[a & 0xFFFE] = (u8)(v >> 8);
    p->mem[a | 1] = (u8)v;
}
void m68k_reset_line(Placa *p) { (void)p; }

static u64 iack_ini, iack_fin;      /* cuándo empezó la última entrada a una IRQ y cuándo terminó su reconocimiento */
void m68k_int_ack(Placa *p, int nivel)
{
    (void)nivel;
    iack_ini = p->cyc;
    iack_fin = m68k_reloj_e(p->cyc);
    p->cyc = m68k_ciclo_tras_iack(iack_fin);
    p->cpu.ipl = 0;
}

static void poner(u32 a, u16 v) { g.mem[a] = (u8)(v >> 8); g.mem[a + 1] = (u8)v; }

/* El 68000 recién reiniciado en 0x400, con las IRQ abiertas y `programa` ahí */
static void arrancar(const u16 *programa, int n)
{
    memset(&g, 0, sizeof g);
    poner(2, 0x7000);                       /* SSP */
    poner(6, 0x0400);                       /* PC */
    for (int i = 1; i <= 7; i++) poner((u32)(VEC_AUTO1 + i - 1) * 4 + 2, 0x0600);
    for (int i = 0; i < 32; i++) { poner(0x400 + 2 * (u32)i, 0x4E71); poner(0x600 + 2 * (u32)i, 0x4E71); }
    for (int i = 0; i < n; i++) poner(0x400 + 2 * (u32)i, programa[i]);
    m68k_reset(&g);
    g.cpu.ipm = 0;
    g.cyc = M68K_CICLO_INICIAL;
    m68k_tiempo_empezar(&g);
}

static void t_reloj_e(void)
{
    static const u16 nop[] = { 0x4E71 };
    for (u32 k = 0; k < 40; k++) {
        arrancar(nop, 1);
        g.cyc += k;
        const u64 ini = g.cyc;
        g.cpu.ipl = 4;
        m68k_step(&g);
        CHECK(iack_ini == ini && iack_fin % 10 == 0 && iack_fin >= ini + 14 && iack_fin < ini + 24,
              "el reconocimiento termina en el primer múltiplo de 10 desde inicio + 14 (inicio %llu, fin %llu)",
              (unsigned long long)ini, (unsigned long long)iack_fin);
        CHECK(g.cpu.pc == 0x600 && g.cyc == iack_fin + 35, "el manejador empieza 35 ciclos después (%llu)", (unsigned long long)g.cyc);
        CHECK(g.cyc - ini >= 49 && g.cyc - ini <= 58, "la entrada dura de 49 a 58 ciclos (%llu)", (unsigned long long)(g.cyc - ini));
    }
}

/* Corre una instrucción y la anota; devuelve lo que duró */
static u32 paso(void (*anotar)(void))
{
    const u64 ini = g.cyc;
    m68k_step(&g);
    anotar();
    return (u32)(g.cyc - ini);
}
static void anotar(void) { m68k_tiempo_anotar(&g, 0); }
static void seguir(void) { m68k_tiempo_seguir(&g); }

static void t_tiempo(void)
{
    /* código, ciclos con el ajuste */
    static const struct { u16 op; u32 ciclos; const char *que; } CASOS[] = {
        { 0x5288, 8, "ADDQ.L #1,A0" }, { 0x5F8F, 8, "SUBQ.L #7,A7" }, { 0x5280, 8, "ADDQ.L #1,D0" }, { 0x5240, 4, "ADDQ.W #1,D0" },
        { 0x4E71, 4, "NOP" }, { 0x7001, 4, "MOVEQ #1,D0" }, { 0x60FE, 10, "BRA.S *" },
    };
    /* El valor a mano: con la constante en los dos lados no se vería que está mal */
    arrancar(&CASOS[0].op, 1);
    CHECK(g.cyc == 34 && g.ins_ini == 34 && g.ins_op == 0x5288, "la primera instrucción empieza en el ciclo 34");
    for (size_t i = 0; i < sizeof CASOS / sizeof CASOS[0]; i++) {
        arrancar(&CASOS[i].op, 1);
        const u64 ini = g.cyc;
        CHECK(paso(anotar) == CASOS[i].ciclos, "%s dura %u ciclos (%llu)", CASOS[i].que, CASOS[i].ciclos,
              (unsigned long long)(g.cyc - ini));
        CHECK(g.irq_hasta == ini + m68k_irq_punto(CASOS[i].op, CASOS[i].ciclos), "%s: hasta qué ciclo ve una IRQ", CASOS[i].que);
        CHECK(g.ins_ini == g.cyc && g.ins_op == m68k_peek16(&g, g.cpu.pc), "%s: la siguiente empieza donde terminó", CASOS[i].que);
        const Placa con = g;
        arrancar(&CASOS[i].op, 1);
        paso(seguir);
        CHECK(g.cyc == con.cyc && g.ins_ini == con.ins_ini && g.ins_op == con.ins_op, "%s: seguir deja lo mismo que anotar",
              CASOS[i].que);
    }
    /* La entrada a una IRQ no es una instrucción: no se ajusta aunque la siguiente sea un ADDQ.L */
    arrancar(&CASOS[0].op, 1);
    g.cyc += 6;
    m68k_tiempo_anotar(&g, 1);
    CHECK(g.cyc == M68K_CICLO_INICIAL + 6 && g.irq_hasta == g.cyc, "una entrada ve las IRQ hasta su final y no se ajusta");
}

/* --- El paso entre el código generado y la placa --- */

static int llamadas, devolver, reiniciar;
static uint32_t ult_npc;
static int despues(Placa *p, uint32_t npc)
{
    llamadas++;
    ult_npc = npc;
    if (reiniciar) { p->cpu.pc = 0x400; p->reinicio = 1; }
    return devolver;
}

static int tras(uint32_t npc)
{
    static const u16 nop[] = { 0x4E71, 0x7001, 0x7002 };
    M68k antes = g.cpu;
    arrancar(nop, 3);
    g.cpu.ipl = antes.ipl; g.cpu.ipm = antes.ipm; g.cpu.stopped = antes.stopped; g.cpu.t = antes.t; g.cpu.nmi_edge = antes.nmi_edge;
    g.cpu.pc = 0x7777;                      /* el código generado no lo lleva al día */
    g.reinicio = 1;                         /* de una vez anterior */
    llamadas = 0;
    return m68k_tras_instruccion(&g, npc);
}

static void t_salidas(void)
{
    memset(&g, 0, sizeof g);
    CHECK(tras(0x402) == 0 && llamadas == 1 && ult_npc == 0x402 && g.cpu.pc == 0x7777, "sin nada que atender sigue en el código");
    g.cpu.ipl = 3; g.cpu.ipm = 3;
    CHECK(tras(0x402) == 0, "una IRQ que la máscara no deja pasar no lo saca");
    g.cpu.ipl = 4; g.cpu.ipm = 3;
    CHECK(tras(0x402) == 1 && g.cpu.pc == 0x402 && g.cpu.ir == 0x7001 && g.cpu.irc == 0x7002,
          "una que sí, lo saca con el PC y la cola de prefetch al día (PC %X)", (unsigned)g.cpu.pc);
    memset(&g, 0, sizeof g); g.cpu.stopped = 1;
    CHECK(tras(0x402) == 1 && g.cpu.pc == 0x402, "STOP");
    memset(&g, 0, sizeof g); g.cpu.t = 1;
    CHECK(tras(0x402) == 1 && g.cpu.pc == 0x402, "el bit T");
    memset(&g, 0, sizeof g); g.cpu.nmi_edge = 1;
    CHECK(tras(0x402) == 1 && g.cpu.pc == 0x402, "una NMI");
    memset(&g, 0, sizeof g);
    devolver = 1;
    CHECK(tras(0x402) == 2 && g.cpu.pc == 0x402 && g.cpu.ir == 0x7001, "el fin del cuadro");
    reiniciar = 1;
    CHECK(tras(0x402) == 2 && g.cpu.pc == 0x400, "un reinicio al final del cuadro: el PC es el del reinicio");
    devolver = 0;
    CHECK(tras(0x402) == 1 && g.cpu.pc == 0x400, "un reinicio a mitad del cuadro");
    reiniciar = 0;
}

/* Como las que escribe el generador: dos NOP en 0x400 y sale */
static int f_000400(Placa *p)
{
    Placa *g = p;                           /* AFTER y LEAVE usan `g` */
    switch (g->cpu.pc) {
    case 0x400: goto L_400;
    case 0x402: goto L_402;
    default: return 0;
    }
L_400:
    m68k_idle(g, 4);
    AFTER(0x402);
L_402:
    m68k_idle(g, 4);
    AFTER(0x404);
    LEAVE(0x404);
}

RecompFn recomp_lookup(Placa *p, uint32_t pc)
{
    if (pc >= 0x8000) return ram_lookup(p, pc);
    return pc >= 0x400 && pc < 0x500 ? f_000400 : 0;
}

static void t_nativo(void)
{
    static const u16 nop[] = { 0x4E71 };
    arrancar(nop, 1);
    metrica_reiniciar(&g);
    CHECK(m68k_nativo(&g) == 1 && g.cpu.pc == 0x404 && g.cyc == M68K_CICLO_INICIAL + 8, "corre hasta salir de la función");
    CHECK(metrica.ins_nat == 2 && metrica.nat == 8, "la métrica: 2 instrucciones y 8 ciclos (%llu, %llu)", metrica.ins_nat,
          metrica.nat);
    CHECK(m68k_nativo(&g) == 0 && metrica.motivo[MOTIVO_FALTA] == 1 && metrica.falta_pc == 0x404,
          "un PC de la función que no se tradujo: lo hace el intérprete y es código que falta");
    g.cpu.pc = 0x600;
    CHECK(m68k_nativo(&g) == 0 && metrica.motivo[MOTIVO_FALTA] == 2, "un PC de la ROM sin función, también");
    g.cpu.pc = 0x9000;
    CHECK(m68k_nativo(&g) == 0 && metrica.motivo[MOTIVO_RAM] == 1, "fuera de la ROM cuenta como RAM");
    metrica_reiniciar(NULL);
}

int main(void)
{
    t_reloj_e();
    t_tiempo();
    t_salidas();
    t_nativo();
    printf("%d de %d comprobaciones bien\n", pruebas - fallos, pruebas);
    return fallos != 0;
}
