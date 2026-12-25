/*
 * La placa de sonido de X-Men (ver xmen_sonido.h). Mapa del Z80, medido en MAME 0.289:
 *   0x0000-0x7FFF  ROM (065-a01.6f)
 *   0x8000-0xBFFF  ROM con banco (16 KB; lo elige 0xF800)
 *   0xC000-0xDFFF  RAM
 *   0xE000-0xE22F  K054539
 *   0xE800-0xE801  YM2151 (espejo en 0xEC00-0xEC01)
 *   0xF000-0xF003  K054321: escribe su respuesta en 0 y lee los latches del 68000 en 2 y 3
 *   0xF800         escritura: banco
 * El orden de los sucesos (mezclas, avisos del 68000 y temporizadores del YM2151) entre instrucciones y accesos es el de
 * cps1_sonido.c. La mezcla es la de MAME: la salida 0 de cada chip va al canal derecho y la 1 al izquierdo, el YM2151 a 0,20,
 * y el K054321 pone el volumen de cada canal.
 */
#include <string.h>

#include "xmen.h"
#include "xmen_oraculo.h"
#include "z80_ops.h"

#define BANCO_TAM       0x4000u
#define BANCOS          (XM_ZROM_TAM / BANCO_TAM)
#define Z80_HZ          8000000u
#define MEZCLAS_HZ      50u
#define BLOQUE_MAX      1024u
/* MAME aplica la escritura del 68000 al empezar su ciclo de bus, 4 ciclos antes del instante que lleva g->cyc (como en CPS1) */
#define ADELANTO        4u

/* --- Muestras de los chips: hasta el instante de cada escritura, inclusive, como MAME --- */

static void ym_muestras(XmenSonido *s, u64 n)
{
    while (s->ym_n < n) {
        int32_t m[2];
        opm_muestra(&s->opm, m);
        const u32 i = (u32)(s->ym_n % XM_FLUJO_ANILLO);
        s->ym_0[i] = (float)((double)m[0] / 32768);
        s->ym_1[i] = (float)((double)m[1] / 32768);
        s->ym_n++;
    }
}

static void pcm_muestras(Xmen *g, u64 n)
{
    XmenSonido *s = &g->son;
    while (s->pcm_n < n) {
        int32_t m[2];
        k539_muestra(&s->k539, g->pcm, XM_PCM_TAM, m);
        const u32 i = (u32)(s->pcm_n % XM_FLUJO_ANILLO);
        s->pcm_0[i] = (float)m[0] / 32768.0f;
        s->pcm_1[i] = (float)m[1] / 32768.0f;
        s->pcm_n++;
    }
}

/* t en ciclos T del Z80 */
static void ym_hasta(XmenSonido *s, u64 t) { ym_muestras(s, t * XM_YM_HZ / Z80_HZ + 1u); }
static void pcm_hasta(Xmen *g, u64 t) { pcm_muestras(g, t * XM_AUD_HZ / Z80_HZ + 1u); }

static int16_t a_16_bits(float v)
{
    v *= 32768.0f;
    return (int16_t)(v >= 32767.0f ? 32767 : v <= -32768.0f ? -32768 : (int)v);
}

/* La mezcla k-ésima: el bloque de salida hasta el instante k / 50 s */
static void mezclar(Xmen *g, u64 k)
{
    XmenSonido *s = &g->son;
    const u64 ultima = k * XM_AUD_HZ / MEZCLAS_HZ;
    ym_muestras(s, k * XM_YM_HZ / MEZCLAS_HZ + 1u);
    pcm_muestras(g, ultima + 1u);
    if (ultima + 1u > s->aud_n) {
        float izq[BLOQUE_MAX], der[BLOQUE_MAX];
        u32 n = (u32)(ultima + 1u - s->aud_n);
        if (n > BLOQUE_MAX) n = BLOQUE_MAX;
        memset(izq, 0, n * sizeof izq[0]);
        memset(der, 0, n * sizeof der[0]);
        /* como MAME: cada ruta lleva su ganancia (la suya por la del altavoz) y el YM2151 se suma antes que el K054539. Con
         * otro orden, el redondeo en float cambia 1 en algunas muestras */
        float gi, gd;
        k321_ganancia(&s->k321, &gi, &gd);
        if (s->mudo) gi = gd = 0.0f;
        lofi_mezclar(&s->rs_ym, s->ym_1, XM_FLUJO_ANILLO - 1u, izq, s->aud_n, 0.20f * gi, n);
        lofi_mezclar(&s->rs_ym, s->ym_0, XM_FLUJO_ANILLO - 1u, der, s->aud_n, 0.20f * gd, n);
        for (u32 i = 0; i < n; i++) {
            const u32 j = (u32)((s->aud_n + i) % XM_FLUJO_ANILLO), d = (u32)((s->aud_n + i) % XM_AUD_ANILLO);
            s->salida[d][0] = a_16_bits(izq[i] + s->pcm_1[j] * gi);
            s->salida[d][1] = a_16_bits(der[i] + s->pcm_0[j] * gd);
        }
        s->aud_n += n;
    }
    s->mezclas = k;
}

size_t xmen_sonido_audio(Xmen *g, int16_t *dst, size_t max)
{
    XmenSonido *s = &g->son;
    if (s->aud_n - s->aud_leidas > XM_AUD_ANILLO) s->aud_leidas = s->aud_n - XM_AUD_ANILLO;    /* se pierde lo viejo */
    size_t n = 0;
    while (n < max && s->aud_leidas < s->aud_n) {
        const u32 d = (u32)(s->aud_leidas % XM_AUD_ANILLO);
        dst[2 * n] = s->salida[d][0];
        dst[2 * n + 1] = s->salida[d][1];
        n++;
        s->aud_leidas++;
    }
    return n;
}

/* --- Sucesos hasta el ciclo T del Z80, en orden --- */

static void sucesos(Xmen *g, u64 t)
{
    XmenSonido *s = &g->son;
    for (;;) {
        const u64 t_mez = (s->mezclas + 1u) * (Z80_HZ / MEZCLAS_HZ);
        const u64 t_ym = opm_temp_siguiente(&s->temp);
        const u64 t_ym_z = t_ym == OPM_NUNCA ? OPM_NUNCA : t_ym * 2u;
        const u64 t_aviso = s->avisos_n ? s->avisos[s->avisos_ini].t : OPM_NUNCA;
        u64 primero = t_aviso < t_ym_z ? t_aviso : t_ym_z;
        if (t_mez <= primero) primero = t_mez;
        if (primero > t) return;
        if (primero == t_mez) {
            mezclar(g, s->mezclas + 1u);
        } else if (primero == t_aviso) {
            const XmAviso *a = &s->avisos[s->avisos_ini];
            if (a->que == XM_AVISO_IRQ) s->z80.irq = 1;
            else if (a->que == XM_AVISO_MUDO) s->mudo = a->dato;
            else k321_principal_escribir(&s->k321, a->que, a->dato);
            s->avisos_ini = (s->avisos_ini + 1u) % XM_AVISOS;
            s->avisos_n--;
        } else {
            if (opm_temp_csm(&s->temp, &s->opm)) ym_hasta(s, t_ym_z);
            opm_temp_vencer(&s->temp, &s->opm, 1u);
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
    if (a < 0xE000u + K539_REGS) {          /* la lectura no genera muestras, como en MAME */
        s->est_k539++;
        return k539_leer(&s->k539, a - 0xE000u, g->pcm, XM_PCM_TAM);
    }
    if (es_ym(a)) {
        s->est_ym++;
        if (!(a & 1u)) return 0xFF;
        ym_hasta(s, t);
        return opm_temp_estado(&s->temp, t / 2u);
    }
    if (a == 0xF002u || a == 0xF003u) {
        s->est_latch++;
        return k321_sonido_leer(&s->k321, a - 0xF000u);
    }
    s->est_sin_dispositivo++;
    return 0;
}

static void ym_escribir(XmenSonido *s, u8 v, u64 t)
{
    ym_hasta(s, t);
    if (s->ym_dir == 0x14) {
        opm_modo(&s->opm, v);
        opm_temp_control(&s->temp, &s->opm, v, t / 2u, s->opm.relojes, 1u);
    } else {
        opm_escribir(&s->opm, s->ym_dir, v);
    }
    opm_temp_ocupar(&s->temp, t / 2u, 1u);
}

void z80_write(Xmen *g, uint16_t a, uint8_t v)
{
    XmenSonido *s = &g->son;
    if (a >= 0xC000u && a < 0xC000u + XM_ZRAM_TAM) {
        if (s->escritas < 2) {              /* para la foto de la RAM a mitad de instrucción */
            s->escrita[s->escritas].dir = (u16)(a - 0xC000u);
            s->escrita[s->escritas++].antes = s->ram[a - 0xC000u];
        }
        s->ram[a - 0xC000u] = v;
        return;
    }
    if (a < 0xE000u) return;                /* ROM */
    const u64 t = instante_de_escritura(s);
    sucesos(g, t);
    if (oraculo_activo) xmen_oraculo_audio(g, a, v, t);
    if (a < 0xE000u + K539_REGS) {
        s->est_k539++;
        pcm_hasta(g, t);
        k539_escribir(&s->k539, a - 0xE000u, v);
        return;
    }
    if (es_ym(a)) {
        s->est_ym++;
        if (a & 1u) ym_escribir(s, v, t);
        else s->ym_dir = v;
        return;
    }
    if (a == 0xF000u) {                     /* la respuesta al 68000 (0x108055) */
        s->est_latch++;
        k321_sonido_escribir(&s->k321, 0, v);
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

/*
 * Lo que queda de la instrucción después de su última escritura en la RAM, para saber cuándo cae cada una (cada escritura es un
 * ciclo M de 3 T, y van seguidas). Normalmente nada; EX (SP),HL acaba con 2 ciclos internos, y LDI, LDIR y compañía escriben en
 * el ciclo 11. Como en CPS1 (placas/cps1/src/cps1_sonido.c) y Snow Bros
 */
#define DE_BLOQUE   0xFFu

static void paso(Xmen *g)
{
    XmenSonido *s = &g->son;
    Z80 *z = &s->z80;
    sucesos(g, s->zreloj);
    s->ins_ini = s->zreloj;
    s->lecturas = s->escrituras = 0;
    s->escritas = 0;
    s->tras_escribir = 0;
    /* La IRQ es de nivel en el núcleo: aquí se baja al aceptarla, como HOLD_LINE de MAME */
    const int acepta = z->irq && z->iff1 && !z->ei && !z->nmi;
    int t = z80_service(g, z);
    if (t) {
        if (acepta) { z->irq = 0; s->est_irq++; }
    } else {
        const u8 b0 = memoria(g, z->pc), b1 = memoria(g, (u16)(z->pc + 1));
        const u8 op = b0 == 0xDD || b0 == 0xFD ? b1 : b0;
        s->tras_escribir = b0 == 0xED && (b1 & 0xE7) == 0xA0 ? DE_BLOQUE : op == 0xE3 ? 2u : 0u;
        anotar_accesos(g);
        t = z80_step(g, z);
        /* EX (SP),HL escribe primero (SP+1) y luego (SP); nucleos/z80 las hace al revés, que solo se nota aquí */
        if (op == 0xE3 && s->escritas == 2) {
            const u16 dir = s->escrita[0].dir;
            const u8 antes = s->escrita[0].antes;
            s->escrita[0].dir = s->escrita[1].dir;
            s->escrita[0].antes = s->escrita[1].antes;
            s->escrita[1].dir = dir;
            s->escrita[1].antes = antes;
        }
    }
    s->ins_ciclos = (u8)t;
    if (s->tras_escribir == DE_BLOQUE) s->tras_escribir = (u8)(t - 14);     /* 2 ciclos, o 7 si repite */
    s->zreloj += (unsigned)t;
}

void xmen_sonido_foto(Xmen *g, u64 ciclo68, u8 *zram)
{
    XmenSonido *s = &g->son;
    xmen_sonido_hasta(g, ciclo68);
    memcpy(zram, s->ram, sizeof s->ram);
    /* MAME escribe al empezar el ciclo M (medido: las 570 000 escrituras de 1500 fotogramas en ese ciclo T). El vblank cae una
     * fracción de attosegundo antes del ciclo T entero siguiente a `corte`, y el Z80 de MAME no ejecuta antes de la foto un
     * ciclo que no termine a tiempo: entra lo escrito antes de `corte`, no lo escrito en él */
    const u64 fin = s->ins_ini + s->ins_ciclos - s->tras_escribir, corte = ciclo68 / 2u;
    for (int i = s->escritas - 1; i >= 0; i--)
        if (fin - 3u * (unsigned)(s->escritas - i) >= corte) zram[s->escrita[i].dir] = s->escrita[i].antes;
}

void xmen_sonido_hasta(Xmen *g, u64 ciclo68)
{
    XmenSonido *s = &g->son;
    while (s->zreloj < ciclo68 / 2u) paso(g);
    sucesos(g, s->zreloj);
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
    s->ym_dir = 0;
    s->mudo = 1;                    /* MAME escribe 0 en 0x108000 al reiniciar */
    opm_temp_iniciar(&s->temp);
    k321_reiniciar(&s->k321);
}

void xmen_sonido_encender(Xmen *g)
{
    XmenSonido *s = &g->son;
    memset(s, 0, sizeof *s);
    opm_iniciar(&s->opm);
    k539_iniciar(&s->k539);
    lofi_iniciar(&s->rs_ym, XM_YM_HZ, XM_AUD_HZ);
    chips_a_cero(s);
}

void xmen_sonido_reiniciar(Xmen *g)
{
    XmenSonido *s = &g->son;
    ym_hasta(s, s->zreloj);
    pcm_hasta(g, s->zreloj);
    opm_reiniciar(&s->opm);
    k539_reiniciar(&s->k539);
    chips_a_cero(s);
}
