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
 *
 * Audio: como en MAME, las muestras del YM3812 (41666 Hz) se generan hasta el instante de cada escritura, inclusive, y se
 * mezclan a 48000 Hz en bloques, 50 veces por segundo, con su remuestreador (nucleos/remuestreo).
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
    if (a - SB_ZRAM_BASE < SB_ZRAM_TAM) {
        if (g->z_escritas < 2) {
            g->z_escrita[g->z_escritas].dir = (u16)(a - SB_ZRAM_BASE);
            g->z_escrita[g->z_escritas++].antes = g->zram[a - SB_ZRAM_BASE];
        }
        g->zram[a - SB_ZRAM_BASE] = v;
    }
    else if (a >= SB_ZROM_TAM) sin_dispositivo(g, a);
}

/* El núcleo marca el ciclo de la E/S que usan las SingleStepTests; MAME 0.289 hace el acceso 2 ciclos T antes (medido: así
 * los 175 000 accesos a puertos de 900 fotogramas caen en el mismo ciclo T que en MAME, y con ello la carga del temporizador) */
void snowbros_z80_instante(Snowbros *g, int t) { g->z_es_t = t - 2; }

/* --- YM3812 --- */

#define MEZCLAS_HZ 50u
#define BLOQUE_MAX 1024u

static void ym_muestras(Snowbros *g, u64 n)
{
    while (g->ym_n < n) {
        g->ym_f[g->ym_n % SB_FLUJO_ANILLO] = (float)((double)opl2_muestra(&g->ym) / 32768);
        g->ym_n++;
    }
}

/* La del instante t (en ciclos T) inclusive, como MAME */
static void ym_hasta(Snowbros *g, u64 t) { ym_muestras(g, plan_muestra(t, SB_YM_HZ, SB_Z80_HZ) + 1u); }

/* Los temporizadores que vencieron antes del instante dado (en ciclos T). El 1, con CSM, pulsa las teclas */
static void temporizadores_hasta(Snowbros *g, u64 t)
{
    u64 cuando;
    while ((cuando = opl2_temp_siguiente(&g->opl)) <= t) {
        if (g->opl.t1 == cuando && (g->ym.reg[0x08] & 0x80)) {
            ym_hasta(g, cuando);
            opl2_csm(&g->ym);
        }
        opl2_temp_vencer(&g->opl);
    }
}

/* La mezcla k-ésima: el bloque de salida hasta el instante k / 50 s */
static void mezclar(Snowbros *g, u64 k)
{
    ym_muestras(g, k * SB_YM_HZ / MEZCLAS_HZ + 1u);
    u64 ultima = k * SB_AUD_HZ / MEZCLAS_HZ;
    if (ultima + 1u > g->aud_n) {
        float bloque[BLOQUE_MAX];
        u32 n = (u32)(ultima + 1u - g->aud_n);
        if (n > BLOQUE_MAX) n = BLOQUE_MAX;
        memset(bloque, 0, n * sizeof bloque[0]);
        lofi_mezclar(&g->rs_ym, g->ym_f, SB_FLUJO_ANILLO - 1u, bloque, g->aud_n, 1.0f, n);
        for (u32 i = 0; i < n; i++) {
            float v = bloque[i] * 32768.0f;
            g->salida[(g->aud_n + i) % SB_AUD_ANILLO] = (int16_t)(v >= 32767.0f ? 32767 : v <= -32768.0f ? -32768 : (int)v);
        }
        g->aud_n += n;
    }
    g->mezclas = k;
}

size_t snowbros_sonido_audio(Snowbros *g, int16_t *dst, size_t max)
{
    if (g->aud_n - g->aud_leidas > SB_AUD_ANILLO) g->aud_leidas = g->aud_n - SB_AUD_ANILLO;    /* se pierde lo viejo */
    size_t n = 0;
    while (n < max && g->aud_leidas < g->aud_n) {
        int16_t v = g->salida[g->aud_leidas % SB_AUD_ANILLO];
        dst[2 * n] = dst[2 * n + 1] = v;
        n++;
        g->aud_leidas++;
    }
    return n;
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
    if (oraculo_activo && p >= 2 && p <= 4) snowbros_oraculo_z80(g, p, v, g->zt + (u64)g->z_es_t);
    switch (p) {
    case 0x02:
        g->opl_dir = v;
        return;
    case 0x03:
        g->opl_reg[g->opl_dir] = v;
        temporizadores_hasta(g, g->zt + (u64)g->z_es_t);
        opl2_temp_escribir(&g->opl, g->opl_dir, v, g->zt + (u64)g->z_es_t);
        ym_hasta(g, g->zt + (u64)g->z_es_t);
        opl2_escribir(&g->ym, g->opl_dir, v);
        return;
    case 0x04:
        g->latch_68k = v;
        return;
    default:
        sin_dispositivo(g, port);
    }
}

/* --- API --- */

/*
 * Lo que queda de la instrucción después de su última escritura en la RAM, para saber cuándo cae cada una (cada escritura es
 * un ciclo M de 3 T, y van seguidas). Normalmente nada; EX (SP),HL acaba con 2 ciclos internos, y LDI, LDIR y compañía
 * escriben en el ciclo 11. Como en CPS1 (placas/cps1/src/cps1_sonido.c)
 */
#define DE_BLOQUE 0xFFu
#define T_ESCRITURA 1u          /* el dato cae un T después de empezar su ciclo M (medido contra la RAM de MAME) */

static void paso(Snowbros *g)
{
    g->z_ins_ini = g->zt;
    g->z_escritas = 0;
    g->z_tras_escribir = 0;
    g->z_es_t = 0;
    int t = z80_service(g, &g->z80);
    if (!t) {
        u8 b0 = z80_read(g, g->z80.pc), b1 = z80_read(g, (u16)(g->z80.pc + 1));
        u8 op = b0 == 0xDD || b0 == 0xFD ? b1 : b0;
        g->z_tras_escribir = b0 == 0xED && (b1 & 0xE7) == 0xA0 ? DE_BLOQUE : op == 0xE3 ? 2u : 0u;
        t = z80_step(g, &g->z80);
        /* EX (SP),HL escribe primero (SP+1) y luego (SP); nucleos/z80 las hace al revés, que solo se nota aquí */
        if (op == 0xE3 && g->z_escritas == 2) {
            u16 dir = g->z_escrita[0].dir;
            u8 antes = g->z_escrita[0].antes;
            g->z_escrita[0].dir = g->z_escrita[1].dir;
            g->z_escrita[0].antes = g->z_escrita[1].antes;
            g->z_escrita[1].dir = dir;
            g->z_escrita[1].antes = antes;
        }
    }
    g->z_ins_ciclos = (u8)t;
    if (g->z_tras_escribir == DE_BLOQUE) g->z_tras_escribir = (u8)(t - 14);     /* 2 ciclos, o 7 si repite */
    g->zt += (u64)t;
}

void snowbros_sonido_hasta(Snowbros *g, u64 ciclo)
{
    while (g->zt * 4u < ciclo * 3u) {
        temporizadores_hasta(g, g->zt);
        while ((g->mezclas + 1u) * SB_Z80_HZ / MEZCLAS_HZ <= g->zt) mezclar(g, g->mezclas + 1u);
        g->z80.irq = (uint8_t)opl2_temp_irq(&g->opl);
        paso(g);
    }
}

void snowbros_sonido_foto(Snowbros *g, u64 corte, u8 *zram)
{
    snowbros_sonido_hasta(g, (corte * 4u + 2u) / 3u);       /* el primer ciclo del 68000 que alcanza el corte */
    memcpy(zram, g->zram, sizeof g->zram);
    u64 fin = g->z_ins_ini + g->z_ins_ciclos - g->z_tras_escribir;
    for (int i = g->z_escritas - 1; i >= 0; i--)
        if (fin - 3u * (unsigned)(g->z_escritas - i) + T_ESCRITURA >= corte)
            zram[g->z_escrita[i].dir] = g->z_escrita[i].antes;
}

static void chips_en_reset(Snowbros *g)
{
    z80_reset(&g->z80);
    opl2_temp_iniciar(&g->opl, 2);          /* 2 ciclos T del Z80 por ciclo del YM3812 */
    opl2_reiniciar(&g->ym);
    g->opl_dir = 0;
    memset(g->opl_reg, 0, sizeof g->opl_reg);
    g->latch_pendiente = 0;
}

void snowbros_sonido_reiniciar(Snowbros *g)
{
    snowbros_sonido_hasta(g, g->cyc);
    ym_hasta(g, g->zt);
    chips_en_reset(g);
}

void snowbros_sonido_encender(Snowbros *g)
{
    memset(g->zram, 0, sizeof g->zram);
    g->zt = 0;
    g->latch_z80 = g->latch_68k = 0;
    g->z_sin_dispositivo = 0;
    g->z_ult_sin_dispositivo = 0;
    opl2_iniciar(&g->ym);
    memset(g->ym_f, 0, sizeof g->ym_f);
    memset(g->salida, 0, sizeof g->salida);
    g->ym_n = g->aud_n = g->aud_leidas = g->mezclas = 0;
    lofi_iniciar(&g->rs_ym, SB_YM_HZ, SB_AUD_HZ);
    chips_en_reset(g);
    /* Los registros que el reset del Z80 deja sin definir, como los enciende MAME 0.289 (el programa los apila antes de
     * escribirlos, y se ven en la RAM del Z80): IX = IY = 0xFFFF, solo la bandera Z y A = 0 */
    g->z80.ix = g->z80.iy = 0xFFFF;
    g->z80.a = 0;
    g->z80.f = 0x40;
}

void snowbros_latch_escribir(Snowbros *g, u8 v)
{
    /* MAME aplica la escritura al empezar su ciclo de bus, 4 ciclos del 68000 antes del instante que lleva g->cyc (como en
     * CPS1), y hasta ahí corre el Z80 los ciclos T enteros que caben: la instrucción que empezaría en el ciclo T en que cae
     * la escritura ya ve la NMI. Con cualquiera de las dos cosas de menos, alguna NMI se atiende una instrucción tarde */
    u64 t = (g->cyc - 4u) * 3u / 4u;
    snowbros_sonido_hasta(g, t * 4u / 3u);
    g->latch_z80 = v;
    if (!g->latch_pendiente) g->z80.nmi = 1;    /* la NMI va por flanco: con la línea ya alta no hay otro */
    g->latch_pendiente = 1;
}

u8 snowbros_latch_leer(Snowbros *g)
{
    snowbros_sonido_hasta(g, g->cyc);
    return g->latch_68k;
}
