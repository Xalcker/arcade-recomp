/*
 * Sonido de Neo Geo (ver neogeo_sonido.h), como neogeo.cpp de MAME 0.289. Mapa del Z80:
 *   0x0000-0x7FFF  el principio de la BIOS de sonido (SM1) o, con el latch del cartucho, de su programa (M1)
 *   0x8000-0xBFFF  una ventana de 16 KB del programa; 0xC000, una de 8 KB; 0xE000, de 4 KB; 0xF000, de 2 KB
 *   0xF800-0xFFFF  RAM
 *   puerto 0x00       lee lo que dejó el 68000 (y lo da por leído); escribirlo lo borra
 *   puertos 0x04-0x07 YM2610
 *   puertos 0x08-0x0B leerlos pone el banco de una ventana: la que dice el puerto, al que dice su byte alto
 *   puerto 0x08       escribirlo habilita la NMI, y el 0x18 la cierra
 *   puerto 0x0C       lo que se deja para el 68000
 *
 * El Z80 lo corre el reparto (neogeo_placa.c), por tramos. Su tiempo se cuenta en sus ciclos T (4 MHz); el del YM2610, en los suyos (8 MHz,
 * 2 por cada T). Lo que cambia para otro (la respuesta al 68000, la NMI, el modo y la IRQ del YM2610) se pide al reparto y entra al
 * terminar el tramo, que ahí se corta, como en MAME.
 */
#include <string.h>

#include "neogeo_oraculo.h"
#include "neogeo_placa.h"
#include "neogeo_sonido.h"

static void sin_dispositivo(Neogeo *g, u16 a)
{
    g->z_sin_dispositivo++;
    g->z_ult_sin_dispositivo = a;
}

/* La NMI: pendiente y habilitada (un AND en MAME) */
void neogeo_sonido_nmi(Neogeo *g)
{
    const u8 linea = g->latch_pendiente && g->nmi_abierta;
    if (linea == g->linea_nmi) return;
    g->linea_nmi = linea;
    reparto_linea(&g->rep, NG_L_NMI, linea);
}

/* El byte de la ventana `region` (0: 0xF000, de 2 KB; 3: 0x8000, de 16 KB) */
static u8 del_banco(const Neogeo *g, unsigned region, u32 desde)
{
    const u32 base = 0x10000u + (((u32)g->zbanco[region] << (11 + region)) & 0x3FFFFu);
    const u32 a = base + desde;
    return a < sizeof g->m1 ? g->m1[a] : 0xFF;
}

static u8 leer(Neogeo *g, u16 a)
{
    if (a < 0x8000) return ng_latch(g, NG_LATCH_CARTUCHO) ? g->m1[a] : g->sm1[a];
    if (a >= NG_ZRAM_BASE) return g->zram[a - NG_ZRAM_BASE];
    if (a >= 0xF000) return del_banco(g, 0, a - 0xF000u);
    if (a >= 0xE000) return del_banco(g, 1, a - 0xE000u);
    if (a >= 0xC000) return del_banco(g, 2, a - 0xC000u);
    return del_banco(g, 3, a - 0x8000u);
}

/* --- Bus del Z80 (núcleo común: z80.h) --- */

uint8_t z80_read(Neogeo *g, uint16_t a)
{
    int nuevo;
    const int n = z80_tramos_turno(&g->z, &nuevo);
    if (n < 0) return 0;
    if (nuevo) g->z.paso.leido[n] = leer(g, a);
    return g->z.paso.leido[n];
}

void z80_write(Neogeo *g, uint16_t a, uint8_t v)
{
    int nuevo;
    if (z80_tramos_turno(&g->z, &nuevo) < 0 || !nuevo) return;
    z80_tramos_orden(&g->z, &a, &v);
    if (a >= NG_ZRAM_BASE) g->zram[a - NG_ZRAM_BASE] = v;
    else sin_dispositivo(g, a);
}

/* El núcleo marca el ciclo de la E/S que usan las SingleStepTests; MAME 0.289 hace el acceso 2 ciclos T antes */
void neogeo_z80_instante(Neogeo *g, int t) { g->z_es = t - 2; }

/* El instante del acceso en curso, en ciclos del YM2610 */
static u64 ym_instante(const Neogeo *g) { return g->z.acceso * 2u; }
/* Las muestras que el chip lleva, con las que MAME calcula la fase del temporizador B: su flujo va a un número entero de hercios, 55555,
 * así que se atrasa un poco respecto a una muestra cada 144 ciclos */
static u32 ym_muestras(u64 t) { return (u32)(t * (NG_YM_HZ / YM2610_CICLOS_POR_MUESTRA) / NG_YM_HZ) + 1u; }

/* La siguiente muestra del chip, al anillo que se mezcla */
static void ym_una(Neogeo *g)
{
    int32_t salida[3];
    ym2610_muestra(&g->ym, salida);
    const u32 i = (g->ym.muestras - 1u) % NG_FLUJO_ANILLO;
    g->fm_i[i] = (float)salida[0] / 32768.0f;
    g->fm_d[i] = (float)salida[1] / 32768.0f;
    g->ssg[i] = (float)salida[2] / 32768.0f;
}

/* Genera las muestras que faltan hasta t, con lo que el chip tiene escrito: antes de cada lectura o escritura */
static void ym_al_dia(Neogeo *g, u64 t)
{
    const u32 hasta = ym_muestras(t);
    while ((int32_t)(hasta - g->ym.muestras) > 0) ym_una(g);
}

static u8 puerto_leer(Neogeo *g, u16 port)
{
    const unsigned p = port & 0xFFu;
    if (p == 0x00) {
        g->latch_pendiente = 0;
        neogeo_sonido_nmi(g);
        return g->latch_z80;
    }
    if (p >= 0x04 && p <= 0x07) {
        ym_al_dia(g, ym_instante(g));
        return ym2610_leer(&g->ym, p - 4u, ym_instante(g));
    }
    if ((p & 0x0Cu) == 0x08u) {
        g->zbanco[p & 3u] = (u8)(port >> 8);
        return 0;
    }
    sin_dispositivo(g, port);
    return 0;
}

static void puerto_escribir(Neogeo *g, u16 port, u8 v)
{
    const unsigned p = port & 0xFFu;
    if (oraculo_activo) neogeo_oraculo_z80(g, port, v);
    if (p == 0x00) g->latch_z80 = 0;
    else if (p == 0x05 && g->ym.dir == 0x27) {
        ym_al_dia(g, ym_instante(g));
        ym2610_ocupar(&g->ym, ym_instante(g));
        g->ym_modo_t = ym_instante(g);
        reparto_avisar(&g->rep, NG_A_MODO_YM, v);
    } else if (p >= 0x04 && p <= 0x07) {
        ym_al_dia(g, ym_instante(g));
        ym2610_escribir(&g->ym, p - 4u, v, ym_instante(g));
    } else if (p == 0x08 || p == 0x18) {
        g->nmi_abierta = p == 0x08;
        neogeo_sonido_nmi(g);
    } else if (p == 0x0C) {
        reparto_avisar(&g->rep, NG_A_RESPUESTA, v);
    } else {
        sin_dispositivo(g, port);
    }
}

uint8_t z80_in(Neogeo *g, uint16_t port)
{
    int nuevo;
    const int n = z80_tramos_turno_es(&g->z, g->z_es, &nuevo);
    if (n < 0) return 0;
    if (nuevo) {
        reparto_acceso(&g->rep, g->z.acceso);
        g->z.paso.leido[n] = puerto_leer(g, port);
        if (reparto_cortado(&g->rep)) z80_tramos_cortar(&g->z);
    }
    return g->z.paso.leido[n];
}

void z80_out(Neogeo *g, uint16_t port, uint8_t v)
{
    int nuevo;
    if (z80_tramos_turno_es(&g->z, g->z_es, &nuevo) < 0 || !nuevo) return;
    reparto_acceso(&g->rep, g->z.acceso);
    puerto_escribir(g, port, v);
    if (reparto_cortado(&g->rep)) z80_tramos_cortar(&g->z);
}

/* --- Lo que pide el reparto --- */

u32 neogeo_sonido_correr(Neogeo *g, u32 ciclos)
{
    return z80_tramos_correr(g, &g->z, g->rep.cpu[NG_CPU_Z80].ciclos, ciclos);
}

/* La IRQ y el reloj de los temporizadores del YM2610, tras cambiar algo en ellos */
static void ym_revisar(Neogeo *g)
{
    const u8 irq = (u8)ym2610_irq(&g->ym);
    if (irq != g->ym_irq) {
        g->ym_irq = irq;
        reparto_linea(&g->rep, NG_L_IRQ, irq);
    }
    const u64 t = ym2610_siguiente(&g->ym);
    if (t == YM2610_NUNCA) reparto_sin_reloj(&g->rep, NG_R_YM);
    else {
        const u64 hora = t * NG_AS_YM;
        const RepartoReloj *r = &g->rep.reloj[NG_R_YM];
        if (!r->puesto || r->hora != hora) reparto_reloj(&g->rep, NG_R_YM, hora);
    }
}

void neogeo_sonido_reloj(Neogeo *g)
{
    ym2610_vencer(&g->ym);
    ym_revisar(g);
}

void neogeo_sonido_modo(Neogeo *g, u8 v)
{
    ym2610_modo(&g->ym, v, g->ym_modo_t);
    ym_revisar(g);
}

void neogeo_sonido_linea(Neogeo *g, int linea, int estado)
{
    if (linea == NG_L_NMI) z80_tramos_nmi(&g->z, estado);
    else g->z.irq = (u8)estado;
}

/* --- API --- */

/* La mezcla, con los niveles de las rutas de neogeo.cpp: el SSG a 0,84 en los dos lados, y la FM con el ADPCM a 0,98 en el suyo */
void neogeo_sonido_mezclar(Neogeo *g)
{
    const u64 k = ++g->mezclas;
    const u32 hasta = (u32)(k * NG_FM_HZ / NG_MEZCLAS_HZ) + 1u;
    while ((int32_t)(hasta - g->ym.muestras) > 0) ym_una(g);
    const u64 ultima = k * NG_AUD_HZ / NG_MEZCLAS_HZ;
    float bloque_i[NG_AUD_HZ / NG_MEZCLAS_HZ + 1u], bloque_d[NG_AUD_HZ / NG_MEZCLAS_HZ + 1u];
    const u32 n = (u32)(ultima + 1u - g->aud_n);
    memset(bloque_i, 0, sizeof bloque_i);
    memset(bloque_d, 0, sizeof bloque_d);
    lofi_mezclar(&g->rs_fm, g->ssg, NG_FLUJO_ANILLO - 1u, bloque_i, g->aud_n, 0.84f, n);
    lofi_mezclar(&g->rs_fm, g->ssg, NG_FLUJO_ANILLO - 1u, bloque_d, g->aud_n, 0.84f, n);
    lofi_mezclar(&g->rs_fm, g->fm_i, NG_FLUJO_ANILLO - 1u, bloque_i, g->aud_n, 0.98f, n);
    lofi_mezclar(&g->rs_fm, g->fm_d, NG_FLUJO_ANILLO - 1u, bloque_d, g->aud_n, 0.98f, n);
    for (u32 i = 0; i < n; i++) {
        const float v[2] = { bloque_i[i] * 32768.0f, bloque_d[i] * 32768.0f };
        for (int l = 0; l < 2; l++)
            g->aud[2 * ((g->aud_n + i) % NG_AUD_ANILLO) + l] = (int16_t)(v[l] >= 32767.0f ? 32767 : v[l] <= -32768.0f ? -32768 : (int)v[l]);
    }
    g->aud_n += n;
}

size_t neogeo_sonido_audio(Neogeo *g, int16_t *dst, size_t max)
{
    if (g->aud_n - g->aud_leidas > NG_AUD_ANILLO) g->aud_leidas = g->aud_n - NG_AUD_ANILLO;    /* se pierde lo viejo */
    size_t n = 0;
    while (n < max && g->aud_leidas < g->aud_n) {
        const u64 i = 2 * (g->aud_leidas % NG_AUD_ANILLO);
        dst[2 * n] = g->aud[i];
        dst[2 * n + 1] = g->aud[i + 1];
        n++;
        g->aud_leidas++;
    }
    return n;
}

static void chips_en_reset(Neogeo *g)
{
    ym2610_reiniciar(&g->ym);
    g->latch_pendiente = 0;
    g->nmi_abierta = 0;
    g->linea_nmi = 0;
    g->ym_irq = 0;
    g->z.irq = 0;
    z80_tramos_nmi(&g->z, 0);
}

void neogeo_sonido_reiniciar(Neogeo *g)
{
    z80_tramos_reiniciar(&g->z, g->rep.cpu[NG_CPU_Z80].ciclos);
    chips_en_reset(g);
    reparto_sin_reloj(&g->rep, NG_R_YM);
}

void neogeo_sonido_encender(Neogeo *g)
{
    memset(g->zram, 0, sizeof g->zram);
    g->mezclas = g->aud_n = g->aud_leidas = 0;
    memset(g->fm_i, 0, sizeof g->fm_i);
    memset(g->fm_d, 0, sizeof g->fm_d);
    memset(g->ssg, 0, sizeof g->ssg);
    lofi_iniciar(&g->rs_fm, NG_FM_HZ, NG_AUD_HZ);
    g->latch_z80 = g->latch_68k = 0;
    g->z_sin_dispositivo = 0;
    g->z_ult_sin_dispositivo = 0;
    /* los bancos con los que MAME deja las ventanas */
    g->zbanco[0] = 0x1E;
    g->zbanco[1] = 0x0E;
    g->zbanco[2] = 0x06;
    g->zbanco[3] = 0x02;
    memset(&g->z, 0, sizeof g->z);
    z80_tramos_encender(&g->z);
    /* sin muestras propias de ADPCM-B, el chip lee las de A, como en MAME */
    ym2610_iniciar(&g->ym, g->adpcm_a, g->adpcm_a_tam, g->adpcm_b_tam ? g->adpcm_b : g->adpcm_a,
                   g->adpcm_b_tam ? g->adpcm_b_tam : g->adpcm_a_tam);
    chips_en_reset(g);
}
