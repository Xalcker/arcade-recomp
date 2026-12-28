/*
 * Pruebas del planificador (placas/comun/src/planificador.c) con la placa inventada de prueba/placa.h: en qué ciclo cae cada línea,
 * el orden de lo que pasa en el cuadro, quién suelta cada IRQ, cuándo la ve el 68000, el perro guardián, el volcado y el código
 * recompilado.
 *
 *   test_planificador CARPETA_TEMPORAL
 */
#include <stdio.h>
#include <string.h>

#include "bus.h"
#include "oraculo.h"
#include "placa.h"
#include "planificador_recomp.h"

static Prueba g, h;
static int hechas, fallos;
#define OK(c) do { hechas++; if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

#define PRIMERO 34u             /* el ciclo en que empieza la primera instrucción */

/* --- La placa: anota lo que el planificador le manda hacer --- */

static char anotado[512];       /* C, V y F: empieza el cuadro, el vblank y el fin; R, reinicio; un número: la IRQ atendida; v, el
                                 * vblank con su IRQ ya pedida, que no debe pasar */
static unsigned cerradas;       /* bit n: el nivel n no se pide */
static u64 reinicio_ciclo, fin_iack_ultimo, atendida_fin;
static unsigned toques, volcados, atendidas;

static void anotar(char c)
{
    const size_t n = strlen(anotado);
    if (n + 1 < sizeof anotado) anotado[n] = c;
}

static void cuadro(Prueba *p) { (void)p; anotar('C'); }
static void vblank(Prueba *p) { anotar(p->plan.irq_pend >> 2 & 1u ? 'v' : 'V'); }
static void fin(Prueba *p) { (void)p; anotar('F'); }
static void volcado(Prueba *p) { (void)p; volcados++; }
static void volcado_iack(Prueba *p, u64 fin_iack) { (void)p; fin_iack_ultimo = fin_iack; }
static void atendida(Prueba *p, u64 fin_iack) { (void)p; atendidas++; atendida_fin = fin_iack; }
static int irq_abierta(const Prueba *p, int nivel) { (void)p; return !(cerradas >> nivel & 1u); }
static void al_atender(Prueba *p, int nivel) { (void)p; anotar((char)('0' + nivel)); }
static void al_tocar(Prueba *p) { (void)p; toques++; }

static void reiniciar(Prueba *p)
{
    anotar('R');
    reinicio_ciclo = p->cyc;
    plan_reiniciar(p);
}

const PlanPlaca plan_placa = {
    .reiniciar = reiniciar, .cuadro = cuadro, .vblank = vblank, .irq_abierta = irq_abierta, .fin = fin, .volcado = volcado,
    .volcado_iack = volcado_iack, .atendida = atendida,
};

/* Escribir en 0x400000 + 2n suelta la IRQ de nivel n */
static void soltar(Prueba *p, u32 a, u16 d, u16 m) { (void)d; (void)m; plan_irq_soltar(p, (int)(a >> 1 & 7u)); }
static void tocar(Prueba *p, u32 a, u16 d, u16 m) { (void)a; (void)d; (void)m; plan_perro_tocar(p); }

static const BusRango RANGOS[] = {
    BUS_ROM(0x000000, 0x000FFF, rom, NULL, NULL),
    BUS_RAM(0x100000, 0x100FFF, ram, NULL, NULL),
    BUS_ES (0x300000, 0x300001, NULL, tocar),
    BUS_ES (0x400000, 0x40000F, NULL, soltar),
};
const BusMapa m68k_mapa = { .rangos = RANGOS, .n = BUS_FILAS(RANGOS) };

void m68k_reset_line(Prueba *p) { (void)p; }

/* --- Las máquinas: 1 MHz, 20 líneas de 100 ciclos --- */

#define CHIP .chip = { { "maincpu", "Motorola MC68000", 1000000 } }, .ancho = 1, .alto = 1, .audio_hz = 1000
#define PANTALLA(c) .pantalla = { .pixel_hz = 1000000, .pixeles = 100, .lineas = 20, .vblank = 12, .cuadro = c }

/* El cuadro empieza en la línea 0: el primero, 8 líneas después del encendido */
static const ArcadeMaquina DESDE_LA_0 = {
    CHIP, PANTALLA(0), .irq = { { 15, 3, ARCADE_ASSERT_LINE }, { 4, 5, ARCADE_HOLD_LINE }, { 12, 2, ARCADE_HOLD_LINE } },
    .perro_ms = 5,
};
/* La misma, pero con el cuadro desde el vblank */
static const ArcadeMaquina DESDE_EL_VBLANK = {
    CHIP, PANTALLA(12), .irq = { { 15, 3, ARCADE_ASSERT_LINE }, { 4, 5, ARCADE_HOLD_LINE }, { 12, 2, ARCADE_HOLD_LINE } },
};
static const ArcadeMaquina EN_LA_MISMA_LINEA = {
    CHIP, PANTALLA(0), .irq = { { 0, 2, ARCADE_HOLD_LINE }, { 0, 7, ARCADE_HOLD_LINE } },
};

/* --- El programa --- */

static void w(u32 pc, const u16 *palabras, size_t n)
{
    for (size_t i = 0; i < n; i++, pc += 2) {
        g.rom[pc] = (u8)(palabras[i] >> 8);
        g.rom[pc + 1] = (u8)palabras[i];
    }
}
#define W(pc, ...) do { static const u16 p_[] = { __VA_ARGS__ }; w((pc), p_, sizeof p_ / sizeof p_[0]); } while (0)

/* Los manejadores están en 0x200 + 0x20 n: cuentan en 0x100000 + 2n y sueltan su IRQ. Lo que una prueba cambie va antes de
 * encender, que ya lee las primeras palabras */
static void cargar(void)
{
    memset(&g, 0, sizeof g);
    W(0, 0x0010, 0x1000, 0x0000, 0x0100);
    for (u16 n = 1; n <= 7; n++) {
        const u16 vector[] = { 0, (u16)(0x200 + 0x20 * n) };
        const u16 manejador[] = { 0x5279, 0x0010, (u16)(2 * n), 0x33C0, 0x0040, (u16)(2 * n), 0x4E73 };
        w(0x60u + 4u * n, vector, 2);
        w(0x200u + 0x20u * n, manejador, 7);
    }
    W(0x100, 0x46FC, 0x2000, 0x60FE);           /* move #$2000,sr ; bra.s al mismo sitio */
}

static void encender(const ArcadeMaquina *m)
{
    memset(anotado, 0, sizeof anotado);
    cerradas = toques = volcados = 0;
    g.plan.fijo.al_atender = al_atender;
    g.plan.fijo.al_tocar_perro = al_tocar;
    plan_encender(&g, m);
}

static void preparar(const ArcadeMaquina *m) { cargar(); encender(m); }

static void correr(int n) { while (n--) plan_cuadro(&g); }
static u16 cuenta(int n) { return (u16)(g.ram[2 * n] << 8 | g.ram[2 * n + 1]); }

/* --- Las pruebas --- */

/* El ciclo de una línea en las máquinas de verdad, con los números medidos en MAME */
static void las_lineas(void)
{
    ArcadeMaquina m = { CHIP, .pantalla = { 8000000, 512, 262, 240, 240 } };        /* CPS1: su periodo es exacto en MAME */
    m.chip[0].hz = 10000000;
    preparar(&m);
    OK(plan_ciclo(&g.plan, 0, 0) == 0 && plan_ciclo(&g.plan, 0, 1) == 640 && plan_ciclo(&g.plan, 1, 0) == 167680);
    m.chip[0].hz = 12000000;
    preparar(&m);
    OK(plan_ciclo(&g.plan, 1, 0) == 201216 && plan_ciclo(&g.plan, 3, 2) == 3 * 201216 + 2 * 768);

    m = (ArcadeMaquina){ CHIP, .pantalla = { 6000000, 384, 264, 240, 240 } };       /* X-Men: una pizca antes */
    m.chip[0].hz = 16000000;
    preparar(&m);
    OK(plan_ciclo(&g.plan, 0, 0) == 0 && plan_ciclo(&g.plan, 1, 0) == 270335 && plan_ciclo(&g.plan, 0, 24) == 24 * 1024 - 1);
    m.pantalla.cuadro = 0;                                                          /* konami-tmnt2: 24 líneas después */
    preparar(&m);
    OK(plan_ciclo(&g.plan, 0, 0) == 24 * 1024 - 1 && plan_ciclo(&g.plan, 0, 240) == 270335);

    m = (ArcadeMaquina){ CHIP, .pantalla = { 15065, 1, 262, 240, 240 } };           /* Snow Bros: 57,5 cuadros por segundo */
    m.chip[0].hz = 8000000;
    preparar(&m);
    OK(plan_ciclo(&g.plan, 23, 0) == 3199999);          /* 0,4 s justos */
    OK(plan_ciclo(&g.plan, 206, 54) == 28689545);       /* con decimales: hacia abajo */
    OK(plan_ciclo(&g.plan, 1000000, 0) == 139130434782u);
}

static void el_cuadro(void)
{
    preparar(&DESDE_LA_0);
    OK(g.cyc == PRIMERO && g.cuadros == 0 && g.cpu.pc == 0x100);
    correr(1);
    OK(!strcmp(anotado, "C5V23F"));             /* por líneas, y no como están en la tabla */
    OK(g.plan.inicio == 800 && g.plan.fin == 2800 && g.cuadros == 1 && g.cyc >= 2800 && g.cyc < 2820);
    OK(g.plan.irq_ciclo[5] == 1200 && g.plan.irq_ciclo[2] == 2000 && g.plan.irq_ciclo[3] == 2300);
    OK(cuenta(2) == 1 && cuenta(3) == 1 && cuenta(5) == 1);
    correr(9);
    OK(g.plan.inicio == 18800 && g.cyc >= 20800 && g.cyc < 20820);     /* lo que se pasa cada cuadro no se acumula */
    for (int n = 1; n < 8; n++) {
        const u32 veces = n == 2 || n == 3 || n == 5 ? 10 : 0;
        OK(g.plan.pedidas[n] == veces && g.plan.atendidas[n] == veces && cuenta(n) == veces);
    }

    /* Desde el vblank: en el encendido no lo hay, ni su IRQ */
    preparar(&DESDE_EL_VBLANK);
    correr(3);
    OK(!strcmp(anotado, "C35FCV235FCV235F"));
    OK(g.plan.inicio == 4000 && g.plan.irq_ciclo[2] == 4000 && g.plan.irq_ciclo[3] == 4300 && g.plan.irq_ciclo[5] == 5200);

    /* De dos a la vez, primero la de nivel más alto. Y la línea en que empieza el cuadro 0 cuenta si no es la del encendido */
    preparar(&EN_LA_MISMA_LINEA);
    correr(2);
    OK(!strcmp(anotado, "C72VFC72VF"));

    preparar(&DESDE_LA_0);
    cerradas = 1u << 5 | 1u << 2;               /* el juego no las tiene habilitadas; el vblank llega igual */
    correr(2);
    OK(!strcmp(anotado, "CV3FCV3F") && g.plan.pedidas[5] == 0 && g.plan.pedidas[2] == 0);
}

/* La de HOLD_LINE la suelta la CPU; la de ASSERT_LINE sigue pedida hasta que el juego la reconoce */
static void quien_la_suelta(void)
{
    cargar();
    W(0x200 + 0x20 * 5 + 6, 0x4E71, 0x4E71, 0x4E71);    /* ni la 5 ni la 3 escriben para soltarla */
    W(0x200 + 0x20 * 3 + 6, 0x4E71, 0x4E71, 0x4E71);
    encender(&DESDE_LA_0);
    correr(1);
    OK(g.plan.atendidas[5] == 1 && !(g.plan.irq_pend >> 5 & 1));
    OK(g.plan.pedidas[3] == 1 && g.plan.atendidas[3] > 3 && g.plan.irq_pend == 1u << 3 && g.cpu.ipl == 3);
    correr(1);
    OK(g.plan.pedidas[3] == 2 && g.plan.irq_ciclo[3] == 2300);         /* seguía pedida: cuenta desde la primera */
    OK(g.plan.atendidas[5] == 2 && g.plan.atendidas[2] == 1);          /* la 5 pasa por encima; la 2, no */
    OK(g.plan.irq_pend == (1u << 3 | 1u << 2));
    plan_irq_soltar(&g, 3);
    OK(g.plan.irq_pend == 1u << 2);
    correr(1);
    OK(g.plan.atendidas[2] == 3);                       /* la que esperaba, en cuanto puede, y la de este cuadro */

    /* Enmascarada, espera a que el juego abra la máscara */
    cargar();
    W(0x100, 0x46FC, 0x2700, 0x4A79, 0x0010, 0x0100, 0x67F8, 0x46FC, 0x2000, 0x60FE);    /* hasta que haya algo en $100100 */
    encender(&DESDE_LA_0);
    correr(1);
    OK(g.plan.pedidas[5] == 1 && g.plan.atendidas[5] == 0 && g.cpu.ipl == 5 && g.plan.irq_ciclo[5] == 1200);
    g.ram[0x100] = 1;
    memset(anotado, 0, sizeof anotado);
    correr(1);
    OK(!strcmp(anotado, "C5325V23F"));          /* las tres que esperaban, por nivel, y luego las de este cuadro */
}

static int cuantas, tope;
static int hasta_el_tope(Prueba *p) { plan_despues(p); return ++cuantas >= tope; }
static void pasos(int n) { cuantas = 0; tope = n; m68k_run(&g, hasta_el_tope); }

/* La que llega antes de que la CPU acabe de reconocer la anterior se va con ella; un ciclo después ya es otra. La de ASSERT_LINE no: esa la
 * suelta el juego */
static void la_que_llega_al_reconocer(void)
{
    for (u64 tarde = 0; tarde < 2; tarde++) {
        cargar();
        W(0x200 + 0x20 * 5 + 6, 0x4E71, 0x4E71, 0x4E71);        /* el manejador de la 5 no escribe para soltarla */
        encender(&DESDE_LA_0);
        plan_cuadro_inicio(&g);
        while (!g.plan.atendidas[5]) pasos(1);
        OK(!(g.plan.irq_pend >> 5 & 1) && atendida_fin > g.plan.irq_ciclo[5]);
        plan_irq_pedir(&g, 5, atendida_fin + tarde);
        OK((g.plan.irq_pend >> 5 & 1) == tarde && g.plan.pedidas[5] == 2);
        while (!g.plan.atendidas[3]) pasos(1);
        OK(g.plan.atendidas[5] == 1 + tarde);
        plan_irq_soltar(&g, 3);
        plan_irq_pedir(&g, 3, atendida_fin);
        OK(g.plan.irq_pend >> 3 & 1);
    }
}

/* El PC que apila la IRQ si llega en ese ciclo, en una ristra de NOP */
static u32 pc_apilado(u64 ciclo)
{
    cargar();
    W(0x100, 0x46FC, 0x2000, 0x4E71, 0x4E71, 0x4E71, 0x4E71, 0x4E71, 0x4E71, 0x60FE);
    encender(&DESDE_EL_VBLANK);
    plan_cuadro_inicio(&g);
    g.plan.evento_ciclo = g.plan.siguiente = ciclo;     /* la de nivel 3, que es el primer suceso del cuadro 0 */
    g.plan.proximo = 0;
    for (int i = 0; i < 12 && !g.plan.atendidas[3]; i++) pasos(1);
    return (u32)g.ram[0xFFC] << 24 | (u32)g.ram[0xFFD] << 16 | (u32)g.ram[0xFFE] << 8 | g.ram[0xFFF];
}

/* Lo que dura la entrada según el ciclo en que empieza: con los tiempos de MAME, lo que tarde el reloj E */
static void la_entrada(void)
{
    static const u8 DURA[10] = { 55, 54, 53, 52, 51, 50, 49, 58, 57, 56 };
    preparar(&DESDE_LA_0);
    pasos(2);
    for (int i = 0; i < 10; i++) {
        const u64 desde = 1000u * (u64)(i + 1) + (u64)i;
        g.cyc = desde;
        g.cpu.ipl = 2;
        pasos(1);
        OK(g.cpu.pc == 0x240 && g.cyc - desde == DURA[i]);
        pasos(3);                               /* el manejador, y de vuelta */
        OK(g.cpu.pc == 0x104);
    }
}

static int tarde;
static int vigila(Prueba *p)
{
    const int r = plan_despues(p);
    if (p->cpu.stopped && p->plan.irq_pend && !p->cpu.ipl) tarde++;
    return r;
}

static void cuando_la_ve(void)
{
    /* El primer NOP va de 50 a 54 y el segundo, de 54 a 58. Un NOP decide con lo que había al empezar: una IRQ que llega a mitad de
     * él espera al siguiente */
    OK(pc_apilado(54) == 0x108);
    OK(pc_apilado(55) == 0x10A);
    OK(pc_apilado(58) == 0x10A);
    OK(pc_apilado(59) == 0x10C);

    /* Parado en STOP la ve al momento */
    cargar();
    W(0x100, 0x4E72, 0x2000, 0x60FA);           /* stop #$2000 ; bra.s al stop */
    encender(&DESDE_EL_VBLANK);
    correr(1);
    OK(g.cpu.stopped && !strcmp(anotado, "C35F"));
    plan_cuadro_inicio(&g);
    while (g.plan.atendidas[2] == 0) pasos(1);
    OK(g.cpu.pc == 0x240 && !g.cpu.stopped && g.cpu.ipl == 0);
    preparar(&DESDE_EL_VBLANK);
    W(0x100, 0x4E72, 0x2000, 0x60FA);
    encender(&DESDE_EL_VBLANK);
    for (int k = 0; k < 20; k++) {
        plan_cuadro_inicio(&g);
        m68k_run(&g, vigila);
        g.cuadros++;
    }
    OK(tarde == 0 && g.plan.atendidas[2] == 19 && g.plan.atendidas[5] == 20);
}

static void el_perro(void)
{
    preparar(&DESDE_LA_0);                      /* 5 ms: 5000 ciclos */
    correr(20);
    OK(g.plan.reinicios == 0 && g.plan.perro_armado == 0);      /* no cuenta hasta el primer toque */

    plan_perro_tocar(&g);
    const u64 toque = g.cyc;
    OK(toques == 1 && g.plan.perro_armado == 1);
    const u32 sr = m68k_get_sr(&g.cpu);
    memset(anotado, 0, sizeof anotado);
    correr(2);
    OK(g.plan.reinicios == 0 && sr == m68k_get_sr(&g.cpu));
    correr(1);
    OK(g.plan.reinicios == 1 && reinicio_ciclo >= toque + 5000 && reinicio_ciclo < toque + 5000 + 60);
    OK(strchr(anotado, 'R') != NULL && g.cuadros == 23 && g.plan.fin == 800 + 23 * 2000);     /* el cuadro sigue */
    correr(20);
    OK(g.plan.reinicios == 1 && g.plan.perro_armado == 0);      /* tras el reinicio, igual que al encender */

    /* El reinicio deja el 68000 en su vector y sin IRQ pedidas, y lo dice en `reinicio` */
    preparar(&DESDE_LA_0);
    plan_cuadro_inicio(&g);
    g.plan.irq_pend = 1u << 3;
    g.plan.perro_armado = 1;
    g.plan.perro_ciclo = g.cyc - 5000u + 10u;   /* le queda menos que lo que dura el MOVE to SR */
    g.plan.proximo = 0;
    pasos(1);
    OK(g.plan.reinicio == 1 && g.cpu.pc == 0x100 && g.plan.irq_pend == 0 && g.cpu.ipl == 0 && (m68k_get_sr(&g.cpu) & 0x0700) == 0x0700);

    cargar();                                   /* tocándolo desde el programa, nunca */
    W(0x100, 0x46FC, 0x2000, 0x33C0, 0x0030, 0x0000, 0x60F8);
    encender(&DESDE_LA_0);
    correr(50);
    OK(toques > 1000 && g.plan.reinicios == 0 && g.plan.perro_armado == 1);

    preparar(&DESDE_EL_VBLANK);                 /* una máquina sin perro no lo tiene aunque el bus lo toque */
    plan_perro_tocar(&g);
    correr(10);
    OK(toques == 1 && g.plan.reinicios == 0 && g.plan.perro_armado == 0);

    /* Un plazo más corto que el cuadro, desde un toque cuando ya se sabía que no había nada que decidir hasta el final */
    static const ArcadeMaquina CORTO = { CHIP, PANTALLA(12), .perro_ms = 1 };
    preparar(&CORTO);
    plan_cuadro_inicio(&g);
    pasos(3);
    OK(g.plan.proximo == g.plan.fin && g.cyc < 100);
    plan_perro_tocar(&g);
    const u64 corto = g.cyc;
    m68k_run(&g, plan_despues);
    OK(g.plan.reinicios == 1 && reinicio_ciclo >= corto + 1000 && reinicio_ciclo < corto + 1000 + 20);
}

/* Un poco de todo: lo que dura distinto en MAME, la máscara cerrada y abierta y STOP */
static void preparar_variado(const ArcadeMaquina *m)
{
    cargar();
    W(0x100, 0x46FC, 0x2000, 0x5488, 0x5279, 0x0010, 0x0010, 0x46FC, 0x2700, 0x721E, 0x51C9, 0xFFFE, 0x46FC, 0x2000,
             0x33C0, 0x0030, 0x0000, 0x4E72, 0x2000, 0x60DE);
    encender(m);
}

/* Un bucle de ADDQ.L #2,A0, que con los tiempos de MAME acaban 2 ciclos después de lo que cuenta el núcleo: algunos cruzan así el
 * ciclo en que toca decidir */
static void preparar_sumas(const ArcadeMaquina *m)
{
    cargar();
    W(0x100, 0x46FC, 0x2000, 0x5488, 0x5488, 0x5488, 0x5488, 0x5488, 0x5488, 0x5488, 0x60F0);
    encender(m);
}

static int despacio(Prueba *p) { p->plan.proximo = 0; return plan_despues(p); }

/* Lo que se salta cuando no hay nada que decidir no cambia nada: da lo mismo que decidir tras cada instrucción */
static void el_atajo(void)
{
    static const ArcadeMaquina *const M[] = { &DESDE_LA_0, &DESDE_EL_VBLANK, &EN_LA_MISMA_LINEA };
    static u64 acaba[60];
    for (int i = 0; i < 6; i++) {
        void (*const con)(const ArcadeMaquina *) = i < 3 ? preparar_variado : preparar_sumas;
        con(M[i % 3]);
        for (int k = 0; k < 60; k++) {
            correr(1);
            acaba[k] = g.cyc;
        }
        OK((i < 3 ? cuenta(8) > 50 : g.cpu.a[0] > 10000) && g.plan.atendidas[2] >= 59);
        memcpy(&h, &g, sizeof h);
        con(M[i % 3]);
        int distintos = 0;
        for (int k = 0; k < 60; k++) {
            plan_cuadro_inicio(&g);
            m68k_run(&g, despacio);
            g.cuadros++;
            distintos += g.cyc != acaba[k];
        }
        OK(distintos == 0 && !memcmp(&g, &h, sizeof h));
        OK(plan_comparar(&g, &h) == NULL);
    }
}

static void con_un_volcado(const char *carpeta)
{
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/volcado.txt", carpeta);
    preparar_variado(&DESDE_LA_0);
    atendidas = 0;
    correr(10);
    memcpy(&h, &g, sizeof h);
    OK(volcados == 0);
    unsigned todas = 0;
    for (int n = 0; n < 8; n++) todas += g.plan.atendidas[n];
    OK(todas > 9 && atendidas == todas);        /* la placa sabe de cada una, haya volcado o no */
    const u64 fin_sin_volcado = atendida_fin;

    preparar_variado(&DESDE_LA_0);
    OraculoForma f = { .juego = "prueba", .set = "prueba", .nivel = 2, .vector = 0x240 };
    oraculo_region(&f, "ram", "main", 0x100000, sizeof g.ram, g.ram, 0);
    OK(oraculo_abrir(ruta, &f, &g, 0) == 0);
    correr(9);
    volcados = 0;
    plan_cuadro_inicio(&g);
    pasos(5);
    OK(volcados == 5);                          /* tras cada instrucción */
    m68k_run(&g, plan_despues);
    g.cuadros++;
    oraculo_cerrar(g.cuadros);
    OK(!memcmp(&g, &h, sizeof h));              /* y no cambia nada */
    OK(fin_iack_ultimo > g.plan.irq_ciclo[3] && fin_iack_ultimo < g.cyc && fin_iack_ultimo % 10 == 0);
    OK(atendida_fin == fin_iack_ultimo && atendida_fin == fin_sin_volcado);
}

/* --- El código recompilado --- */

/* Lo que saldría de «nop ; addq.l #2,a0 ; bra.s al nop» en 0x104 (el nombre `g` lo pide AFTER). El ADDQ dura lo que en MAME solo si
 * el planificador sabe cuál es la instrucción que sigue */
static int nativa(Prueba *g)
{
    if (g->cpu.pc != 0x104) return 0;
    for (;;) {
        g->cyc += 4;
        AFTER(0x106);
        g->cpu.a[0] += 2;
        g->cyc += 6;
        AFTER(0x108);
        g->cyc += 10;
        AFTER(0x104);
    }
}
RecompFn recomp_lookup(Prueba *p, u32 pc) { (void)p; return pc == 0x104 ? nativa : 0; }

static void preparar_nativa(void)
{
    cargar();
    W(0x104, 0x4E71, 0x5488, 0x60FA);
    encender(&DESDE_LA_0);
}

static void el_codigo_recompilado(void)
{
    preparar_nativa();
    plan_perro_tocar(&g);                       /* para que también lo reinicie a mitad del código */
    correr(12);
    memcpy(&h, &g, sizeof h);
    preparar_nativa();
    plan_perro_tocar(&g);
    metrica_reiniciar(&g);
    for (int i = 0; i < 12; i++) plan_cuadro_nativo(&g);
    OK(metrica.ins_nat > 1000 && g.plan.reinicios == 1 && h.plan.reinicios == 1);
    OK(g.cyc == h.cyc && g.cpu.pc == h.cpu.pc && m68k_get_sr(&g.cpu) == m68k_get_sr(&h.cpu) && g.cuadros == h.cuadros);
    OK(!memcmp(g.ram, h.ram, sizeof g.ram) && g.cpu.a[0] == h.cpu.a[0] && plan_comparar(&g, &h) == NULL);
}

static void comparar(void)
{
    preparar(&DESDE_LA_0);
    correr(3);
#define DISTINTO(cambio, que) do {                                              \
        memcpy(&h, &g, sizeof h);                                               \
        OK(plan_comparar(&g, &h) == NULL);                                      \
        cambio;                                                                 \
        const char *d_ = plan_comparar(&g, &h);                                 \
        OK(d_ != NULL && !strcmp(d_, que));                                     \
    } while (0)
    DISTINTO(h.ins_ini++, "tiempo o punto de la IRQ");
    DISTINTO(h.ins_op++, "tiempo o punto de la IRQ");
    DISTINTO(h.irq_hasta++, "tiempo o punto de la IRQ");
    DISTINTO(h.plan.inicio++, "cuadro");
    DISTINTO(h.plan.fin++, "cuadro");
    DISTINTO(h.plan.evento++, "cuadro");
    DISTINTO(h.plan.irq_pend++, "IRQ pedidas");
    DISTINTO(h.plan.irq_ciclo[3]++, "IRQ pedidas");
    DISTINTO(h.plan.pedidas[5]++, "cuenta de IRQ pedidas o atendidas");
    DISTINTO(h.plan.atendidas[5]++, "cuenta de IRQ pedidas o atendidas");
    DISTINTO(h.plan.perro_armado++, "perro guardián");
    DISTINTO(h.plan.perro_ciclo++, "perro guardián");
    DISTINTO(h.plan.reinicios++, "perro guardián");
}

/* Volver a encender deja todo como la primera vez, menos los ganchos de quien mide */
static void encender_otra_vez(void)
{
    preparar_variado(&DESDE_LA_0);
    memcpy(&h, &g, sizeof h);
    correr(5);
    g.unmapped = g.ult_sin_dispositivo = 7;
    memset(g.ram, 0, sizeof g.ram);             /* la memoria es de la placa */
    plan_encender(&g, &DESDE_LA_0);
    OK(!memcmp(&g, &h, sizeof h));
    OK(g.plan.fijo.al_atender == al_atender && g.plan.fijo.al_tocar_perro == al_tocar);
    OK(plan_despues(&g) == 1 && anotado[0] && g.plan.pedidas[5] == 0);         /* sin cuadro empezado no pasa nada */
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    OK(bus_error(&m68k_mapa) == NULL);
    las_lineas();
    el_cuadro();
    quien_la_suelta();
    la_que_llega_al_reconocer();
    la_entrada();
    cuando_la_ve();
    el_perro();
    el_atajo();
    con_un_volcado(argv[1]);
    el_codigo_recompilado();
    comparar();
    encender_otra_vez();
    printf("%d comprobaciones, %d fallos\n", hechas, fallos);
    return fallos != 0;
}
