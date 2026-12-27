/*
 * La placa de sonido de CPS1 (ver cps1_sonido.h). El orden de los sucesos (latches, temporizadores y mezclas) entre
 * instrucciones y accesos parte de runtime/sound.c de Xalcker/SF2Recomp (mismo titular), que sale igual que MAME.
 */
#include <stdlib.h>
#include <string.h>

#include "cps1_oraculo.h"
#include "cps1_sonido.h"
#include "z80_ops.h"

#define MEZCLAS_HZ 50u              /* MAME mezcla 50 veces por segundo */
#define BLOQUE_MAX (CPS1_AUD_HZ / MEZCLAS_HZ + 1u)
#define MARGEN_VBLANK 256u          /* ciclos del 68000: más que la instrucción más larga del Z80 */
#define CPS1_ESCRITURA_ADELANTO 4u  /* un ciclo de bus del 68000 (ver cps1_sonido_latch) */

int cps1_sonido_crear(Cps1 *g)
{
    if (!g->son) g->son = calloc(1, sizeof *g->son);
    if (!g->son) return -1;
    cps1_sonido_encender(g);    /* sirve aunque la placa no pase por cps1_encender (sf2check corre el 68000 sin encenderla) */
    return 0;
}

void cps1_sonido_destruir(Cps1 *g)
{
    free(g->son);
    g->son = NULL;
}

void cps1_sonido_encender(Cps1 *g)
{
    Cps1Sonido *s = g->son;
    if (!s) return;
    memset(s, 0, sizeof *s);
    z80_reset(&s->z80);
    s->hz68 = g->maquina->chip[0].hz;
    s->corte = OPM_NUNCA;
    opm_iniciar(&s->opm);
    opm_temp_iniciar(&s->temp);
    okim_iniciar(&s->oki);
    s->pin7 = 1;
    lofi_iniciar(&s->rs_ym, CPS1_YM_HZ, CPS1_AUD_HZ);
    lofi_iniciar(&s->rs_oki, CPS1_OKI_RELOJ / 132u, CPS1_AUD_HZ);
}

/* --- Chips: sus muestras se generan hasta el instante de cada acceso --- */

static void ym_muestras(Cps1Sonido *s, u64 n)
{
    while (s->ym_n < n) {
        int32_t m[2];
        opm_muestra(&s->opm, m);
        u32 i = (u32)(s->ym_n % CPS1_FLUJO_ANILLO);
        s->ym_i[i] = (float)((double)m[0] / 32768);
        s->ym_d[i] = (float)((double)m[1] / 32768);
        s->ym_n++;
    }
}

/*
 * En qué muestra de un chip cae el ciclo t del Z80. MAME guarda lo que dura un ciclo en attosegundos enteros, así que sus horas van una
 * pizca por detrás de las exactas: un acceso que cae justo al empezar una muestra es todavía de la anterior (medido en una partida de 10
 * minutos de knights: a 1,4 millonésimas del borde)
 */
static u64 muestra_de(u64 t, u32 hz)
{
    u64 entera = t * hz / CPS1_Z80_HZ, resto = t * hz % CPS1_Z80_HZ;
    double atraso = (double)t * hz * (double)(1000000000000000000ull % CPS1_Z80_HZ) / 1e18;    /* en 1/CPS1_Z80_HZ de muestra */
    return entera && (double)resto < atraso ? entera - 1u : entera;
}

/* La del instante t inclusive, como MAME */
static void ym_hasta(Cps1Sonido *s, u64 t) { ym_muestras(s, muestra_de(t, CPS1_YM_HZ) + 1u); }

static u32 oki_hz(const Cps1Sonido *s) { return CPS1_OKI_RELOJ / (s->pin7 ? 132u : 165u); }

static void oki_muestras(const Cps1 *g, Cps1Sonido *s, u64 n)
{
    while (s->oki_n < n) {
        s->oki_f[s->oki_n % CPS1_FLUJO_ANILLO] = (float)((double)okim_muestra(&s->oki, g->oki) / 2048);
        s->oki_n++;
    }
}

static void oki_hasta(const Cps1 *g, Cps1Sonido *s, u64 t) { oki_muestras(g, s, muestra_de(t, oki_hz(s)) + 1u); }

/* --- Mezcla --- */

static void mezclar(Cps1 *g, u64 k)
{
    Cps1Sonido *s = g->son;
    ym_muestras(s, k * CPS1_YM_HZ / MEZCLAS_HZ + 1u);
    oki_muestras(g, s, k * oki_hz(s) / MEZCLAS_HZ + 1u);
    u64 ultima = k * CPS1_AUD_HZ / MEZCLAS_HZ;
    if (ultima + 1u > s->aud_n) {
        float bloque[BLOQUE_MAX];
        u32 n = (u32)(ultima + 1u - s->aud_n);
        if (n > BLOQUE_MAX) n = BLOQUE_MAX;
        memset(bloque, 0, n * sizeof bloque[0]);
        lofi_mezclar(&s->rs_ym, s->ym_i, CPS1_FLUJO_ANILLO - 1u, bloque, s->aud_n, 0.35f, n);
        lofi_mezclar(&s->rs_ym, s->ym_d, CPS1_FLUJO_ANILLO - 1u, bloque, s->aud_n, 0.35f, n);
        lofi_mezclar(&s->rs_oki, s->oki_f, CPS1_FLUJO_ANILLO - 1u, bloque, s->aud_n, 0.30f, n);
        for (u32 i = 0; i < n; i++) {
            float v = bloque[i] * 32768.0f;
            s->salida[(s->aud_n + i) % CPS1_AUD_ANILLO] =
                (int16_t)(v >= 32767.0f ? 32767 : v <= -32768.0f ? -32768 : (int)v);
        }
        s->aud_n += n;
    }
    s->actualizaciones = k;
}

size_t cps1_sonido_audio(Cps1 *g, int16_t *dst, size_t max)
{
    Cps1Sonido *s = g->son;
    if (!s) return 0;
    if (s->aud_n - s->aud_leidas > CPS1_AUD_ANILLO) s->aud_leidas = s->aud_n - CPS1_AUD_ANILLO;    /* se pierde lo viejo */
    size_t n = 0;
    while (n < max && s->aud_leidas < s->aud_n) {
        int16_t v = s->salida[s->aud_leidas % CPS1_AUD_ANILLO];
        dst[2 * n] = dst[2 * n + 1] = v;
        n++;
        s->aud_leidas++;
    }
    return n;
}

/* --- Sucesos hasta el ciclo t del Z80, en orden: latches, temporizadores del YM2151 y mezclas --- */

static void sucesos(Cps1 *g, u64 t)
{
    Cps1Sonido *s = g->son;
    for (;;) {
        u64 t_mezcla = (s->actualizaciones + 1u) * CPS1_Z80_HZ / MEZCLAS_HZ;
        u64 t_ym = opm_temp_siguiente(&s->temp);
        u64 t_latch = s->cola_n ? s->cola[s->cola_ini].t : OPM_NUNCA;
        u64 primero = t_mezcla < t_ym ? t_mezcla : t_ym;
        if (t_latch < primero) primero = t_latch;
        if (primero > t) return;
        if (primero == t_latch) {
            s->latch[s->cola[s->cola_ini].cual] = s->cola[s->cola_ini].dato;
            s->cola_ini = (s->cola_ini + 1u) % CPS1_LATCH_COLA;
            s->cola_n--;
        } else if (primero == t_ym) {
            if (opm_temp_csm(&s->temp, &s->opm)) ym_hasta(s, t_ym);
            opm_temp_vencer(&s->temp, &s->opm, 1u);
        } else {
            mezclar(g, s->actualizaciones + 1u);
        }
    }
}

/* --- Bus del Z80 (nucleos/z80) --- */

static u64 instante_del_acceso(Cps1Sonido *s)
{
    return s->ins_ini + (s->accesos++ ? s->acceso_n : s->acceso_1);
}

static uint8_t chips_leer(Cps1 *g, u16 a)
{
    Cps1Sonido *s = g->son;
    u64 t = instante_del_acceso(s);
    sucesos(g, t);
    switch (a) {
    case 0xF000: return 0xFF;                   /* con A0 = 0 el YM2151 no tiene lectura */
    case 0xF001:
        s->est_ym++;
        ym_hasta(s, t);
        return opm_temp_estado(&s->temp, t);
    case 0xF002:
        s->est_oki++;
        oki_hasta(g, s, t);
        return okim_leer(&s->oki);
    case 0xF008: s->est_latch++; return s->latch[0];
    case 0xF00A: s->est_latch++; return s->latch[1];
    default: s->est_sin_dispositivo++; return 0;
    }
}

static void chips_escribir(Cps1 *g, u16 a, u8 v)
{
    Cps1Sonido *s = g->son;
    u64 t = instante_del_acceso(s);
    sucesos(g, t);
    if (oraculo_activo) cps1_oraculo_audio(g, a, v, t >= s->corte);
    switch (a) {
    case 0xF000: s->ym_dir = v; break;
    case 0xF001:
        s->est_ym++;
        ym_hasta(s, t);
        if (s->ym_dir == 0x14) {
            opm_modo(&s->opm, v);
            opm_temp_control(&s->temp, &s->opm, v, t, s->opm.relojes, 1u);
        } else {
            opm_escribir(&s->opm, s->ym_dir, v);
        }
        opm_temp_ocupar(&s->temp, t, 1u);
        break;
    case 0xF002:
        s->est_oki++;
        oki_hasta(g, s, t);
        okim_escribir(&s->oki, g->oki, v);
        break;
    case 0xF004: s->banco = v & 1u; break;
    case 0xF006:
        if ((v & 1u) != s->pin7) {              /* cambia la frecuencia del OKI: ninguno de los sets lo baja */
            oki_hasta(g, s, t);
            s->pin7 = v & 1u;
            s->oki_n = muestra_de(t, oki_hz(s)) + 1u;
            lofi_iniciar(&s->rs_oki, oki_hz(s), CPS1_AUD_HZ);
        }
        break;
    default: s->est_sin_dispositivo++; break;
    }
}

/* Lo que hay en una dirección de memoria del Z80, sin efectos */
static u8 memoria(const Cps1 *g, u16 a)
{
    const Cps1Sonido *s = g->son;
    if (a < 0x8000u) return g->zrom[a];
    if (a < 0xC000u) return g->zrom[0x10000u + s->banco * 0x4000u + (a - 0x8000u)];
    if (a >= 0xD000u && a < 0xD800u) return s->zram[a - 0xD000u];
    return 0;
}

uint8_t z80_read(Cps1 *g, uint16_t a)
{
    if (a >= 0xF000u && a < 0xF010u) return chips_leer(g, a);
    if (!(a < 0xC000u || (a >= 0xD000u && a < 0xD800u))) g->son->est_sin_dispositivo++;
    return memoria(g, a);
}

void z80_write(Cps1 *g, uint16_t a, uint8_t v)
{
    if (a >= 0xD000u && a < 0xD800u) {
        Cps1Sonido *s = g->son;
        if (s->ram_escritas < 2) {
            s->ram_escrita[s->ram_escritas].dir = (u16)(a - 0xD000u);
            s->ram_escrita[s->ram_escritas++].antes = s->zram[a - 0xD000u];
        }
        s->zram[a - 0xD000u] = v;
    }
    else if (a >= 0xF000u && a < 0xF010u) chips_escribir(g, a, v);
    else if (a >= 0xC000u) g->son->est_sin_dispositivo++;      /* escribir en la ROM no hace nada */
}

uint8_t z80_in(Cps1 *g, uint16_t puerto) { (void)puerto; g->son->est_sin_dispositivo++; return 0; }

void z80_out(Cps1 *g, uint16_t puerto, uint8_t v) { (void)puerto; (void)v; g->son->est_sin_dispositivo++; }

/* --- Ejecución --- */

/*
 * El ciclo de la instrucción en que el chip ve el acceso: el ciclo M de datos empieza 3 antes del final; una transferencia de
 * 16 bits (LD (nn),HL y parecidas) hace el primero 3 antes que el segundo. Para la foto de la RAM se anota además lo que queda
 * después de la última escritura: EX (SP),HL acaba con 2 ciclos internos, y LDI, LDIR y compañía escriben en el ciclo 11.
 */
#define DE_BLOQUE 0xFFu

static void anotar_accesos(const Cps1 *g, Cps1Sonido *s)
{
    u8 b[4];
    for (int i = 0; i < 4; i++) b[i] = memoria(g, (u16)(s->z80.pc + i));
    Z80Insn ins;
    z80_decode(b, s->z80.pc, &ins);
    u8 op = b[0] == 0xDD || b[0] == 0xFD ? b[1] : b[0];
    int doble = op == 0x22 || op == 0x2A || (b[0] == 0xED && (b[1] & 0xC7) == 0x43);
    s->tras_escribir = b[0] == 0xED && (b[1] & 0xE7) == 0xA0 ? DE_BLOQUE : op == 0xE3 ? 2u : 0u;
    s->acceso_n = (u8)(ins.cycles - 3);
    s->acceso_1 = (u8)(doble ? ins.cycles - 6 : ins.cycles - 3);
}

static void paso(Cps1 *g)
{
    Cps1Sonido *s = g->son;
    sucesos(g, s->zreloj);
    s->z80.irq = (uint8_t)opm_temp_irq(&s->temp);
    s->ins_ini = s->zreloj;
    s->accesos = 0;
    s->ram_escritas = 0;
    s->tras_escribir = 0;
    int t = z80_service(g, &s->z80);
    if (t) {
        if (s->z80.pc == 0x38u) s->est_irq++;
    } else {
        anotar_accesos(g, s);
        t = z80_step(g, &s->z80);
    }
    s->ins_ciclos = (u8)t;
    if (s->tras_escribir == DE_BLOQUE) s->tras_escribir = (u8)(t - 14);     /* 2 ciclos, o 7 si repite */
    s->zreloj += (unsigned)t;
}

static u64 ciclo_z80(const Cps1Sonido *s, u64 ciclo68) { return ciclo68 * CPS1_Z80_HZ / s->hz68; }

static void correr(Cps1 *g, u64 limite)
{
    while (g->son->zreloj < limite) paso(g);
}

void cps1_sonido_hasta(Cps1 *g, u64 ciclo)
{
    if (g->son) correr(g, ciclo_z80(g->son, ciclo));
}

void cps1_sonido_vblank(Cps1 *g)
{
    Cps1Sonido *s = g->son;
    if (!s) return;
    /* Sin llegar al vblank: la instrucción que cruce el instante de la foto tiene que ejecutarse dentro de ella */
    if (g->plan.inicio > MARGEN_VBLANK) cps1_sonido_hasta(g, g->plan.inicio - MARGEN_VBLANK);
}

/*
 * El ciclo del Z80 en que MAME hace la foto. MAME guarda lo que dura un ciclo en attosegundos enteros: a 12 MHz cada ciclo
 * del 68000 pierde 1/3 de attosegundo, y al cabo de unos minutos su instante va unas milésimas de ciclo del Z80 por detrás del
 * exacto. Si el exacto pasa de un ciclo entero por menos que eso, el de MAME todavía está en el anterior (medido en partidas
 * de 10 minutos de sf2hf). A 10 MHz no se pierde nada
 */
static u64 corte_de_mame(const Cps1Sonido *s, u64 ciclo68)
{
    u64 entero = ciclo_z80(s, ciclo68), resto = ciclo68 * CPS1_Z80_HZ % s->hz68;
    double atraso = (double)ciclo68 * (double)(1000000000000000000ull % s->hz68) * CPS1_Z80_HZ / 1e18;     /* 1/hz68 de ciclo */
    return entero && (double)resto < atraso ? entero - 1 : entero;
}

void cps1_sonido_foto(Cps1 *g, u64 ciclo)
{
    Cps1Sonido *s = g->son;
    if (!s) return;
    /* MAME para al Z80 ahí aunque esté a media instrucción: en la foto no van las escrituras que empiezan después, y en el
     * volcado las de los chips son ya del cuadro siguiente. Las de la RAM son ciclos M de 3 ciclos, seguidos */
    s->corte = corte_de_mame(s, ciclo);
    /* El vector se lee unos ciclos del 68000 después. Si entre tanto vence un temporizador del YM2151, MAME parte ahí su turno y
     * lleva el Z80 hasta él antes de la muestra. Medido en partidas de catorce juegos: a 17,998 ciclos lo parte (willow) y a 21,36 ya
     * no (dynwar); 18 es el menor que lo cumple */
    u64 vence = opm_temp_siguiente(&s->temp);
    if (vence > s->corte && vence <= corte_de_mame(s, ciclo + 18u)) s->corte = vence;
    correr(g, s->corte);
    memcpy(s->zram_foto, s->zram, sizeof s->zram_foto);
    for (int i = s->ram_escritas - 1; i >= 0; i--)
        if (s->ins_ini + s->ins_ciclos - s->tras_escribir - 3u * (unsigned)(s->ram_escritas - i) >= s->corte)
            s->zram_foto[s->ram_escrita[i].dir] = s->ram_escrita[i].antes;
    s->corte = OPM_NUNCA;
}

void cps1_sonido_latch(Cps1 *g, int cual, u8 dato)
{
    Cps1Sonido *s = g->son;
    if (!s) return;
    if (s->cola_n == CPS1_LATCH_COLA) {         /* el Z80 va muy por detrás: hasta aplicar la más vieja */
        correr(g, s->cola[s->cola_ini].t);
        sucesos(g, s->cola[s->cola_ini].t);
    }
    u32 i = (s->cola_ini + s->cola_n) % CPS1_LATCH_COLA;
    /* MAME aplica la escritura al empezar su ciclo de bus, 4 ciclos del 68000 antes del instante que lleva g->cyc (medido en
     * ffight, sf2, sf2ce y sfzch). Sin eso, el Z80 que lee el latch en ese mismo instante ve el comando viejo y lo atiende una
     * interrupción del YM2151 más tarde (ffightj, segundo 35) */
    s->cola[i].t = ciclo_z80(s, g->cyc - CPS1_ESCRITURA_ADELANTO);
    s->cola[i].cual = (u8)cual;
    s->cola[i].dato = dato;
    s->cola_n++;
}
