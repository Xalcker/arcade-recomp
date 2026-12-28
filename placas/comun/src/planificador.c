/*
 * El planificador (ver planificador.h). De la CPU principal solo conoce las cpu_* de CPU_HEADER (cpu.h).
 */
#include <string.h>

#include "cpu.h"
#include PLACA_HEADER
#include CPU_HEADER

#include "oraculo.h"
#include "planificador.h"

#ifdef CPU_DEFINIR
CPU_DEFINIR     /* lo que esa CPU no define en su núcleo */
#endif

/* MAME da el reloj que entra al chip: cuántos de sus ciclos hacen uno de la CPU */
#ifndef CPU_RELOJ_ENTRE
#define CPU_RELOJ_ENTRE 1u
#endif
/* 1 en la CPU cuyo cyc, en cada acceso, dice cuándo termina ese ciclo y no cuándo empieza */
#ifndef CPU_HORA_AL_TERMINAR
#define CPU_HORA_AL_TERMINAR 0
#endif

typedef struct PLACA Placa;

/* --- De líneas a ciclos --- */

#define SEGUNDO 1000000000000000000u    /* en attosegundos */

/* MAME guarda lo que dura un ciclo en attosegundos enteros, así que sus horas van una pizca por detrás de las exactas: un acceso que cae
 * justo al empezar una muestra es todavía de la anterior (medido en una partida de 10 minutos de knights: a 1,4 millonésimas del borde) */
uint64_t plan_muestra(uint64_t t, uint32_t hz, uint32_t reloj)
{
    const uint64_t entera = t * hz / reloj, resto = t * hz % reloj;
    const double atraso = (double)t * hz * (double)(SEGUNDO % reloj) / 1e18;        /* en 1/reloj de muestra */
    return entera && (double)resto < atraso ? entera - 1u : entera;
}

static uint64_t mcd(uint64_t a, uint64_t b)
{
    while (b) {
        const uint64_t r = a % b;
        a = b;
        b = r;
    }
    return a;
}

/* La línea n cae justo en el ciclo c, menos una pizca: ¿detiene MAME a la CPU un ciclo antes? Con varias CPU, siempre. Con una sola, no
 * al principio: para saber cuántos ciclos corre hasta ahí desde el corte anterior, MAME divide con los 31 bits altos del periodo, y
 * mientras la pizca es menor que lo que eso redondea, le salen todos. Crece en cada cuadro: en Pac-Man y en Pengo, el empate se
 * deshace entre los cuadros 11 y 45, según de dónde venga el tramo (medido en los 400 primeros, uno por uno). El corte anterior es el
 * fin del vblank o la mezcla del sonido, 50 veces por segundo */
static int una_pizca_antes(const Planificador *p, uint64_t n, uint64_t c)
{
    if (!plan_placa.una_cpu) return 1;
    const ArcadePantalla *t = &p->fijo.maquina->pantalla;
    const uint64_t mezcla = p->fijo.maquina->chip[0].hz / CPU_RELOJ_ENTRE / 50u;
    const uint64_t vblank = n > t->vblank ? (n - t->vblank) * p->fijo.ciclos / p->fijo.entre : 0, sonido = (c - 1u) / mezcla * mezcla;
    const uint64_t tramo = c - (vblank > sonido ? vblank : sonido);
    const uint64_t pizca = c * p->fijo.as_ciclo - n * p->fijo.as_linea;         /* módulo 2^64: la diferencia es pequeña */
    int s = 0;
    while (p->fijo.as_ciclo >> s >> 31) s++;
    return ((tramo * p->fijo.as_ciclo - pizca) >> s) / (p->fijo.as_ciclo >> s) < tramo;
}

/* Los ciclos enteros que caben en MAME antes de la hora de la línea n, contando los attosegundos que pierde al truncar el ciclo y el píxel */
static uint64_t ciclos_antes_de(const Planificador *p, uint64_t n)
{
    uint64_t c = n * p->fijo.ciclos / p->fijo.entre;
    int64_t sobra = (int64_t)(n * p->fijo.as_linea - c * p->fijo.as_ciclo);         /* módulo 2^64: la diferencia es pequeña */
    for (; sobra < 0; sobra += (int64_t)p->fijo.as_ciclo) c--;
    for (; sobra >= (int64_t)p->fijo.as_ciclo; sobra -= (int64_t)p->fijo.as_ciclo) c++;
    return c;
}

/* El ciclo de la CPU en que empieza la línea n, contada desde el encendido. Hacia abajo: MAME corre la CPU hasta el ciclo entero
 * anterior a la hora de la línea, y ahí lo que pasa en ella ya pasó (medido: hacia arriba, algunas IRQ se atienden una
 * instrucción más tarde que en MAME). `pizca`: MAME cuenta el tiempo en attosegundos enteros; si el periodo del reloj de los
 * píxeles no lo es, lo trunca, y la línea que caería justo en un ciclo cae una pizca antes, o sea en el anterior (medido en
 * partidas de Snow Bros y de X-Men; en CPS1, cuyo periodo es exacto, no pasa). Si cyc dice cuándo termina cada ciclo, es el primero que
 * ya no cabe antes de la línea (medido en The Simpsons) */
static uint64_t ciclo_de_la_linea(const Planificador *p, uint64_t n)
{
    const uint64_t x = n * p->fijo.ciclos;
    if (plan_placa.reparto) return ciclos_antes_de(p, n) + CPU_HORA_AL_TERMINAR;
    if (CPU_HORA_AL_TERMINAR) return (x + p->fijo.entre - 1u) / p->fijo.entre;
    const uint64_t c = x / p->fijo.entre;
    return c - (p->fijo.pizca && c && x % p->fijo.entre == 0 && una_pizca_antes(p, n, c));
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
    const uint64_t hz = m->chip[0].hz / CPU_RELOJ_ENTRE, d = mcd(hz * t->pixeles, t->pixel_hz);
    p->fijo.maquina = m;
    p->fijo.ciclos = hz * t->pixeles / d;
    p->fijo.entre = t->pixel_hz / d;
    p->fijo.pizca = SEGUNDO % t->pixel_hz != 0;
    p->fijo.as_ciclo = SEGUNDO / hz;
    p->fijo.as_linea = SEGUNDO / t->pixel_hz * t->pixeles;
    p->fijo.primera = (t->cuadro + t->lineas - t->vblank) % t->lineas;
    p->fijo.perro = m->perro_ciclos ? m->perro_ciclos : hz * m->perro_ms / 1000u;
    p->fijo.eventos = 0;
    p->fijo.sueltas = 0;
    agregar(p, (t->vblank + t->lineas - t->cuadro) % t->lineas, 0);
    for (int i = 0; i < ARCADE_IRQS && m->irq[i].nivel; i++) {
        if (m->irq[i].modo == ARCADE_DE_UN_CHIP) continue;
        agregar(p, (m->irq[i].linea + t->lineas - t->cuadro) % t->lineas, m->irq[i].nivel);
        if (m->irq[i].modo == ARCADE_HOLD_LINE) p->fijo.sueltas |= (uint8_t)(1u << m->irq[i].nivel);
    }
}

/* --- Lo que pasa en el cuadro --- */

static void poner_siguiente(Planificador *p)
{
    p->siguiente = p->evento_ciclo < p->alarma ? p->evento_ciclo : p->alarma;
    if (p->fin < p->siguiente) p->siguiente = p->fin;
}

/* Deja a la vista el siguiente suceso del cuadro */
static void siguiente_evento(Placa *g)
{
    Planificador *p = &g->plan;
    p->evento_ciclo = p->evento < p->fijo.eventos ? plan_ciclo(p, g->cuadros, p->fijo.evento[p->evento].linea) : UINT64_MAX;
    poner_siguiente(p);
}

void plan_irq_pedir(Placa *g, int nivel, uint64_t ciclo)
{
    Planificador *p = &g->plan;
    if (plan_placa.irq_abierta && !plan_placa.irq_abierta(g, nivel)) return;
    p->pedidas[nivel]++;
    /* La que llega mientras la CPU reconoce la anterior no es otra: la línea todavía estaba puesta y se suelta con ella (medido en The
     * Punisher, que abre las IRQ con una esperando justo al empezar el vblank) */
    if (ciclo <= p->irq_suelta[nivel]) return;
    if (!(p->irq_pend >> nivel & 1u)) p->irq_ciclo[nivel] = ciclo;
    p->irq_pend |= (uint8_t)(1u << nivel);
    p->proximo = 0;
}

/* Un suceso del cuadro, en su ciclo */
static void hacer(Placa *g, int evento, uint64_t ciclo)
{
    Planificador *p = &g->plan;
    const int nivel = p->fijo.evento[evento].nivel;
    if (nivel) plan_irq_pedir(g, nivel, ciclo);
    else {
        p->vblank_ciclo = ciclo;
        p->perro_vblanks++;
        if (plan_placa.vblank) plan_placa.vblank(g);
    }
}

/* Lo que ya tocaba en el ciclo en que está la CPU */
static void hasta_ahora(Placa *g)
{
    Planificador *p = &g->plan;
    while (g->cyc >= p->evento_ciclo || g->cyc >= p->alarma) {
        if (p->alarma < p->evento_ciclo) {
            p->alarma = UINT64_MAX;
            poner_siguiente(p);
            plan_placa.alarma(g);
            continue;
        }
        hacer(g, p->evento, p->evento_ciclo);
        p->evento++;
        siguiente_evento(g);
    }
}

void plan_al_dia(Placa *g)
{
    Planificador *p = &g->plan;
    hasta_ahora(g);
    if (g->cyc < p->fin || !p->fin) return;
    while (p->adelantados < p->fijo.eventos && !p->fijo.evento[p->adelantados].linea) hacer(g, p->adelantados++, p->fin);
}

/* La CPU ve la IRQ pedida de nivel más alto, de las que ya puede ver. Y con eso, hasta cuándo no hay nada que decidir */
static void mirar_irq(Placa *g)
{
    Planificador *p = &g->plan;
    int alta = 0, vista = 0;
    for (int n = 7; n && !vista; n--) {
        if (!(p->irq_pend >> n & 1u)) continue;
        if (!alta) alta = n;
        if (cpu_ve_irq(g, p->irq_ciclo[n])) vista = n;
    }
    cpu_poner_irq(g, vista);

    p->proximo = 0;
    if (oraculo_activo || vista != alta) return;
    p->proximo = p->siguiente;
    if (p->perro_armado && p->perro_ciclo + p->fijo.perro < p->proximo) p->proximo = p->perro_ciclo + p->fijo.perro;
}

/* Si se acabó el plazo del perro guardián, reinicia la placa */
static int mirar_perro(Placa *g)
{
    Planificador *p = &g->plan;
    const uint32_t cuadros = p->fijo.maquina->perro_cuadros;
    if (!(p->perro_armado && g->cyc - p->perro_ciclo >= p->fijo.perro) && !(cuadros && p->perro_vblanks >= cuadros)) return 0;
    p->reinicios++;
    plan_placa.reiniciar(g);
    return 1;
}

static int decidir(Placa *g)
{
    Planificador *p = &g->plan;
    cpu_tiempo_anotar(g, p->entrada);
    p->entrada = 0;
    hasta_ahora(g);
    mirar_irq(g);
    if (oraculo_activo && plan_placa.volcado) plan_placa.volcado(g);
    if (mirar_perro(g)) p->reinicio = 1;
    if (g->cyc < p->fin) return 0;
    if (plan_placa.exacta) plan_al_dia(g);
    if (plan_placa.fin) plan_placa.fin(g);
    p->proximo = 0;
    return 1;
}

int plan_despues(Placa *g)
{
    if (g->cyc + CPU_AJUSTE_MAX < g->plan.proximo) {
        cpu_tiempo_seguir(g);
        return 0;
    }
    return decidir(g);
}

void plan_cuadro_inicio(Placa *g)
{
    Planificador *p = &g->plan;
    p->inicio = plan_ciclo(p, g->cuadros, 0);
    p->fin = plan_ciclo(p, (uint64_t)g->cuadros + 1u, 0);
    p->evento = p->adelantados;
    p->adelantados = 0;
    p->cruzado = 0;
    /* En el encendido no hay vblank: el cuadro 0 que empieza ahí se salta lo de esa línea */
    if (!g->cuadros && !p->fijo.primera) while (p->evento < p->fijo.eventos && !p->fijo.evento[p->evento].linea) p->evento++;
    siguiente_evento(g);
    if (plan_placa.cuadro) plan_placa.cuadro(g);
    hasta_ahora(g);
    mirar_irq(g);
    mirar_perro(g);         /* si el cuadro empieza en el vblank, el que se acaba de contar */
}

void plan_cuadro(Placa *g)
{
    plan_cuadro_inicio(g);
    cpu_correr(g, plan_despues);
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
    p->perro_vblanks = 0;
    p->alarma = UINT64_MAX;
    poner_siguiente(p);
    cpu_reiniciar(g);
}

void plan_encender(Placa *g, const ArcadeMaquina *maquina)
{
    Planificador *p = &g->plan;
    Planificador limpio;
    memset(&limpio, 0, sizeof limpio);
    limpio.fijo.al_tocar_perro = p->fijo.al_tocar_perro;
    limpio.fijo.al_atender = p->fijo.al_atender;
    limpio.fijo.al_cruzar = p->fijo.al_cruzar;
    limpio.evento_ciclo = limpio.alarma = limpio.siguiente = UINT64_MAX;    /* hasta que empiece el primer cuadro no pasa nada */
    *p = limpio;
    tomar_la_maquina(p, maquina);
    cpu_limpiar(g);
    g->cyc = 0;
    g->unmapped = 0;
    g->ult_sin_dispositivo = 0;
    g->cuadros = 0;
    plan_reiniciar(g);
    cpu_poner_en_fase(g);
}

void plan_perro_tocar(Placa *g)
{
    Planificador *p = &g->plan;
    p->perro_ciclo = g->cyc;
    p->perro_vblanks = 0;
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

void plan_alarma(Placa *g, uint64_t ciclo)
{
    g->plan.alarma = ciclo;
    g->plan.proximo = 0;
    poner_siguiente(&g->plan);
}

int plan_mandos(Placa *g)
{
    Planificador *p = &g->plan;
    if (!p->fijo.al_cruzar || cpu_ciclo_lectura(g) < p->fin) return 0;
    if (!p->cruzado) p->fijo.al_cruzar(g);
    p->cruzado = 1;
    return 1;
}

/* La CPU atiende la IRQ (la llama su núcleo) */
void CPU_AL_ATENDER(Placa *g, int nivel)
{
    Planificador *p = &g->plan;
    const uint64_t fin_iack = cpu_reconocer(g);
    if (p->fijo.sueltas >> nivel & 1u) {
        p->irq_pend &= (uint8_t)~(1u << nivel);
        p->irq_suelta[nivel] = fin_iack;
    }
    p->entrada = 1;
    p->proximo = 0;
    p->atendidas[nivel & 7]++;
    if (p->fijo.al_atender) p->fijo.al_atender(g, nivel);
    if (plan_placa.atendida) plan_placa.atendida(g, fin_iack);
    if (!oraculo_activo) return;
    if (plan_placa.volcado_iack) plan_placa.volcado_iack(g, fin_iack);
    oraculo_irq(g, nivel);
}

const char *plan_comparar(const Placa *a, const Placa *b)
{
    const Planificador *x = &a->plan, *y = &b->plan;
    if (cpu_tiempo_distinto(a, b)) return "tiempo o punto de la IRQ";
    if (x->inicio != y->inicio || x->fin != y->fin || x->evento != y->evento || x->cruzado != y->cruzado || x->alarma != y->alarma)
        return "cuadro";
    if (x->irq_pend != y->irq_pend || memcmp(x->irq_ciclo, y->irq_ciclo, sizeof x->irq_ciclo) ||
        memcmp(x->irq_suelta, y->irq_suelta, sizeof x->irq_suelta))
        return "IRQ pedidas";
    if (memcmp(x->pedidas, y->pedidas, sizeof x->pedidas) || memcmp(x->atendidas, y->atendidas, sizeof x->atendidas))
        return "cuenta de IRQ pedidas o atendidas";
    if (x->perro_armado != y->perro_armado || x->perro_ciclo != y->perro_ciclo || x->perro_vblanks != y->perro_vblanks ||
        x->reinicios != y->reinicios)
        return "perro guardián";
    return NULL;
}
