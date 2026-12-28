/*
 * Control de la placa Neo Geo MVS (ver neogeo_placa.h), como neogeo.cpp de MAME 0.289.
 *
 * El 68000 y el Z80 se esperan por los dos latches, así que el tiempo se reparte como en MAME (placas/comun/src/reparto.h): cada
 * temporizador suyo corta el tramo. Las horas van en attosegundos enteros, como las suyas:
 *   - una línea (la de los sprites, y los avisos de la pantalla caen ahí);
 *   - la IRQ del vblank, 58 pasos del reloj maestro (24 MHz) después de empezar el vblank;
 *   - a los 1146, la recarga del temporizador de la posición de pantalla, si el registro de control la pide;
 *   - el de la posición de pantalla dura contador + 1 puntos (6 MHz);
 *   - los del YM2610 y los del reloj uPD4990A;
 *   - la mezcla del sonido, 50 veces por segundo.
 * Tras escribir el latch del Z80, MAME pide tramos cortos durante 50 microsegundos (perfect_quantum).
 */
#include <string.h>

#include "neogeo_load.h"
#include "neogeo_oraculo.h"
#include "neogeo_placa.h"
#include "neogeo_sonido.h"
#include "neogeo_video.h"

/* Lo más que dura un tramo tras escribir el latch del Z80: un ciclo suyo */
#define PERFECTO        (REPARTO_SEGUNDO / NG_Z80_HZ)
#define PERFECTO_DURA   (REPARTO_SEGUNDO / 20000u)

#define ENTRE_MEZCLAS   (REPARTO_SEGUNDO / 50u)

/* El primer ciclo del 68000 que no va antes de esa hora. Las horas son módulo 2^64: se cuenta desde donde va */
static u64 ciclo_de(const Neogeo *g, u64 hora)
{
    const u64 c = g->rep.cpu[NG_CPU_68000].ciclos, as = NG_AS_68000;
    const int64_t d = (int64_t)(hora - c * as);
    return d >= 0 ? c + ((u64)d + as - 1u) / as : c - (u64)-d / as;
}

/* La alarma es para lo que mira la CPU entre instrucciones, las IRQ: el 68000 de MAME termina su parte en cuanto llega al límite. Los
 * accesos compartidos tienen su propio umbral (neogeo_al_dia) */
static void poner_alarma(Neogeo *g) { plan_alarma(g, g->rep.limite); }

/* --- Las IRQ --- */

/* Empieza a contar el temporizador de la posición de pantalla desde esa hora; `en_marcha`: lo pide el 68000 */
static void contar_desde(Neogeo *g, u64 hora, int en_marcha)
{
    if (g->contador + 1u == 0) return;
    hora += ((u64)g->contador + 1u) * NG_AS_PUNTO;
    if (en_marcha) reparto_reloj_cpu(&g->rep, NG_R_POSICION, hora);
    else reparto_reloj(&g->rep, NG_R_POSICION, hora);
}

void neogeo_contador_alto(Neogeo *g, u16 dato) { g->contador = (g->contador & 0x0000FFFFu) | (u32)dato << 16; }

void neogeo_contador_bajo(Neogeo *g, u64 ciclo, u16 dato)
{
    g->contador = (g->contador & 0xFFFF0000u) | dato;
    if (!(g->irq2_ctrl & NG_IRQ2_AL_ESCRIBIR)) return;
    reparto_acceso(&g->rep, ciclo);
    g->corte_en = ciclo;
    contar_desde(g, g->rep.ahora, 1);
    poner_alarma(g);
}

/* Cambiar las líneas de IRQ es, en MAME, un temporizador para ahora mismo: corta el tramo del 68000 */
void neogeo_irq_reconocer(Neogeo *g, u64 ciclo, u16 dato)
{
    if (dato & 1) plan_irq_soltar(g, NG_IRQ_ENCENDIDO);
    if (dato & 2) plan_irq_soltar(g, NG_IRQ_POSICION);
    if (dato & 4) plan_irq_soltar(g, NG_IRQ_VBLANK);
    reparto_acceso(&g->rep, ciclo);
    g->corte_en = ciclo;
    reparto_avisar(&g->rep, NG_A_CORTE, 0);
    poner_alarma(g);
}

/* --- Lo que el 68000 pide a otros --- */

void neogeo_latch_escribir(Neogeo *g, u64 ciclo, u8 v)
{
    reparto_acceso(&g->rep, ciclo);
    g->corte_en = ciclo;
    reparto_avisar(&g->rep, NG_A_LATCH, v);
    reparto_perfecto(&g->rep, PERFECTO, PERFECTO_DURA);
    poner_alarma(g);
}

/* El reloj del uPD4990A: su próximo pulso, también un temporizador */
static void poner_rtc(Neogeo *g, int en_marcha)
{
    u64 unidades;
    const u64 hora = upd4990a_siguiente_as(&g->rtc, NG_AS_68000, &unidades);
    const RepartoReloj *r = &g->rep.reloj[NG_R_RTC];
    if (r->puesto && r->hora == hora) return;
    if (en_marcha) reparto_reloj_cpu(&g->rep, NG_R_RTC, hora);
    else reparto_reloj(&g->rep, NG_R_RTC, hora);
}

void neogeo_reloj_escribir(Neogeo *g, u64 ciclo, int dato, int reloj, int stb)
{
    upd4990a_escribir(&g->rtc, ciclo, dato, reloj, stb);
    reparto_acceso(&g->rep, ciclo);
    const u64 antes = g->rep.limite;
    poner_rtc(g, 1);
    if (g->rep.limite != antes) {
        g->corte_en = ciclo;
        poner_alarma(g);
    }
}

/* --- Lo que pide el reparto --- */

static u32 correr(void *placa, int n, u32 ciclos)
{
    (void)n;
    return neogeo_sonido_correr(placa, ciclos);
}

static void reloj(void *placa, int n, u64 hora)
{
    Neogeo *g = placa;
    switch (n) {
    case NG_R_LINEA:
        reparto_reloj(&g->rep, n, hora + NG_AS_LINEA);
        break;
    case NG_R_VBLANK:
        reparto_reloj(&g->rep, n, hora + NG_AS_CUADRO);
        plan_irq_pedir(g, NG_IRQ_VBLANK, ciclo_de(g, hora));
        break;
    case NG_R_RECARGA:
        reparto_reloj(&g->rep, n, hora + NG_AS_CUADRO);
        if (g->irq2_ctrl & NG_IRQ2_EN_VBLANK) contar_desde(g, hora, 0);
        break;
    case NG_R_POSICION:
        if (g->irq2_ctrl & NG_IRQ2_HABILITA) plan_irq_pedir(g, NG_IRQ_POSICION, ciclo_de(g, hora));
        if (g->irq2_ctrl & NG_IRQ2_REPITE) contar_desde(g, hora, 0);
        break;
    case NG_R_YM:
        neogeo_sonido_reloj(g);
        break;
    case NG_R_RTC:
        /* Solo el pulso que venció: un acceso pudo adelantarlo ya, y el siguiente está mucho más lejos que un ciclo */
        upd4990a_hasta(&g->rtc, ciclo_de(g, hora) + 1u);
        poner_rtc(g, 0);
        break;
    case NG_R_MEZCLA:
        reparto_reloj(&g->rep, n, hora + ENTRE_MEZCLAS);
        neogeo_sonido_mezclar(g);
        break;
    default:
        break;
    }
}

static void linea(void *placa, int n, int estado) { neogeo_sonido_linea(placa, n, estado); }

static void aviso(void *placa, int que, int32_t dato)
{
    Neogeo *g = placa;
    switch (que) {
    case NG_A_LATCH:
        g->latch_z80 = (u8)dato;
        g->latch_pendiente = 1;
        neogeo_sonido_nmi(g);
        break;
    case NG_A_RESPUESTA:
        g->latch_68k = (u8)dato;
        break;
    case NG_A_MODO_YM:
        neogeo_sonido_modo(g, (u8)dato);
        break;
    default:
        break;
    }
}

static const RepartoPlaca REPARTO = { correr, reloj, linea, aviso };

static void tramo(Neogeo *g, u64 hechos)
{
    if (g->corte_en && g->corte_en < hechos) hechos = g->corte_en;
    g->corte_en = 0;
    reparto_tramo(&g->rep, &REPARTO, g, hechos);
    poner_alarma(g);
}

/* El 68000 llegó al final de su parte del tramo, entre dos instrucciones */
static void alarma(Neogeo *g) { tramo(g, g->cyc); }

/* El 68000 de MAME no empieza un acceso que ya no cabe en su parte del tramo: primero corren las demás. `contados`: los ciclos que lleva
 * aquí la cuenta desde que ese acceso empezó */
static void al_dia(Neogeo *g, u32 contados)
{
    while (g->cyc >= g->rep.limite + contados) tramo(g, g->cyc - contados);
}

/* Un acceso de una instrucción dura 4 ciclos */
void neogeo_al_dia(Neogeo *g) { al_dia(g, 4u); }

/* En la entrada a una IRQ, la cuenta va 6 por delante de cuando MAME lee el vector (la misma diferencia en todas, medida) */
void neogeo_al_dia_vector(Neogeo *g) { al_dia(g, 6u); }

/* --- El encendido --- */

/* Lo que hace el reset de la máquina de MAME (neogeo_base_state::machine_reset): el latch a cero, el sonido otra vez y la NMI cerrada */
static void chips_en_reset(Neogeo *g)
{
    g->latch = 0;
    neogeo_sonido_reiniciar(g);
    neogeo_video_reiniciar(g);
}

void neogeo_reiniciar(Neogeo *g)
{
    neogeo_video_hasta(g, g->cyc);
    chips_en_reset(g);
    plan_reiniciar(g);
    plan_perro_tocar(g);        /* en MAME cuenta desde el reset, no desde el primer toque */
    poner_alarma(g);
}

void neogeo_encender(Neogeo *g, const Upd4990aHora *hora)
{
    static const u32 hz[NG_CPUS] = { NG_RELOJ, NG_Z80_HZ };
    memset(g->ram, 0, sizeof g->ram);
    memset(g->pal, 0, sizeof g->pal);
    g->p1 = g->p2 = g->monedas = g->start = g->servicio = g->prueba = 0;
    g->latch = 0;
    g->irq2_ctrl = 0;
    g->contador = 0;
    g->corte_en = 0;
    upd4990a_iniciar(&g->rtc, NG_RELOJ, hora);
    neogeo_video_encender(g);
    plan_encender(g, &neogeo_maquina);
    reparto_encender(&g->rep, NG_CPUS, hz, 60u);
    reparto_reloj(&g->rep, NG_R_LINEA, 0);
    /* El primer vblank de verdad es un cuadro después; la primera recarga cae en el del encendido */
    reparto_reloj(&g->rep, NG_R_VBLANK, NG_AS_CUADRO + 58u * NG_AS_MAESTRO);
    reparto_reloj(&g->rep, NG_R_RECARGA, 1146u * NG_AS_MAESTRO);
    reparto_reloj(&g->rep, NG_R_MEZCLA, ENTRE_MEZCLAS);
    poner_rtc(g, 0);
    neogeo_sonido_encender(g);
    plan_perro_tocar(g);
    plan_irq_pedir(g, NG_IRQ_ENCENDIDO, 1);      /* en el ciclo 0 no la toma: nada se ha soltado «antes» */
    reparto_empezar(&g->rep);
    poner_alarma(g);
}

void neogeo_entradas(Neogeo *g, u8 p1, u8 p2, u8 monedas, u8 start)
{
    g->p1 = p1;
    g->p2 = p2;
    g->monedas = monedas;
    g->start = start;
}

/* Al acabar el cuadro, el vídeo queda al día. La última línea visible se dibuja al empezar el vblank, que el planificador puede cerrar un
 * ciclo antes */
static void fin(Neogeo *g)
{
    const u64 vblank = ((u64)g->cuadros + 1u) * NG_CUADRO_CICLOS;
    neogeo_video_hasta(g, g->cyc > vblank ? g->cyc : vblank);
}

const PlanPlaca plan_placa = {
    .reiniciar = neogeo_reiniciar, .alarma = alarma, .fin = fin, .exacta = 1, .reparto = 1, .volcado = neogeo_oraculo_despues,
};
