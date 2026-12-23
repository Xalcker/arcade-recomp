/*
 * Sonido de Snow Bros (ver snowbros_sonido.h). Mapa del Z80, medido en MAME 0.289:
 *   0x0000-0x7FFF  ROM (sbros-4.29)
 *   0x8000-0x87FF  RAM
 *   puerto 0x02    YM3812: dirección (escritura) y estado (lectura)
 *   puerto 0x03    YM3812: dato
 *   puerto 0x04    latch: lee lo que dejó el 68000 y escribe lo que el 68000 lee
 * La NMI la pide la escritura del 68000 al latch (la línea baja cuando el Z80 lo lee) y la IRQ (IM 1) es la del YM3812.
 *
 * Tiempo: el del Z80 se cuenta en sus ciclos T (6 MHz); el del 68000 va a 8 MHz, así que 4 ciclos suyos son 3 T.
 */
#include <string.h>

#include "snowbros_oraculo.h"
#include "snowbros_sonido.h"

static void sin_dispositivo(Snowbros *g, u16 a)
{
    g->z_sin_dispositivo++;
    g->z_ult_sin_dispositivo = a;
}

/* --- Bus del Z80 (núcleo común: z80.h) --- */

uint8_t z80_read(Snowbros *g, uint16_t a)
{
    if (a < SB_ZROM_TAM) return g->zrom[a];
    if (a - SB_ZRAM_BASE < SB_ZRAM_TAM) return g->zram[a - SB_ZRAM_BASE];
    sin_dispositivo(g, a);
    return 0;
}

void z80_write(Snowbros *g, uint16_t a, uint8_t v)
{
    if (a - SB_ZRAM_BASE < SB_ZRAM_TAM) g->zram[a - SB_ZRAM_BASE] = v;
    else if (a >= SB_ZROM_TAM) sin_dispositivo(g, a);
}

/* El núcleo marca el ciclo de la E/S que usan las SingleStepTests; MAME 0.289 hace el acceso 2 ciclos T antes (medido: así
 * los 175 000 accesos a puertos de 900 fotogramas caen en el mismo ciclo T que en MAME, y con ello la carga del temporizador) */
void snowbros_z80_instante(Snowbros *g, int t) { g->z_es_t = t - 2; }

/* Los temporizadores que vencieron antes del instante dado (en ciclos T) */
static void temporizadores_hasta(Snowbros *g, u64 t)
{
    while (opl2_temp_siguiente(&g->opl) <= t) opl2_temp_vencer(&g->opl);
}

uint8_t z80_in(Snowbros *g, uint16_t port)
{
    switch (port & 0xFFu) {
    case 0x02:
        temporizadores_hasta(g, g->zt + (u64)g->z_es_t);
        return opl2_temp_estado(&g->opl);
    case 0x04:
        g->latch_pendiente = 0;
        return g->latch_z80;
    default:
        sin_dispositivo(g, port);
        return 0xFF;
    }
}

void z80_out(Snowbros *g, uint16_t port, uint8_t v)
{
    u16 p = port & 0xFFu;
    if (snowbros_oraculo_activo && p >= 2 && p <= 4) snowbros_oraculo_z80(g, p, v);
    switch (p) {
    case 0x02:
        g->opl_dir = v;
        return;
    case 0x03:
        g->opl_reg[g->opl_dir] = v;
        temporizadores_hasta(g, g->zt + (u64)g->z_es_t);
        opl2_temp_escribir(&g->opl, g->opl_dir, v, g->zt + (u64)g->z_es_t);
        return;
    case 0x04:
        g->latch_68k = v;
        return;
    default:
        sin_dispositivo(g, port);
    }
}

/* --- API --- */

void snowbros_sonido_hasta(Snowbros *g, u64 ciclo)
{
    while (g->zt * 4u < ciclo * 3u) {
        temporizadores_hasta(g, g->zt);
        g->z80.irq = (uint8_t)opl2_temp_irq(&g->opl);
        g->z_es_t = 0;
        int t = z80_step(g, &g->z80);
        g->zt += (u64)t;
    }
}

static void chips_en_reset(Snowbros *g)
{
    z80_reset(&g->z80);
    opl2_temp_iniciar(&g->opl, 2);          /* 2 ciclos T del Z80 por ciclo del YM3812 */
    g->opl_dir = 0;
    memset(g->opl_reg, 0, sizeof g->opl_reg);
    g->latch_pendiente = 0;
}

void snowbros_sonido_reiniciar(Snowbros *g)
{
    snowbros_sonido_hasta(g, g->cyc);
    chips_en_reset(g);
}

void snowbros_sonido_encender(Snowbros *g)
{
    memset(g->zram, 0, sizeof g->zram);
    g->zt = 0;
    g->latch_z80 = g->latch_68k = 0;
    g->z_sin_dispositivo = 0;
    g->z_ult_sin_dispositivo = 0;
    chips_en_reset(g);
    /* Los registros que el reset del Z80 deja sin definir, como los enciende MAME 0.289 (el programa los apila antes de
     * escribirlos, y se ven en la RAM del Z80): IX = IY = 0xFFFF, solo la bandera Z y A = 0 */
    g->z80.ix = g->z80.iy = 0xFFFF;
    g->z80.a = 0;
    g->z80.f = 0x40;
}

void snowbros_latch_escribir(Snowbros *g, u8 v)
{
    snowbros_sonido_hasta(g, g->cyc);
    g->latch_z80 = v;
    if (!g->latch_pendiente) g->z80.nmi = 1;    /* la NMI va por flanco: con la línea ya alta no hay otro */
    g->latch_pendiente = 1;
}

u8 snowbros_latch_leer(Snowbros *g)
{
    snowbros_sonido_hasta(g, g->cyc);
    return g->latch_68k;
}
