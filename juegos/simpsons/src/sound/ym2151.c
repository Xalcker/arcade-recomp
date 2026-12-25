/*
 * El YM2151 (OPM) de la placa: los puertos que escribe y lee el Z80 y una muestra a la vez. El chip está en nucleos/ym2151: la
 * síntesis en opm.c y los temporizadores en opm_temporizadores.c, los dos con la lógica de ymfm (BSD-3-Clause), la que usa MAME.
 *
 * Una muestra son 64 ciclos del reloj del chip, y aquí el tiempo solo avanza de muestra en muestra: una escritura del Z80 cuenta
 * como hecha en la última generada. Tampoco se modela el chip ocupado tras cada escritura, que MAME sí. Las dos cosas acercarían un
 * poco más la música a la de MAME, pero cambian lo que hay que guardar en el estado (docs/INVENTARIO.md, «Temporizadores del
 * YM2151 en Simpsons»).
 */
#include <string.h>

#include "opm_temporizadores.h"
#include "ym2151.h"

#define CICLOS_MUESTRA 64u

YM2151 g_ym2151;

void ym2151_init(double clock)
{
    (void)clock;   /* la frecuencia de muestreo la fija simpsons.c; aquí no hace falta el reloj del chip */
    memset(&g_ym2151, 0, sizeof g_ym2151);
    opm_iniciar(&g_ym2151.opm);
}

/* En YM2151 los temporizadores van como las muestras que les faltan, que es el formato de los estados ya guardados. El núcleo
 * los lleva como el ciclo en que vencen, contado aquí desde la última muestra generada */
static uint64_t ciclo_de(int faltan) { return faltan > 0 ? (uint64_t)faltan * CICLOS_MUESTRA : OPM_NUNCA; }

static OpmTemp temporizadores(const YM2151 *y)
{
    OpmTemp t = { ciclo_de(y->timer_a), ciclo_de(y->timer_b), 0, y->status };
    return t;
}

static int faltan_desde(uint64_t ahora, uint64_t vence)
{
    return vence == OPM_NUNCA ? 0 : (int)((vence - ahora) / CICLOS_MUESTRA);
}

static void anotar(YM2151 *y, const OpmTemp *t, uint64_t ahora)
{
    y->timer_a = faltan_desde(ahora, t->a);
    y->timer_b = faltan_desde(ahora, t->b);
    y->status = t->estado;
}

void ym2151_write(int port, uint8_t v)
{
    YM2151 *y = &g_ym2151;
    if (!(port & 1)) {
        y->addr = v;
        return;
    }
    if (y->addr == 0x14) {
        OpmTemp t = temporizadores(y);
        opm_modo(&y->opm, v);
        /* +1: la muestra del instante 0, que MAME cuenta y aquí no se genera (como en placas/konami-tmnt2) */
        opm_temp_control(&t, &y->opm, v, 0, y->opm.relojes + 1u, 1);
        anotar(y, &t, 0);
    } else {
        opm_escribir(&y->opm, y->addr, v);
    }
}

uint8_t ym2151_read(void)
{
    return g_ym2151.status;
}

void ym2151_sample(int32_t *outl, int32_t *outr)
{
    YM2151 *y = &g_ym2151;
    int32_t s[2];
    OpmTemp t = temporizadores(y);
    while (opm_temp_siguiente(&t) <= CICLOS_MUESTRA)
        opm_temp_vencer(&t, &y->opm, 1);
    anotar(y, &t, CICLOS_MUESTRA);
    opm_muestra(&y->opm, s);
    *outl = s[0];
    *outr = s[1];
}
