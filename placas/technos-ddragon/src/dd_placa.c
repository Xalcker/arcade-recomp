/*
 * Control de la placa technos-ddragon (ver dd_placa.h).
 */
#include <string.h>

#include "dd_load.h"
#include "dd_oraculo.h"
#include "dd_placa.h"
#include "dd_video.h"

/* En attosegundos. MAME mezcla el sonido 50 veces por segundo, y ahí también corta el tramo */
#define UNA_LINEA ((u64)(REPARTO_SEGUNDO / DD_PIXEL_HZ) * DD_PIXELES)
#define ENTRE_MEZCLAS (REPARTO_SEGUNDO / 50u)

/* --- Las líneas de la pantalla --- */

/* El circuito cuenta las líneas de 0x08 a 0xFF y de 0xE8 a 0xFF. Pide la FIRQ cada vez que sube el bit 3 de esa cuenta, y la NMI al llegar por
 * primera vez a 0xF8, donde empieza el vblank */
static int pide_firq(int linea) { return linea < 248 ? linea % 16 == 0 && linea : linea == 264; }

static void empieza_una_linea(Dd *g, u64 hora)
{
    const int linea = g->linea;
    if (g->fijo.video && linea && linea <= DD_ALTO) dd_video_linea(g, linea - 1);
    if (linea == DD_VBLANK) {
        if (g->fijo.video) dd_video_terminar(g);
        g->fin_vblank = hora + (DD_LINEAS - DD_VBLANK) * UNA_LINEA;
        reparto_linea(&g->rep, DD_L_NMI, 1);
    }
    if (pide_firq(linea)) reparto_linea(&g->rep, DD_L_FIRQ, 1);
    g->linea = (u16)((linea + 1) % DD_LINEAS);
    reparto_reloj(&g->rep, DD_R_LINEA, hora + UNA_LINEA);
}

/* --- Lo que pide el reparto --- */

static u32 correr(void *placa, int n, u32 ciclos)
{
    return n == DD_SEGUNDA ? dd_segunda_correr(placa, ciclos) : dd_sonido_correr(placa, ciclos);
}

static void reloj(void *placa, int n, u64 hora)
{
    Dd *g = placa;
    switch (n) {
    case DD_R_LINEA:
        empieza_una_linea(g, hora);
        break;
    case DD_R_MEZCLA:
        reparto_reloj(&g->rep, n, hora + ENTRE_MEZCLAS);
        dd_audio_mezclar(g, hora);
        break;
    case DD_R_YM:
        dd_ym_vence(g, hora);
        break;
    default:
        dd_sonido_reloj(g, n, hora);
    }
}

static void detener(Dd *g, int razon, int estado)
{
    if (estado) reparto_parar(&g->rep, DD_SEGUNDA, razon);
    else reparto_soltar(&g->rep, DD_SEGUNDA, razon);
}

static void linea(void *placa, int n, int estado)
{
    Dd *g = placa;
    switch (n) {
    case DD_L_NMI:
        m6809_linea_nmi(&g->cpu, estado);
        break;
    case DD_L_FIRQ: case DD_L_IRQ:
        if (estado) plan_irq_pedir(g, n == DD_L_FIRQ ? M9_LA_FIRQ : M9_LA_IRQ, g->cyc);
        else plan_irq_soltar(g, n == DD_L_FIRQ ? M9_LA_FIRQ : M9_LA_IRQ);
        break;
    case DD_L_SEGUNDA_RESET:            /* se reinicia al soltarla */
        if (!estado && reparto_parada(&g->rep, DD_SEGUNDA, DD_EN_RESET)) dd_segunda_reiniciar(g);
        detener(g, DD_EN_RESET, estado);
        break;
    case DD_L_SEGUNDA_HALT:
        detener(g, DD_EN_HALT, estado);
        break;
    case DD_L_SEGUNDA_AVISO:
        dd_segunda_linea(g, estado);
        break;
    default:
        dd_sonido_linea(g, n, estado);
    }
}

static void aviso(void *placa, int que, int32_t dato) { dd_audio_aviso(placa, que, dato); }

static const RepartoPlaca REPARTO = { correr, reloj, linea, aviso };

/* g->cyc es la hora a la que termina el acceso en curso: el primero que ya no cabe en el tramo es el de después del límite */
void dd_poner_alarma(Dd *g) { plan_alarma(g, g->rep.limite + 1u); }

/* La principal llegó al final de su parte del tramo */
static void alarma(Dd *g)
{
    reparto_tramo(&g->rep, &REPARTO, g, m6809_se_para_en(&g->cpu, g->rep.limite));
    dd_poner_alarma(g);
}

/* --- El encendido --- */

void dd_encender(Dd *g)
{
    static const u32 hz[DD_CPUS] = { DD_RELOJ, DD_SEGUNDA_HZ, DD_DEL_SONIDO_HZ };
    u32 *const trace = g->trace;
    const u8 dsw[2] = { g->dsw[0], g->dsw[1] };
    const Planificador plan = g->plan;          /* de aquí, plan_encender conserva lo que es de quien usa la placa */
    memset(g, 0, offsetof(Dd, fijo));
    g->trace = trace;
    g->dsw[0] = dsw[0];
    g->dsw[1] = dsw[1];
    g->plan = plan;

    plan_encender(g, &dd_maquina);
    reparto_encender(&g->rep, DD_CPUS, hz, 60000u);
    /* Se enciende al empezar el vblank */
    g->fin_vblank = (DD_LINEAS - DD_VBLANK) * UNA_LINEA;
    reparto_reloj(&g->rep, DD_R_LINEA, g->fin_vblank);
    reparto_reloj(&g->rep, DD_R_MEZCLA, ENTRE_MEZCLAS);
    dd_segunda_encender(g);
    dd_audio_encender(g);
    dd_sonido_encender(g);
    reparto_empezar(&g->rep);
    dd_poner_alarma(g);
}

void dd_reiniciar(Dd *g)
{
    g->scroll_x9 = g->scroll_y9 = 0;
    detener(g, DD_EN_RESET | DD_EN_HALT, 0);
    dd_segunda_encender(g);
    dd_audio_reiniciar(g);
    dd_sonido_reiniciar(g);
    plan_reiniciar(g);
    dd_poner_alarma(g);
}

const PlanPlaca plan_placa = {
    .reiniciar = dd_reiniciar, .alarma = alarma, .exacta = 1, .reparto = 1, .volcado = dd_oraculo_despues,
};
