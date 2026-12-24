/*
 * La placa de sonido de X-Men (ver xmen_sonido.h). Mapa del Z80, medido en MAME 0.289:
 *   0x0000-0x7FFF  ROM (065-a01.6f)
 *   0x8000-0xBFFF  ROM con banco (16 KB; lo elige 0xF800)
 *   0xC000-0xDFFF  RAM
 *   0xE000-0xE22F  K054539
 *   0xE800-0xE801  YM2151 (espejo en 0xEC00-0xEC01)
 *   0xF000         escritura: latch hacia el 68000
 *   0xF002-0xF003  lectura: los dos latches del 68000
 *   0xF800         escritura: banco
 * El orden de los sucesos (latches, IRQ y temporizadores del YM2151) entre instrucciones y accesos es el de cps1_sonido.c.
 */
#include <string.h>

#include "xmen.h"
#include "xmen_oraculo.h"
#include "z80_ops.h"

#define BANCO_TAM       0x4000u
#define BANCOS          (XM_ZROM_TAM / BANCO_TAM)
/* MAME aplica la escritura del 68000 al empezar su ciclo de bus, 4 ciclos antes del instante que lleva g->cyc (como en CPS1) */
#define ADELANTO        4u

/* --- Audio del YM2151: sus muestras se generan hasta el instante de cada acceso, inclusive, como MAME --- */

static void ym_muestras(XmenSonido *s, u64 n)
{
    while (s->ym_n < n) {
        int32_t m[2];
        opm_muestra(&s->opm, m);
        const u32 i = (u32)(s->ym_n % XM_YM_ANILLO);
        s->ym_i[i] = (float)((double)m[0] / 32768);
        s->ym_d[i] = (float)((double)m[1] / 32768);
        s->ym_n++;
    }
}

/* t en ciclos T del Z80; una muestra cada 64 ciclos del YM2151, que son 128 T */
static void ym_hasta(XmenSonido *s, u64 t) { ym_muestras(s, t / 128u + 1u); }

/* --- Sucesos hasta el ciclo T del Z80, en orden --- */

static void sucesos(Xmen *g, u64 t)
{
    XmenSonido *s = &g->son;
    for (;;) {
        const u64 t_ym = opm_temp_siguiente(&s->temp);
        const u64 t_ym_z = t_ym == OPM_NUNCA ? OPM_NUNCA : t_ym * 2u;
        const u64 t_aviso = s->avisos_n ? s->avisos[s->avisos_ini].t : OPM_NUNCA;
        const u64 primero = t_aviso < t_ym_z ? t_aviso : t_ym_z;
        if (primero > t) return;
        if (primero == t_aviso) {
            const XmAviso *a = &s->avisos[s->avisos_ini];
            if (a->que == XM_AVISO_IRQ) s->z80.irq = 1;
            else s->latch[a->que] = a->dato;
            s->avisos_ini = (s->avisos_ini + 1u) % XM_AVISOS;
            s->avisos_n--;
        } else {
            if (opm_temp_csm(&s->temp, &s->opm)) ym_hasta(s, t_ym_z);
            opm_temp_vencer(&s->temp, &s->opm);
        }
    }
}

/* --- Bus del Z80 (nucleos/z80) --- */

/* Lo que hay en una dirección de memoria, sin efectos */
static u8 memoria(const Xmen *g, u16 a)
{
    const XmenSonido *s = &g->son;
    if (a < 0x8000u) return g->zrom[a];
    if (a < 0xC000u) return g->zrom[s->banco * BANCO_TAM + (a - 0x8000u)];
    if (a < 0xC000u + XM_ZRAM_TAM) return s->ram[a - 0xC000u];
    return 0;
}

static u64 instante_de_lectura(XmenSonido *s) { return s->ins_ini + (s->lecturas++ ? s->lee_2 : s->lee_1); }
static u64 instante_de_escritura(XmenSonido *s) { return s->ins_ini + (s->escrituras++ ? s->escribe_2 : s->escribe_1); }

static int es_ym(u16 a) { return (a & ~0x0401u) == 0xE800u; }

uint8_t z80_read(Xmen *g, uint16_t a)
{
    XmenSonido *s = &g->son;
    if (a < 0xE000u) return memoria(g, a);
    const u64 t = instante_de_lectura(s);
    sucesos(g, t);
    if (a < 0xE000u + XM_K539_REGS) {
        s->est_k539++;
        return s->k539[a - 0xE000u];
    }
    if (es_ym(a)) {
        s->est_ym++;
        if (!(a & 1u)) return 0xFF;
        ym_hasta(s, t);
        return opm_temp_estado(&s->temp, t / 2u);
    }
    if (a == 0xF002u || a == 0xF003u) {
        s->est_latch++;
        return s->latch[a - 0xF002u];
    }
    s->est_sin_dispositivo++;
    return 0;
}

static void ym_escribir(XmenSonido *s, u8 v, u64 t)
{
    ym_hasta(s, t);
    if (s->ym_dir == 0x14) {
        opm_modo(&s->opm, v);
        opm_temp_control(&s->temp, &s->opm, v, t / 2u);
    } else {
        opm_escribir(&s->opm, s->ym_dir, v);
    }
    opm_temp_ocupar(&s->temp, t / 2u);
}

void z80_write(Xmen *g, uint16_t a, uint8_t v)
{
    XmenSonido *s = &g->son;
    if (a >= 0xC000u && a < 0xC000u + XM_ZRAM_TAM) { s->ram[a - 0xC000u] = v; return; }
    if (a < 0xE000u) return;                /* ROM */
    const u64 t = instante_de_escritura(s);
    sucesos(g, t);
    if (xmen_oraculo_activo) xmen_oraculo_audio(g, a, v, t);
    if (a < 0xE000u + XM_K539_REGS) {
        s->est_k539++;
        s->k539[a - 0xE000u] = v;
        return;
    }
    if (es_ym(a)) {
        s->est_ym++;
        if (a & 1u) ym_escribir(s, v, t);
        else s->ym_dir = v;
        return;
    }
    if (a == 0xF000u) {                     /* latch hacia el 68000 (0x108055) */
        s->est_latch++;
        g->latch_68k = v;
        return;
    }
    if (a == 0xF800u) { s->banco = (u8)(v % BANCOS); return; }
    s->est_sin_dispositivo++;
}

uint8_t z80_in(Xmen *g, uint16_t puerto) { (void)puerto; g->son.est_sin_dispositivo++; return 0; }

void z80_out(Xmen *g, uint16_t puerto, uint8_t v) { (void)puerto; (void)v; g->son.est_sin_dispositivo++; }

/* --- Ejecución --- */

/* El ciclo de la instrucción en que el chip ve cada acceso (MAME). En general el ciclo M de datos empieza 3 antes del final; una
 * transferencia de 16 bits (LD (nn),HL y parecidas) hace el primero 3 antes que el segundo. En BIT b,(HL) la lectura son 4 T
 * (se vio en el sondeo de estado del YM2151: con 3, el Z80 adelantaba a MAME 22 T, una vuelta del bucle). En las que leen,
 * cambian y escriben (INC (HL), RES n,(HL)...) la lectura va 4 T antes que la escritura */
static void anotar_accesos(Xmen *g)
{
    XmenSonido *s = &g->son;
    u8 b[4];
    for (int i = 0; i < 4; i++) b[i] = memoria(g, (u16)(s->z80.pc + i));
    Z80Insn ins;
    z80_decode(b, s->z80.pc, &ins);
    const int prefijo = b[0] == 0xDD || b[0] == 0xFD;
    const u8 op = prefijo ? b[1] : b[0];
    const u8 cb = prefijo && b[1] == 0xCB ? b[3] : b[0] == 0xCB ? b[1] : 0;
    const int es_cb = b[0] == 0xCB || (prefijo && b[1] == 0xCB);
    const int es_bit = es_cb && (cb >> 6) == 1;
    const int cambia = (es_cb && !es_bit) || op == 0x34 || op == 0x35;     /* lee, cambia y escribe */
    const int doble = op == 0x22 || op == 0x2A || (b[0] == 0xED && (b[1] & 0xC7) == 0x43);
    const u8 ultimo = (u8)(ins.cycles - 3);
    s->lee_2 = s->escribe_2 = ultimo;
    s->lee_1 = s->escribe_1 = (u8)(doble ? ins.cycles - 6 : ultimo);
    if (es_bit) s->lee_1 = (u8)(ins.cycles - 4);
    if (cambia) s->lee_1 = (u8)(ins.cycles - 7);
}

static void paso(Xmen *g)
{
    XmenSonido *s = &g->son;
    Z80 *z = &s->z80;
    sucesos(g, s->zreloj);
    s->ins_ini = s->zreloj;
    s->lecturas = s->escrituras = 0;
    /* La IRQ es de nivel en el núcleo: aquí se baja al aceptarla, como HOLD_LINE de MAME */
    const int acepta = z->irq && z->iff1 && !z->ei && !z->nmi;
    int t = z80_service(g, z);
    if (t) {
        if (acepta) { z->irq = 0; s->est_irq++; }
    } else {
        anotar_accesos(g);
        t = z80_step(g, z);
    }
    s->zreloj += (unsigned)t;
}

void xmen_sonido_hasta(Xmen *g, u64 ciclo68)
{
    XmenSonido *s = &g->son;
    while (s->zreloj < ciclo68 / 2u) paso(g);
    sucesos(g, s->zreloj);
    ym_hasta(s, s->zreloj);             /* que el audio no se quede atrás */
}

void xmen_sonido_aviso(Xmen *g, int que, uint8_t dato)
{
    XmenSonido *s = &g->son;
    if (s->avisos_n == XM_AVISOS) {         /* el Z80 va muy por detrás: hasta aplicar el más viejo */
        const u64 t = s->avisos[s->avisos_ini].t;
        while (s->zreloj < t) paso(g);
        sucesos(g, t);
    }
    const u32 i = (s->avisos_ini + s->avisos_n) % XM_AVISOS;
    s->avisos[i].t = (g->cyc > ADELANTO ? g->cyc - ADELANTO : 0) / 2u;
    s->avisos[i].que = (u8)que;
    s->avisos[i].dato = dato;
    s->avisos_n++;
}

static void chips_a_cero(XmenSonido *s)
{
    z80_reset(&s->z80);
    s->banco = 0;
    s->avisos_ini = s->avisos_n = 0;
    s->latch[0] = s->latch[1] = 0;
    s->ym_dir = 0;
    opm_temp_iniciar(&s->temp);
    memset(s->k539, 0, sizeof s->k539);
}

void xmen_sonido_encender(Xmen *g)
{
    XmenSonido *s = &g->son;
    memset(s, 0, sizeof *s);
    opm_iniciar(&s->opm);
    chips_a_cero(s);
}

void xmen_sonido_reiniciar(Xmen *g)
{
    XmenSonido *s = &g->son;
    ym_hasta(s, s->zreloj);
    opm_reiniciar(&s->opm);
    chips_a_cero(s);
}
