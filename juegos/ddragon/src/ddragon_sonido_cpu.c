/*
 * La CPU del sonido de Double Dragon, un MC6809. Es el mismo núcleo de la principal (nucleos/m6809), que aquí se compila otra vez con la
 * estructura del sonido, sin lo del HD6309 y con otros nombres.
 *
 * MAME la corre en tramos, y si uno se acaba a media instrucción, el siguiente acceso ya es del que viene: entre tanto corren los relojes, y la
 * principal puede haber cambiado algo. El intérprete no sabe quedarse a la mitad, así que la instrucción que no cabe se deshace, y en el tramo
 * que sigue se hace otra vez: los accesos que ya hizo no se repiten, sino que se recuerda lo que leyó.
 */
#define DD_M6809_HOST_H         /* en lugar del m6809_host.h de la placa */
#define M6809_HOST        DdSonido
#define M6809_HOST_HEADER "ddragon_sonido.h"

#define m6809_leer          dd_m6809_leer
#define m6809_escribir      dd_m6809_escribir
#define m6809_ver           dd_m6809_ver
#define m6809_op            dd_m6809_op
#define m6809_decodificar   dd_m6809_decodificar
#define m6809_toca_pc       dd_m6809_toca_pc
#define m6809_desensamblar  dd_m6809_desensamblar
#define m6809_reiniciar     dd_m6809_reiniciar
#define m6809_linea_nmi     dd_m6809_linea_nmi
#define m6809_interpretar   dd_m6809_interpretar
#define m6809_entrar        dd_m6809_entrar

#include "../../../nucleos/m6809/m6809.c"

static Dd *la_placa(const DdSonido *s) { return (Dd *)((char *)s - offsetof(Dd, son)); }

/* --- El bus --- */

/* El lugar del siguiente acceso en la instrucción, o -1 si ya no cabe en el tramo. `nuevo`: si hay que hacerlo, y no solo recordarlo */
static int turno(DdSonido *s, int *nuevo)
{
    DdPaso *p = &s->paso;
    if (p->no_cabe) return -1;
    const int n = p->van++;
    *nuevo = n >= p->hechos;
    if (*nuevo) {
        if (s->cyc > s->fin) {
            p->no_cabe = 1;
            return -1;
        }
        p->hechos++;
        reparto_acceso(&la_placa(s)->rep, s->cyc);
    }
    return n % DD_ACCESOS;
}

/* Si en este acceso le cambió algo a alguien, su tramo termina ahí */
static void cortar(DdSonido *s)
{
    if (reparto_cortado(&la_placa(s)->rep) && s->cyc < s->fin) s->fin = s->cyc;
}

uint8_t m6809_leer(DdSonido *s, uint16_t a)
{
    int nuevo = 0;
    const int n = turno(s, &nuevo);
    if (n < 0) return 0;
    if (nuevo) {
        s->paso.leido[n] = ddragon_sonido_leer(la_placa(s), a);
        cortar(s);
    }
    return s->paso.leido[n];
}

void m6809_escribir(DdSonido *s, uint16_t a, uint8_t v)
{
    int nuevo = 0;
    if (turno(s, &nuevo) < 0 || !nuevo) return;
    ddragon_sonido_escribir(la_placa(s), a, v);
    cortar(s);
}

uint8_t m6809_ver(const DdSonido *s, uint16_t a) { return ddragon_sonido_ver(la_placa(s), a); }

/* --- El tramo --- */

void ddragon_sonido_cpu_reiniciar(Dd *g)
{
    DdSonido *s = &g->son;
    memset(&s->paso, 0, sizeof s->paso);
    m6809_reiniciar(s);
    s->cyc = g->rep.cpu[DD_DEL_SONIDO].ciclos + M9_ARRANQUE;
}

static void una_instruccion(DdSonido *s)
{
    if (m6809_por_atender(&s->cpu)) m6809_entrar(s);
    else if (s->cpu.espera) s->cyc++;
    else m6809_interpretar(s);
}

/* s->cyc es el ciclo del acceso que sigue: mientras quepa en el tramo, empieza otra instrucción. Puede ir unos por delante de los que dice
 * aquí, porque los internos de una instrucción no miran si se acabó */
u32 dd_sonido_correr(Dd *g, u32 ciclos)
{
    DdSonido *s = &g->son;
    DdPaso *p = &s->paso;
    const u64 desde = g->rep.cpu[DD_DEL_SONIDO].ciclos;
    u64 hasta = 0;
    s->fin = desde + ciclos;
    while (p->a_medias || s->cyc <= s->fin) {
        if (!p->a_medias) {                     /* las líneas las mira al empezar cada instrucción */
            s->cpu.irq = s->irq;
            s->cpu.firq = s->firq;
            p->antes = s->cpu;
            p->cyc = s->cyc;
            p->hechos = 0;
        }
        p->van = p->no_cabe = 0;
        una_instruccion(s);
        p->a_medias = p->no_cabe;
        hasta = m6809_se_para_en(&s->cpu, s->fin);
        if (p->a_medias) {
            s->cpu = p->antes;
            s->cyc = p->cyc;
            break;
        }
    }
    return (u32)((hasta ? hasta : m6809_se_para_en(&s->cpu, s->fin)) - desde);
}
