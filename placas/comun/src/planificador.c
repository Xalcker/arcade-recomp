/*
 * El planificador de las placas con 68000 (ver planificador.h).
 */
#include <string.h>

#include "m68k.h"
#include M68K_HOST_HEADER

#include "oraculo.h"
#include "planificador.h"

typedef struct M68K_HOST Placa;

/* --- Los tiempos del 68000 --- */

#ifdef PLAN_SIN_TIEMPOS_DE_MAME

#define AJUSTE_MAX 0u
static void empezar(Placa *g) { (void)g; }
static void seguir(Placa *g) { (void)g; }
static void anotar(Placa *g, int entrada) { (void)g; (void)entrada; }
static int la_ve(const Placa *g, uint64_t ciclo) { (void)g; (void)ciclo; return 1; }
static uint64_t reconocer(Placa *g) { return g->cyc; }

#else

#include "m68k_tiempo.h"

#define AJUSTE_MAX M68K_AJUSTE_MAX
static void empezar(Placa *g) { g->irq_hasta = 0; m68k_tiempo_empezar(g); }
static void seguir(Placa *g) { m68k_tiempo_seguir(g); }
static void anotar(Placa *g, int entrada) { m68k_tiempo_anotar(g, entrada); }

/* El 68000 decide si atiende una IRQ antes de terminar la instrucción (nucleos/m68k_irq): la que llega después espera a la
 * siguiente. Parado en STOP la ve al momento */
static int la_ve(const Placa *g, uint64_t ciclo) { return g->cpu.stopped || g->irq_hasta >= ciclo; }

/* La entrada por autovector espera al reloj E. Devuelve el ciclo en que termina el reconocimiento */
static uint64_t reconocer(Placa *g)
{
    const uint64_t fin_iack = m68k_reloj_e(g->cyc);
    g->cyc = m68k_ciclo_tras_iack(fin_iack);
    return fin_iack;
}

#endif

/* --- De líneas a ciclos --- */

static uint64_t mcd(uint64_t a, uint64_t b)
{
    while (b) {
        const uint64_t r = a % b;
        a = b;
        b = r;
    }
    return a;
}

/* El ciclo del 68000 en que empieza la línea n, contada desde el encendido. Hacia abajo: MAME corre la CPU hasta el ciclo entero
 * anterior a la hora de la línea, y ahí lo que pasa en ella ya pasó (medido: hacia arriba, algunas IRQ se atienden una
 * instrucción más tarde que en MAME). `pizca`: MAME cuenta el tiempo en attosegundos enteros; si el periodo del reloj de los
 * píxeles no lo es, lo trunca, y la línea que caería justo en un ciclo cae una pizca antes, o sea en el anterior (medido en
 * partidas de Snow Bros y de X-Men; en CPS1, cuyo periodo es exacto, no pasa) */
static uint64_t ciclo_de_la_linea(const Planificador *p, uint64_t n)
{
    const uint64_t x = n * p->fijo.ciclos;
    const uint64_t c = x / p->fijo.entre;
    return c - (p->fijo.pizca && c && x % p->fijo.entre == 0);
}

uint64_t plan_ciclo(const Planificador *p, uint64_t k, uint32_t n)
{
    return ciclo_de_la_linea(p, p->fijo.primera + k * p->fijo.maquina->pantalla.lineas + n);
}

/* Pone un suceso en su sitio de la lista, detrás de los de su misma línea */
static void agregar(Planificador *p, uint32_t linea, uint8_t nivel)
{
    int i = p->fijo.eventos++;
    for (; i > 0 && p->fijo.evento[i - 1].linea > linea; i--) p->fijo.evento[i] = p->fijo.evento[i - 1];
    p->fijo.evento[i].linea = linea;
    p->fijo.evento[i].nivel = nivel;
}

static void tomar_la_maquina(Planificador *p, const ArcadeMaquina *m)
{
    const ArcadePantalla *t = &m->pantalla;
    const uint64_t hz = m->chip[0].hz, d = mcd(hz * t->pixeles, t->pixel_hz);
    p->fijo.maquina = m;
    p->fijo.ciclos = hz * t->pixeles / d;
    p->fijo.entre = t->pixel_hz / d;
    p->fijo.pizca = 1000000000000000000u % t->pixel_hz != 0;
    p->fijo.primera = (t->cuadro + t->lineas - t->vblank) % t->lineas;
    p->fijo.perro = hz * m->perro_ms / 1000u;
    p->fijo.eventos = 0;
    p->fijo.sueltas = 0;
    agregar(p, (t->vblank + t->lineas - t->cuadro) % t->lineas, 0);
    for (int i = 0; i < ARCADE_IRQS && m->irq[i].nivel; i++) {
        agregar(p, (m->irq[i].linea + t->lineas - t->cuadro) % t->lineas, m->irq[i].nivel);
        if (m->irq[i].modo == ARCADE_HOLD_LINE) p->fijo.sueltas |= (uint8_t)(1u << m->irq[i].nivel);
    }
}

/* --- Lo que pasa en el cuadro --- */

/* Deja a la vista el siguiente suceso del cuadro */
static void siguiente_evento(Placa *g)
{
    Planificador *p = &g->plan;
    p->evento_ciclo = p->evento < p->fijo.eventos ? plan_ciclo(p, g->cuadros, p->fijo.evento[p->evento].linea) : UINT64_MAX;
}

static void pedir(Placa *g, int nivel, uint64_t ciclo)
{
    Planificador *p = &g->plan;
    if (plan_placa.irq_abierta && !plan_placa.irq_abierta(g, nivel)) return;
    if (!(p->irq_pend >> nivel & 1u)) p->irq_ciclo[nivel] = ciclo;
    p->irq_pend |= (uint8_t)(1u << nivel);
    p->pedidas[nivel]++;
}

/* Lo que ya tocaba en el ciclo en que está el 68000 */
static void hasta_ahora(Placa *g)
{
    Planificador *p = &g->plan;
    while (g->cyc >= p->evento_ciclo) {
        const int nivel = p->fijo.evento[p->evento].nivel;
        if (nivel) pedir(g, nivel, p->evento_ciclo);
        else if (plan_placa.vblank) plan_placa.vblank(g);
        p->evento++;
        siguiente_evento(g);
    }
}

/* El 68000 ve la IRQ pedida de nivel más alto, de las que ya puede ver. Y con eso, hasta cuándo no hay nada que decidir */
static void mirar_irq(Placa *g)
{
    Planificador *p = &g->plan;
    int alta = 0, vista = 0;
    for (int n = 7; n && !vista; n--) {
        if (!(p->irq_pend >> n & 1u)) continue;
        if (!alta) alta = n;
        if (la_ve(g, p->irq_ciclo[n])) vista = n;
    }
    g->cpu.ipl = (uint8_t)vista;

    p->proximo = 0;
    if (oraculo_activo || vista != alta) return;
    p->proximo = p->fin < p->evento_ciclo ? p->fin : p->evento_ciclo;
    if (p->perro_armado && p->perro_ciclo + p->fijo.perro < p->proximo) p->proximo = p->perro_ciclo + p->fijo.perro;
}

static int decidir(Placa *g)
{
    Planificador *p = &g->plan;
    anotar(g, p->entrada);
    p->entrada = 0;
    hasta_ahora(g);
    mirar_irq(g);
    if (oraculo_activo && plan_placa.volcado) plan_placa.volcado(g);
    if (p->perro_armado && g->cyc - p->perro_ciclo >= p->fijo.perro) {
        p->reinicios++;
        p->reinicio = 1;
        plan_placa.reiniciar(g);
    }
    if (g->cyc < p->fin) return 0;
    if (plan_placa.fin) plan_placa.fin(g);
    p->proximo = 0;
    return 1;
}

int plan_despues(Placa *g)
{
#ifdef PLAN_TRAS_INSTRUCCION
    PLAN_TRAS_INSTRUCCION(g);
#endif
    if (g->cyc + AJUSTE_MAX < g->plan.proximo) {
        seguir(g);
        return 0;
    }
    return decidir(g);
}

void plan_cuadro_inicio(Placa *g)
{
    Planificador *p = &g->plan;
    p->inicio = plan_ciclo(p, g->cuadros, 0);
    p->fin = plan_ciclo(p, (uint64_t)g->cuadros + 1u, 0);
    p->evento = 0;
    /* En el encendido no hay vblank: el cuadro 0 que empieza ahí se salta lo de esa línea */
    if (!g->cuadros && !p->fijo.primera) while (p->evento < p->fijo.eventos && !p->fijo.evento[p->evento].linea) p->evento++;
    siguiente_evento(g);
    if (plan_placa.cuadro) plan_placa.cuadro(g);
    hasta_ahora(g);
    mirar_irq(g);
}

void plan_cuadro(Placa *g)
{
    plan_cuadro_inicio(g);
    m68k_run(g, plan_despues);
    g->cuadros++;
}

/* --- Lo que llama la placa --- */

void plan_reiniciar(Placa *g)
{
    Planificador *p = &g->plan;
    p->irq_pend = 0;
    p->entrada = 0;
    p->proximo = 0;
    p->perro_armado = 0;
    m68k_reset(g);
    empezar(g);
}

void plan_encender(Placa *g, const ArcadeMaquina *maquina)
{
    Planificador *p = &g->plan;
    Planificador limpio;
    memset(&limpio, 0, sizeof limpio);
    limpio.fijo.al_tocar_perro = p->fijo.al_tocar_perro;
    limpio.fijo.al_atender = p->fijo.al_atender;
    limpio.evento_ciclo = UINT64_MAX;       /* hasta que empiece el primer cuadro no pasa nada */
    *p = limpio;
    tomar_la_maquina(p, maquina);
    memset(g->exc_count, 0, sizeof g->exc_count);
    g->cyc = 0;
    g->jb = NULL;
    g->unmapped = 0;
    g->ult_sin_dispositivo = 0;
    g->cuadros = 0;
    g->met_c0 = 0;
    plan_reiniciar(g);
#ifndef PLAN_SIN_TIEMPOS_DE_MAME
    g->cyc = M68K_CICLO_INICIAL;        /* la fase de MAME con el vblank y con el reloj E */
    empezar(g);
#endif
}

void plan_perro_tocar(Placa *g)
{
    Planificador *p = &g->plan;
    p->perro_ciclo = g->cyc;
    if (!p->perro_armado && p->fijo.perro) {
        p->perro_armado = 1;
        p->proximo = 0;         /* su plazo puede acabar antes de lo que se había calculado; el de los toques siguientes, no */
    }
    if (p->fijo.al_tocar_perro) p->fijo.al_tocar_perro(g);
}

void plan_irq_soltar(Placa *g, int nivel)
{
    g->plan.irq_pend &= (uint8_t)~(1u << nivel);
    g->plan.proximo = 0;
}

/* El 68000 atiende la IRQ (lo llama nucleos/m68k) */
void m68k_int_ack(Placa *g, int nivel)
{
    Planificador *p = &g->plan;
    const uint64_t fin_iack = reconocer(g);
    p->irq_pend &= (uint8_t)~(p->fijo.sueltas & 1u << nivel);
    p->entrada = 1;
    p->proximo = 0;
    p->atendidas[nivel & 7]++;
    if (p->fijo.al_atender) p->fijo.al_atender(g, nivel);
    if (!oraculo_activo) return;
    if (plan_placa.volcado_iack) plan_placa.volcado_iack(g, fin_iack);
    oraculo_irq(g, nivel);
}

const char *plan_comparar(const Placa *a, const Placa *b)
{
    const Planificador *x = &a->plan, *y = &b->plan;
#ifndef PLAN_SIN_TIEMPOS_DE_MAME
    if (a->ins_ini != b->ins_ini || a->ins_op != b->ins_op || a->irq_hasta != b->irq_hasta) return "tiempo o punto de la IRQ";
#endif
    if (x->inicio != y->inicio || x->fin != y->fin || x->evento != y->evento) return "cuadro";
    if (x->irq_pend != y->irq_pend || memcmp(x->irq_ciclo, y->irq_ciclo, sizeof x->irq_ciclo)) return "IRQ pedidas";
    if (memcmp(x->pedidas, y->pedidas, sizeof x->pedidas) || memcmp(x->atendidas, y->atendidas, sizeof x->atendidas))
        return "cuenta de IRQ pedidas o atendidas";
    if (x->perro_armado != y->perro_armado || x->perro_ciclo != y->perro_ciclo || x->reinicios != y->reinicios)
        return "perro guardián";
    return NULL;
}
