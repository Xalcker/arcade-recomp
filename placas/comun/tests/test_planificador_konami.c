/*
 * El planificador con la CPU Konami como CPU principal (cpu_konami.h), con la placa inventada de prueba/placa.h. Lo que no depende de la
 * CPU está en test_planificador.c; aquí está lo que sí: a qué hora ve cada cosa una CPU que cuenta el ciclo de cada acceso, la alarma con la
 * que un chip pide la FIRQ, el cuadro exacto (PLAN_AL_DIA) y el reinicio. El código recompilado lo prueba cada juego (compuertas.py).
 */
#include <stdio.h>
#include <string.h>

#include "placa.h"
#include CPU_HEADER

static Prueba g;
static int hechas, fallos;
#define OK(c) do { hechas++; if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

/* --- La placa: RAM en 0000-0FFF, el perro guardián en 2000, los mandos en 3000 y 4 KB de ROM en F000-FFFF --- */

static char anotado[64];        /* V, el vblank; A, la alarma; F, el fin del cuadro; 1 y 2, la IRQ y la FIRQ atendidas; R, el reinicio */
static u64 hora[128];           /* y cuándo fue la última de cada una */
static u8 en_el_vblank[2];      /* lo que había en 0010 y 0011 */
static unsigned pide_firq;      /* tantos ciclos después del vblank */

static void anotar(char c)
{
    const size_t n = strlen(anotado);
    if (n + 1 < sizeof anotado) anotado[n] = c;
    hora[(unsigned char)c] = g.cyc;
}

static void vblank(Prueba *p)
{
    anotar('V');
    memcpy(en_el_vblank, p->ram + 0x10, 2);
    if (pide_firq) plan_alarma(p, p->plan.vblank_ciclo + pide_firq);
}

static void alarma(Prueba *p)
{
    anotar('A');
    plan_irq_pedir(p, KON_LA_FIRQ, p->cyc);
}

static void fin(Prueba *p) { (void)p; anotar('F'); }
static void al_atender(Prueba *p, int nivel) { (void)p; anotar((char)('0' + nivel)); }
static void reiniciar(Prueba *p) { anotar('R'); plan_reiniciar(p); }
const PlanPlaca plan_placa = { .reiniciar = reiniciar, .vblank = vblank, .fin = fin, .alarma = alarma, .exacta = 1 };

uint8_t konami_ver(const Prueba *p, uint16_t a) { return a >= 0xF000 ? p->rom[a - 0xF000] : a < 0x1000 ? p->ram[a] : 0; }
uint8_t konami_leer(Prueba *p, uint16_t a)
{
    if (a == 0x3000) { plan_mandos(p); return (u8)p->mando; }
    return konami_ver(p, a);
}
void konami_escribir(Prueba *p, uint16_t a, uint8_t v)
{
    PLAN_AL_DIA(p);
    if (a == 0x2000) plan_perro_tocar(p);
    if (a < 0x1000) p->ram[a] = v;
    if (a == 0x0020) plan_irq_soltar(p, KON_LA_IRQ);
    if (a == 0x0021) plan_irq_soltar(p, KON_LA_FIRQ);
}
void konami_lineas(Prueba *p, uint8_t v) { (void)p; (void)v; }
uint32_t konami_en_rom(const Prueba *p, uint16_t pc) { (void)p; return pc >= 0xF000 ? pc - 0xF000u : KON_SIN_ROM; }

/* 1 MHz, 20 líneas de 100 ciclos, y el cuadro desde el vblank: la IRQ, 300 ciclos después de empezar cada uno */
#define CHIP(hz) .chip = { { "maincpu", "KONAMI CPU", 4 * (hz) } }, .ancho = 1, .alto = 1, .audio_hz = 1000
#define PANTALLA(c) .pantalla = { .pixel_hz = 1000000, .pixeles = 100, .lineas = 20, .vblank = 12, .cuadro = c }
static const ArcadeMaquina MAQUINA = {
    CHIP(1000000), PANTALLA(12), .irq = { { 15, KON_LA_IRQ, ARCADE_ASSERT_LINE }, { 0, KON_LA_FIRQ, ARCADE_DE_UN_CHIP } }, .perro_ms = 5
};
/* La misma, con el cuadro desde la línea 0: el primero empieza 800 ciclos después del encendido, y el vblank cae a la mitad */
static const ArcadeMaquina DESDE_LA_0 = { CHIP(1000000), PANTALLA(0) };

/* F000: lds #1000 (3 ciclos) / andcc #AF (2) / F005: bra F005 (3). F100, la IRQ: sta 0020 / rti. F200, la FIRQ: sta 0021 / rti */
static const u8 PROGRAMA[] = { 0x48, 0x10, 0x00, 0x3C, 0xAF, 0x60, 0xFE };

static void preparar(const ArcadeMaquina *m, const u8 *programa, size_t n)
{
    static const u8 IRQ[] = { 0x3A, 0x07, 0x00, 0x20, 0x9F }, FIRQ[] = { 0x3A, 0x07, 0x00, 0x21, 0x9F };
    static const u8 VECTORES[] = { 0xF2, 0x00, 0xF1, 0x00, 0, 0, 0, 0, 0xF0, 0x00 };
    memset(&g, 0, sizeof g);
    memcpy(g.rom, programa, n);
    memcpy(g.rom + 0x100, IRQ, sizeof IRQ);
    memcpy(g.rom + 0x200, FIRQ, sizeof FIRQ);
    memcpy(g.rom + 0xFF6, VECTORES, sizeof VECTORES);
    memset(anotado, 0, sizeof anotado);
    memset(en_el_vblank, 0xEE, sizeof en_el_vblank);
    g.plan.fijo.al_atender = al_atender;
    plan_encender(&g, m);
}
#define PREPARAR(m, p) preparar(&(m), (p), sizeof (p))

static void correr(int n) { while (n--) plan_cuadro(&g); }

/* Las líneas que caen en medio de un ciclo cuentan desde el que termina después; las otras, desde el suyo */
static void las_lineas(void)
{
    const ArcadeMaquina m = { CHIP(1000000), .pantalla = { .pixel_hz = 7000000, .pixeles = 100, .lineas = 20, .vblank = 12, .cuadro = 12 } };
    PREPARAR(m, PROGRAMA);
    OK(plan_ciclo(&g.plan, 0, 1) == 15 && plan_ciclo(&g.plan, 0, 7) == 100 && plan_ciclo(&g.plan, 0, 8) == 115);
    PREPARAR(MAQUINA, PROGRAMA);
    OK(plan_ciclo(&g.plan, 1, 3) == 2300 && arcade_niveles_irq(&MAQUINA) == (1u << KON_LA_IRQ | 1u << KON_LA_FIRQ));
}

static void las_dos_interrupciones(void)
{
    PREPARAR(MAQUINA, PROGRAMA);
    OK(g.cyc == 5 && g.cpu.pc == 0xF000);
    pide_firq = 150;                            /* desde el primer vblank que se ve, el del 2000 */
    correr(1);
    /* El bucle termina una vuelta en 10 + 3n: la IRQ del 300 se ve en el 301. Entrar son 19: 12 bytes y 7 más */
    OK(!strcmp(anotado, "1VF") && g.plan.irq_ciclo[KON_LA_IRQ] == 300 && hora['1'] == 301 + 19);
    OK(g.plan.pedidas[KON_LA_IRQ] == 1 && g.plan.atendidas[KON_LA_IRQ] == 1 && g.plan.irq_pend == 0);
    OK(g.plan.pedidas[KON_LA_FIRQ] == 0);       /* la de un chip no sale sola */

    /* La FIRQ, a los 150 ciclos del vblank: apila 3 bytes. Las dos a la vez, primero ella */
    memset(anotado, 0, sizeof anotado);
    pide_firq = 300;
    correr(1);
    OK(!strcmp(anotado, "A21VF") && hora['A'] >= 2150 && hora['A'] < 2153 && hora['2'] == hora['A'] + 10);
    memset(anotado, 0, sizeof anotado);
    correr(1);
    OK(!strcmp(anotado, "A21VF") && g.plan.irq_ciclo[KON_LA_IRQ] == 4300 && hora['1'] > hora['2']);

    /* Cerradas las dos, esperan */
    static const u8 CERRADAS[] = { 0x48, 0x10, 0x00, 0x60, 0xFE };
    PREPARAR(MAQUINA, CERRADAS);
    correr(3);
    OK(g.plan.irq_pend == (1u << KON_LA_IRQ | 1u << KON_LA_FIRQ) && g.cpu.irq && g.cpu.firq && !g.plan.atendidas[KON_LA_IRQ]);
    pide_firq = 0;
}

/* Lo que escribe una instrucción antes del vblank ya está cuando llega, y lo que escribe después, no */
static void a_media_instruccion(void)
{
    /* F003: ldd #1122 / std 0010, que escribe en sus dos últimos ciclos. El bus ve en cyc la hora del acceso, y después avanza */
    static const u8 ESCRIBE[] = { 0x48, 0x10, 0x00, 0x40, 0x11, 0x22, 0x58, 0x07, 0x00, 0x10, 0x60, 0xFE };
    PREPARAR(DESDE_LA_0, ESCRIBE);
    plan_cuadro_inicio(&g);
    for (int i = 0; i < 2; i++) { cpu_paso(&g); plan_despues(&g); }
    const u64 antes = g.cyc;
    cpu_paso(&g);
    const u64 dura = g.cyc - antes;
    for (int corte = 0; corte < 2; corte++) {
        PREPARAR(DESDE_LA_0, ESCRIBE);
        correr(1);                              /* deja al planificador en el segundo cuadro, con el vblank en el 4000 */
        plan_cuadro_inicio(&g);
        g.ram[0x10] = g.ram[0x11] = 0;
        g.cpu.pc = 0xF006;
        g.cyc = 4001u - dura + (unsigned)corte;       /* el segundo byte cae en el 4000, o el primero */
        g.plan.proximo = 0;
        cpu_paso(&g);
        plan_despues(&g);
        OK(hora['V'] == 4000 && en_el_vblank[0] == (corte ? 0 : 0x11) && en_el_vblank[1] == 0);
        OK(g.ram[0x10] == 0x11 && g.ram[0x11] == 0x22);
    }

    /* Si el cuadro empieza en el vblank, la instrucción que cruza de uno a otro ya lo ve, y no se repite */
    PREPARAR(MAQUINA, ESCRIBE);
    plan_cuadro_inicio(&g);
    g.cpu.a = 0x11;
    g.cpu.pc = 0xF006;
    g.cyc = 2001u - dura;
    g.plan.evento = g.plan.fijo.eventos;
    g.plan.evento_ciclo = UINT64_MAX;
    g.plan.siguiente = g.plan.fin;
    cpu_paso(&g);
    OK(plan_despues(&g) == 1 && !strcmp(anotado, "VF") && en_el_vblank[0] == 0x11 && en_el_vblank[1] == 0);
    g.cuadros++;
    plan_cuadro_inicio(&g);
    OK(!strcmp(anotado, "VF") && g.plan.evento == 1);
}

static int puestos;
static void poner(Prueba *p) { p->mando = 0x5A; puestos++; }

/* Los mandos cambian al terminar el cuadro, aunque la instrucción que los lee haya empezado antes */
static void los_mandos(void)
{
    static const u8 LEE[] = { 0x12, 0x07, 0x30, 0x00, 0x60, 0xFA };      /* lda 3000, que lee en su último ciclo / bra F000 */
    for (int cruza = 0; cruza < 2; cruza++) {
        PREPARAR(MAQUINA, LEE);
        g.plan.fijo.al_cruzar = poner;
        plan_cuadro_inicio(&g);
        cpu_paso(&g);
        const u64 dura = g.cyc - 5;
        puestos = 0;
        g.cpu.pc = 0xF000;
        g.cyc = 2001u - dura - !cruza;
        cpu_paso(&g);
        OK(g.cyc == 2001u - !cruza && g.cpu.a == (cruza ? 0x5A : 0) && puestos == cruza && g.plan.cruzado == cruza);
    }
}

static void el_perro(void)
{
    static const u8 UNA_VEZ[] = { 0x3A, 0x07, 0x20, 0x00, 0x60, 0xFE };   /* sta 2000 / bra */
    PREPARAR(MAQUINA, UNA_VEZ);
    correr(2);
    OK(g.plan.perro_armado == 1 && !g.plan.reinicios);
    correr(1);
    OK(g.plan.reinicios == 1 && hora['R'] >= 5000 && hora['R'] < 5015 && g.cuadros == 3 && g.plan.fin == 6000);
    OK(g.cpu.pc == 0xF004 && (g.cpu.cc & (KON_I | KON_F)) == (KON_I | KON_F));
}

int main(void)
{
    las_lineas();
    las_dos_interrupciones();
    a_media_instruccion();
    los_mandos();
    el_perro();
    printf("%d comprobaciones, %d fallos\n", hechas, fallos);
    return fallos != 0;
}
