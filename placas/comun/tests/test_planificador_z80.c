/*
 * El planificador con un Z80 como CPU principal (cpu_z80.h), con la placa inventada de prueba/placa.h. Las líneas, el orden del cuadro
 * y el perro guardián son los de test_planificador.c, que no dependen de la CPU; aquí está lo que sí: cuándo ve la IRQ, EI, HALT, el
 * reinicio y el código recompilado, con una función escrita a mano como las que saca nucleos/z80_gen.
 */
#include <stdio.h>
#include <string.h>

#include "z80_ops.h"
#include "placa.h"
#include "planificador_recomp.h"
#include CPU_HEADER

static Prueba g, h;
static int hechas, fallos;
#define OK(c) do { hechas++; if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static u64 atendida, reinicio;
static int reinicios;

static void al_atender(Prueba *p, int nivel) { OK(nivel == 1); atendida = p->cyc; }
static void reiniciar(Prueba *p) { reinicios++; reinicio = p->cyc; plan_reiniciar(p); }
const PlanPlaca plan_placa = { .reiniciar = reiniciar, .una_cpu = 1 };

unsigned char prueba_vector(const Prueba *p) { return p->vector; }
static void tocar(Prueba *p, u16 a, u8 d) { (void)a; (void)d; plan_perro_tocar(p); }

static const BusZ80Rango RANGOS[] = {
    BUS_Z80_ROM(0x0000, 0x0FFF, 0, rom, NULL),
    BUS_Z80_RAM(0x4000, 0x4FFF, 0, ram, NULL),
    BUS_Z80_ES (0x5002, 0x5002, 0, NULL, tocar),
};
const BusZ80Mapa z80_mapa = { .rangos = RANGOS, .n = BUS_Z80_FILAS(RANGOS), .mascara = 0xFFFF };
const BusZ80Mapa z80_puertos = { .mascara = 0xFF };

/* 1 MHz, 20 líneas de 100 ciclos, y el cuadro desde el vblank: la IRQ, 300 ciclos después de empezar cada uno */
#define MAQUINA(modo) { .chip = { { "maincpu", "Zilog Z80", 1000000 } }, .ancho = 1, .alto = 1, .audio_hz = 1000, \
    .pantalla = { .pixel_hz = 1000000, .pixeles = 100, .lineas = 20, .vblank = 12, .cuadro = 12 }, .irq = { { 15, 1, modo } }, .perro_ms = 5 }
static const ArcadeMaquina SUELTA_LA_CPU = MAQUINA(ARCADE_HOLD_LINE), SUELTA_EL_JUEGO = MAQUINA(ARCADE_ASSERT_LINE);

/* ld sp,$5000 (10 T) / im 1 (8) / ei (4) / 06: inc a (4) / jr 06 (12). El manejador cuenta en $4000 */
static const u8 PROGRAMA[] = { 0x31, 0x00, 0x50, 0xED, 0x56, 0xFB, 0x3C, 0x18, 0xFD };
static const u8 MANEJADOR[] = { 0xE5, 0x2A, 0x00, 0x40, 0x23, 0x22, 0x00, 0x40, 0xE1, 0xFB, 0xED, 0x4D };

static void preparar(const ArcadeMaquina *m, const u8 *programa, size_t n)
{
    memset(&g, 0, sizeof g);
    memcpy(g.rom, programa, n);
    memcpy(g.rom + 0x38, MANEJADOR, sizeof MANEJADOR);
    g.plan.fijo.al_atender = al_atender;
    reinicios = 0;
    plan_encender(&g, m);
}
#define PREPARAR(m, p) preparar(&(m), (p), sizeof (p))

static void correr(int n) { while (n--) plan_cuadro(&g); }
static unsigned cuenta(void) { return g.ram[0] | (unsigned)g.ram[1] << 8; }
static unsigned apilado(void) { return g.ram[0xFFE] | (unsigned)g.ram[0xFFF] << 8; }

static void la_irq(void)
{
    PREPARAR(SUELTA_LA_CPU, PROGRAMA);
    OK(g.cyc == 0 && g.cpu.pc == 0 && g.cpu.irq == 0);
    correr(1);
    /* El bucle termina una instrucción en el ciclo 298 y otra en el 310: la IRQ del 300 se ve ahí, y la entrada dura 13 */
    OK(g.plan.irq_ciclo[1] == 300 && atendida == 310 + 13 && apilado() == 0x0006);
    OK(g.plan.pedidas[1] == 1 && g.plan.atendidas[1] == 1 && g.plan.irq_pend == 0 && g.cpu.irq == 0 && cuenta() == 1);
    correr(9);
    OK(g.plan.pedidas[1] == 10 && g.plan.atendidas[1] == 10 && cuenta() == 10 && g.cyc >= 20000 && g.cyc < 20012);

    /* La de ASSERT_LINE sigue pedida hasta que el juego la suelta: entra otra vez al volver, tras la instrucción que sigue a EI */
    PREPARAR(SUELTA_EL_JUEGO, PROGRAMA);
    correr(1);
    OK(g.plan.pedidas[1] == 1 && g.plan.atendidas[1] > 10 && g.plan.irq_pend == 2 && cuenta() >= 10);
    plan_irq_soltar(&g, 1);
    const u32 antes = g.plan.atendidas[1];
    plan_cuadro_inicio(&g);
    OK(g.cpu.irq == 0 && g.plan.irq_pend == 0);
    for (int i = 0; i < 5; i++) { cpu_paso(&g); plan_despues(&g); }
    OK(g.plan.atendidas[1] == antes);
}

/* Con las IRQ cerradas espera, y al abrirlas entra después de la instrucción que sigue a EI */
static void ei_y_halt(void)
{
    /* ... / di / 06: ld a,($4100) / or a / jr z,06 / 0C: ei / inc a / 0E: jr 0E */
    static const u8 CERRADAS[] = { 0x31, 0x00, 0x50, 0xED, 0x56, 0xF3, 0x3A, 0x00, 0x41, 0xB7, 0x28, 0xFA, 0xFB, 0x3C, 0x18, 0xFE };
    PREPARAR(SUELTA_LA_CPU, CERRADAS);
    correr(3);
    OK(g.plan.pedidas[1] == 3 && g.plan.atendidas[1] == 0 && g.plan.irq_ciclo[1] == 300 && g.cpu.irq == 1);
    g.ram[0x100] = 1;
    correr(1);
    OK(apilado() == 0x000E && g.plan.atendidas[1] == 2 && cuenta() == 2);      /* la que esperaba, y la de este cuadro */

    static const u8 CON_HALT[] = { 0x31, 0x00, 0x50, 0xED, 0x56, 0xFB, 0x76, 0x18, 0xFD };     /* ... / 06: halt / jr 06 */
    PREPARAR(SUELTA_LA_CPU, CON_HALT);
    correr(1);
    OK(atendida == 302 + 13 && apilado() == 0x0007 && g.cpu.halted == 1);      /* el HALT mira cada 4 ciclos: 26, 30, ... 302 */
    correr(4);
    OK(cuenta() == 5);
}

static void el_perro(void)
{
    /* ld ($5002),a / 03: jr 03: lo toca una vez, y otra al reiniciar */
    static const u8 UNA_VEZ[] = { 0x32, 0x02, 0x50, 0x18, 0xFE };
    PREPARAR(SUELTA_LA_CPU, UNA_VEZ);
    correr(2);
    OK(g.plan.perro_armado == 1 && reinicios == 0 && g.cpu.pc == 3);
    correr(1);
    OK(reinicios == 1 && reinicio >= 5000 && reinicio < 5012 && g.plan.reinicios == 1);
    OK(g.cuadros == 3 && g.plan.fin == 6000 && g.plan.irq_pend == 0);

    /* El que cuenta vblanks corre desde el reset aunque nadie lo toque. El del encendido no se ve: el primero es el del ciclo 2000 */
    static const ArcadeMaquina DE_TRES = {
        .chip = { { "maincpu", "Zilog Z80", 1000000 } }, .ancho = 1, .alto = 1, .audio_hz = 1000,
        .pantalla = { .pixel_hz = 1000000, .pixeles = 100, .lineas = 20, .vblank = 12, .cuadro = 12 }, .perro_cuadros = 3
    };
    static const u8 NUNCA[] = { 0x18, 0xFE };           /* jr 00 */
    PREPARAR(DE_TRES, NUNCA);
    correr(3);
    OK(reinicios == 0 && g.plan.perro_vblanks == 2 && g.plan.perro_armado == 0);
    plan_cuadro_inicio(&g);                             /* el tercero: reinicia antes de la primera instrucción */
    OK(reinicios == 1 && reinicio >= 6000 && reinicio < 6012 && g.plan.perro_vblanks == 0 && g.cpu.pc == 0);

    PREPARAR(DE_TRES, NUNCA);
    correr(3);
    plan_perro_tocar(&g);                               /* un toque los vuelve a contar */
    correr(2);
    OK(reinicios == 0 && g.plan.perro_vblanks == 2);
    correr(1);
    OK(reinicios == 1 && reinicio >= 10000 && reinicio < 10012);
}

/* Los mandos cambian justo al terminar el cuadro, aunque a la instrucción que lo cruza le falte leerlos */
static int puestos;
static void poner_los_siguientes(Prueba *p) { (void)p; puestos++; }
static void los_mandos(void)
{
    PREPARAR(SUELTA_LA_CPU, PROGRAMA);
    correr(3);
    g.rom[0x100] = 0x3A;                                        /* ld a,(nn): lee 10 ciclos después de empezar */
    g.cpu.pc = 0x100;
    puestos = 0;
    g.cyc = g.plan.fin - 10;
    OK(!plan_mandos(&g) && !puestos);                           /* nadie los pone */
    g.plan.fijo.al_cruzar = poner_los_siguientes;
    g.cyc--;
    OK(!plan_mandos(&g) && !puestos);
    g.cyc++;
    OK(plan_mandos(&g) && plan_mandos(&g) && puestos == 1);     /* una sola vez */
    plan_cuadro_inicio(&g);
    OK(!plan_mandos(&g));
    g.cyc = g.plan.fin;
    OK(plan_mandos(&g) && puestos == 2);
}

/* Con los relojes de Pac-Man y de Pengo, el vblank cae una pizca antes de un ciclo justo, y MAME detiene la CPU en ese o en el
 * anterior. Medido en MAME, cuadro por cuadro, del 3 al 400: en estos, en el justo */
static void una_sola_cpu(void)
{
    static const ArcadeMaquina PACMAN = {
        .chip = { { "maincpu", "Zilog Z80", 3072000 } }, .ancho = 1, .alto = 1, .audio_hz = 1000,
        .pantalla = { .pixel_hz = 6144000, .pixeles = 384, .lineas = 264, .vblank = 224, .cuadro = 224 }, .irq = { { 224, 1, ARCADE_ASSERT_LINE } }
    };
    static const int JUSTO[] = { 3, 4, 5, 6, 7, 8, 9, 10, 12, 13, 14, 15, 18, 19, 20, 23, 24, 25, 26, 29, 30, 31, 35, 36, 40, 41, 0 };
    PREPARAR(PACMAN, PROGRAMA);
    int mal = 0;
    for (int k = 3, i = 0; k <= 400; k++) {
        const int justo = JUSTO[i] == k;
        i += justo;
        mal += plan_ciclo(&g.plan, (u64)k, 0) != 50688u * (u64)k - !justo;
    }
    OK(mal == 0);
    OK(plan_ciclo(&g.plan, 0, 0) == 0 && plan_ciclo(&g.plan, 1, 0) == 50688 && plan_ciclo(&g.plan, 5000000, 0) == (u64)50688 * 5000000u - 1u);
}

/* Lo que nucleos/z80_gen escribiría para el bucle de PROGRAMA */
static int nativas;
static int f_0006(Prueba *g, uint64_t target)
{
    Z80 *z = Z80RC_CPU(g);
    int t, r = 0;
    (void)target;
top:
    switch (z->pc) {
    case 0x0006: goto L_0006;
    case 0x0007: goto L_0007;
    default: return r;
    }
L_0006: /* 3C */
    Z80RC_BEFORE(0x0006);
    { static const uint8_t b[4] = { 0x3C, 0x18, 0xFD, 0x00 };
      Z80X s = { g, z, b, 0, 0x0006, 0, 0 };
      t = z80_exec_main(&s, z80_exec_begin(&s));
      z->pc = s.pc; }
    r = 1;
    nativas++;
    Z80RC_AFTER(0x0006, t);
    if (z->pc == 0x0007) goto L_0007;
    goto top;
L_0007: /* 18 FD */
    Z80RC_BEFORE(0x0007);
    { static const uint8_t b[4] = { 0x18, 0xFD, 0x00, 0x00 };
      Z80X s = { g, z, b, 0, 0x0007, 0, 0 };
      t = z80_exec_main(&s, z80_exec_begin(&s));
      z->pc = s.pc; }
    r = 1;
    nativas++;
    Z80RC_AFTER(0x0007, t);
    if (z->pc == 0x0006) goto L_0006;
    goto top;
}
Z80RecompFn recomp_lookup(uint16_t pc) { return pc == 6 || pc == 7 ? f_0006 : 0; }
Z80RecompFn recomp_copia(const Prueba *p, uint16_t pc) { (void)p; (void)pc; return 0; }

/* Da lo mismo cuadro por cuadro que el intérprete, también cuando el perro guardián reinicia en medio del código recompilado */
static void el_codigo_recompilado(void)
{
    static u64 acaba[60];
    static u16 pc[60];
    PREPARAR(SUELTA_LA_CPU, PROGRAMA);
    plan_perro_tocar(&g);
    for (int k = 0; k < 60; k++) {
        correr(1);
        acaba[k] = g.cyc;
        pc[k] = g.cpu.pc;
    }
    OK(reinicios == 1);
    memcpy(&h, &g, sizeof h);
    PREPARAR(SUELTA_LA_CPU, PROGRAMA);
    plan_perro_tocar(&g);
    metrica_reiniciar(&g);
    int distintos = 0;
    for (int k = 0; k < 60; k++) {
        plan_cuadro_nativo(&g);
        distintos += g.cyc != acaba[k] || g.cpu.pc != pc[k];
    }
    h.plan.reinicio = g.plan.reinicio;          /* solo la apaga el código recompilado, que es quien la mira */
    OK(distintos == 0 && reinicios == 1 && !memcmp(&g, &h, sizeof h));
    OK(plan_comparar(&g, &h) == NULL && cpu_comparar(&g, &h) == NULL);
    /* El intérprete, lo que no está en el código recompilado: lo de antes del bucle, dos veces, y el manejador */
    OK(metrica.ins_nat == (unsigned long long)nativas && nativas > 10000 && metrica.motivo[MOTIVO_FALTA] == metrica.ins_int);
    OK(metrica.ins_int == 2 * 3 + 60 * 7 && metrica.irq == 60 * 13 && metrica.espera == 0);
    OK(metrica.nat + metrica.rom + metrica.irq == g.cyc);
}

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    OK(cpu_mapa_error() == NULL);
    la_irq();
    ei_y_halt();
    el_perro();
    los_mandos();
    una_sola_cpu();
    el_codigo_recompilado();
    printf("%d comprobaciones, %d fallos\n", hechas, fallos);
    return fallos != 0;
}
