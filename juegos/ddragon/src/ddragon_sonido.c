/*
 * El sonido de Double Dragon: lo que ve su CPU (ddragon_sonido_cpu.c), los chips y la mezcla. El mapa:
 *
 *   0x0000-0x0FFF   RAM
 *   0x1000          lo que deja la principal. Leerlo suelta la IRQ
 *   0x1800          qué MSM5205 están parados (bits 0 y 1)
 *   0x2800-0x2801   YM2151, que pide la FIRQ con sus temporizadores
 *   0x3800-0x3807   los dos MSM5205: empezar, hasta dónde, desde dónde y parar. El bit 0 dice cuál
 *   0x8000-0xFFFF   ROM
 *
 * Cada MSM5205 recorre su ROM solo, un nibble por muestra, a 7812,5 Hz: el circuito que se la lee está aquí (toma_muestra).
 *
 * El altavoz es mono. La mezcla es la de MAME: los dos canales del YM2151 a 0,35 y los MSM5205 a 1,0, con su remuestreador (nucleos/remuestreo),
 * 50 veces por segundo.
 */
#include <string.h>

#include "dd_estado.h"
#include "dd_oraculo.h"
#include "ddragon_sonido.h"

/* Los relojes y los avisos que agrega a los de la placa */
enum { L_IRQ = DD_L_JUEGO, L_FIRQ };
enum { R_YM = DD_R_JUEGO, R_VCK, R_TOMA };
enum { A_MODO = DD_A_JUEGO };

/* En attosegundos: un ciclo de cada chip, medio VCK, y de una mezcla a la siguiente */
#define YM_CICLO  (REPARTO_SEGUNDO / 3579545u)
#define MSM_CICLO (REPARTO_SEGUNDO / 375000u)
#define MEDIO_VCK (MSM_CICLO * (MSM5205_S48 / 2))
#define MEZCLAS_HZ 50u
#define ENTRE_MEZCLAS (REPARTO_SEGUNDO / MEZCLAS_HZ)

/* --- Las muestras de cada chip, hasta la hora de cada acceso, contando la que cae en ella, como MAME ---
 * Una hora en attosegundos da la vuelta a los 18 segundos: se cuenta desde la última mezcla */

static u64 muestras_en(const DdSonido *s, u64 hora, u32 hz)
{
    const u64 x = s->mezclas % MEZCLAS_HZ * ENTRE_MEZCLAS + (hora - s->origen);
    return s->mezclas / MEZCLAS_HZ * hz + (x / 1000000000u * hz + x % 1000000000u * hz / 1000000000u) / 1000000000u + 1u;
}

static void ym_hasta(DdSonido *s, u64 hora)
{
    for (const u64 n = muestras_en(s, hora, DD_YM_HZ); s->ym_n < n; s->ym_n++) {
        int32_t m[2];
        opm_muestra(&s->opm, m);
        for (int c = 0; c < 2; c++) s->ym_flujo[c][s->ym_n % DD_YM_FLUJO] = (float)m[c] / 32768.0f;
    }
}

static void voces_hasta(DdSonido *s, u64 hora)
{
    const u64 n = muestras_en(s, hora, DD_MSM_HZ);
    float v[2];
    for (int i = 0; i < 2; i++) v[i] = (float)msm5205_salida(&s->voz[i].chip) / MSM5205_ESCALA;
    for (; s->voz_n < n; s->voz_n++)
        for (int i = 0; i < 2; i++) s->voz_flujo[i][s->voz_n % DD_MSM_FLUJO] = v[i];
}

/* --- El YM2151 --- */

/* La línea FIRQ y el reloj, tras cambiar algo de sus temporizadores */
static void ym_al_dia(Dd *g)
{
    DdSonido *s = &g->son;
    const u8 pide = (u8)opm_temp_irq(&s->temp);
    const u64 vence = opm_temp_siguiente(&s->temp);
    if (pide != s->ym_pide) reparto_linea(&g->rep, L_FIRQ, pide);
    s->ym_pide = pide;
    if (vence == OPM_NUNCA) reparto_sin_reloj(&g->rep, R_YM);
    else reparto_reloj(&g->rep, R_YM, s->origen + vence);
}

/* El registro de los temporizadores no se escribe en el acto: MAME corta antes el tramo y pone a todas las CPU a esa hora */
static void ym_modo(Dd *g, u8 v)
{
    DdSonido *s = &g->son;
    opm_modo(&s->opm, v);
    opm_temp_control(&s->temp, &s->opm, v, g->rep.ahora - s->origen, s->opm.relojes, YM_CICLO);
    ym_al_dia(g);
}

static void ym_vence(Dd *g, u64 hora)
{
    DdSonido *s = &g->son;
    if (opm_temp_csm(&s->temp, &s->opm)) ym_hasta(s, hora);
    opm_temp_vencer(&s->temp, &s->opm, YM_CICLO);
    ym_al_dia(g);
}

static void ym_escribir(Dd *g, u16 a, u8 v)
{
    DdSonido *s = &g->son;
    ym_hasta(s, g->rep.ahora);
    if (!(a & 1)) {
        s->ym_dir = v;
        return;
    }
    if (s->ym_dir == 0x14) {
        reparto_avisar(&g->rep, A_MODO, v);
        ddragon_sonido_cortar(g);
    } else opm_escribir(&s->opm, s->ym_dir, v);
    opm_temp_ocupar(&s->temp, g->rep.ahora - s->origen, YM_CICLO);
}

/* --- Los dos MSM5205 --- */

static void toma_muestra(DdVoz *v, const u8 *rom)
{
    if (v->pos >= v->fin) {
        v->parada = 1;
        msm5205_callar(&v->chip, 1);
    } else if (v->media) {
        msm5205_dato(&v->chip, v->byte);
        v->media = 0;
    } else {
        v->byte = rom[v->pos++];
        v->media = 1;
        msm5205_dato(&v->chip, v->byte >> 4);
    }
    msm5205_tomar(&v->chip);
}

static void voz_escribir(DdVoz *v, int que, u8 dato)
{
    switch (que) {
    case 0: v->parada = 0; msm5205_callar(&v->chip, 0); break;
    case 1: v->fin = (dato & 0x7Fu) << 9; break;
    case 2: v->pos = (dato & 0x7Fu) << 9; break;
    default: v->parada = 1; msm5205_callar(&v->chip, 1);
    }
}

/* --- La mezcla --- */

static void mezclar(DdSonido *s, u64 hora)
{
    float suma[DD_AUD_HZ / MEZCLAS_HZ + 1] = { 0 };
    ym_hasta(s, hora);
    voces_hasta(s, hora);
    opm_temp_mover(&s->temp, hora - s->origen);
    s->origen = hora;
    s->mezclas++;
    const u32 n = (u32)(s->mezclas * (DD_AUD_HZ / MEZCLAS_HZ) + 1u - s->aud_n);         /* la primera vez, con la muestra 0 */
    for (int c = 0; c < 2; c++) lofi_mezclar(&s->rs_ym, s->ym_flujo[c], DD_YM_FLUJO - 1u, suma, s->aud_n, 0.35f, n);
    for (int i = 0; i < 2; i++) lofi_mezclar(&s->rs_voz, s->voz_flujo[i], DD_MSM_FLUJO - 1u, suma, s->aud_n, 1.0f, n);
    for (u32 i = 0; i < n; i++) {
        const float v = suma[i] * 32768.0f;
        s->salida[(s->aud_n + i) % DD_AUD_ANILLO] = (int16_t)(v >= 32767.0f ? 32767 : v <= -32768.0f ? -32768 : (int)v);
    }
    s->aud_n += n;
}

size_t dd_sonido_audio(Dd *g, int16_t *dst, size_t max)
{
    DdSonido *s = &g->son;
    if (s->aud_n - s->aud_leidas > DD_AUD_ANILLO) s->aud_leidas = s->aud_n - DD_AUD_ANILLO;     /* nadie leía: se pierde lo más viejo */
    size_t n = 0;
    for (; n < max && s->aud_leidas < s->aud_n; n++, s->aud_leidas++) dst[2 * n] = dst[2 * n + 1] = s->salida[s->aud_leidas % DD_AUD_ANILLO];
    return n;
}

void dd_sonido_estado(Dd *g, EstadoPlaca *e)
{
    DdSonido *s = &g->son;
    const u64 ym = estado_flujo_desde(s->aud_n, s->rs_ym.fs, s->rs_ym.ft), voz = estado_flujo_desde(s->aud_n, s->rs_voz.fs, s->rs_voz.ft);
    for (int i = 0; i < 2; i++) {
        estado_anillo(e, s->ym_flujo[i], sizeof s->ym_flujo[i][0], DD_YM_FLUJO, ym, s->ym_n);
        estado_anillo(e, s->voz_flujo[i], sizeof s->voz_flujo[i][0], DD_MSM_FLUJO, voz, s->voz_n);
    }
    estado_anillo(e, s->salida, sizeof s->salida[0], DD_AUD_ANILLO, s->aud_leidas, s->aud_n);
}

/* --- Lo que ve la CPU --- */

u8 ddragon_sonido_ver(const Dd *g, u16 a) { return a >= 0x8000u ? g->sonido_rom[a] : a < 0x1000u ? g->son.ram[a] : 0; }

static void ajeno(DdSonido *s, u16 a)
{
    s->ajenos++;
    s->ult_ajeno = a;
}

u8 ddragon_sonido_leer(Dd *g, u16 a)
{
    DdSonido *s = &g->son;
    if (a >= 0x8000u || a < 0x1000u) return ddragon_sonido_ver(g, a);
    switch (a) {
    case 0x1000:
        if (s->pendiente) {
            s->pendiente = 0;
            reparto_linea(&g->rep, L_IRQ, 0);
            ddragon_sonido_cortar(g);
        }
        return s->pestillo;
    case 0x1800: return (u8)(s->voz[0].parada | s->voz[1].parada << 1);
    case 0x2800: return 0xFF;                   /* con A0 = 0, el YM2151 no contesta */
    case 0x2801:
        ym_hasta(s, g->rep.ahora);
        return opm_temp_estado(&s->temp, g->rep.ahora - s->origen);
    default:
        ajeno(s, a);
        return 0;
    }
}

void ddragon_sonido_escribir(Dd *g, u16 a, u8 v)
{
    DdSonido *s = &g->son;
    if (a < 0x1000u) {
        s->ram[a] = v;
        return;
    }
    const int ym = (a & 0xFFFEu) == 0x2800u, voz = (a & 0xFFF8u) == 0x3800u;
    if (!ym && !voz) {
        ajeno(s, a);
        return;
    }
    if (oraculo_activo) oraculo_escritura_de(g, "audio", a, v);
    if (ym) ym_escribir(g, a, v);
    else voz_escribir(&s->voz[a & 1], a >> 1 & 3, v);
}

/* --- Lo que pide la placa --- */

static void chips_a_cero(DdSonido *s)
{
    opm_temp_iniciar(&s->temp);
    s->ym_dir = s->ym_pide = s->pendiente = s->irq = s->firq = 0;
    for (int i = 0; i < 2; i++) {
        s->voz[i] = (DdVoz){ .parada = 1 };
        msm5205_iniciar(&s->voz[i].chip);
    }
    s->vck = 0;
}

void dd_sonido_encender(Dd *g)
{
    DdSonido *s = &g->son;
    opm_iniciar(&s->opm);
    chips_a_cero(s);
    lofi_iniciar(&s->rs_ym, DD_YM_HZ, DD_AUD_HZ);
    lofi_iniciar(&s->rs_voz, DD_MSM_HZ, DD_AUD_HZ);
    reparto_reloj(&g->rep, R_VCK, MEDIO_VCK);
    ddragon_sonido_cpu_reiniciar(g);
}

/* El VCK de los MSM5205 no se para */
void dd_sonido_reiniciar(Dd *g)
{
    opm_reiniciar(&g->son.opm);
    chips_a_cero(&g->son);
    reparto_sin_reloj(&g->rep, R_YM);
    ddragon_sonido_cpu_reiniciar(g);
}

void dd_sonido_linea(Dd *g, int linea, int estado)
{
    if (linea == L_IRQ) g->son.irq = (u8)estado;
    else g->son.firq = (u8)estado;
}

void dd_sonido_reloj(Dd *g, int reloj, u64 hora)
{
    DdSonido *s = &g->son;
    switch (reloj) {
    case DD_R_MEZCLA:
        mezclar(s, hora);
        break;
    case R_YM:
        ym_vence(g, hora);
        break;
    case R_VCK:                                 /* los dos MSM5205 llevan el mismo reloj, y van a la vez */
        s->vck ^= 1;
        if (!s->vck) reparto_reloj(&g->rep, R_TOMA, hora + MSM5205_TRAS_VCK * MSM_CICLO);
        reparto_reloj(&g->rep, R_VCK, hora + MEDIO_VCK);
        break;
    default:
        voces_hasta(s, hora);
        toma_muestra(&s->voz[0], g->adpcm1);
        toma_muestra(&s->voz[1], g->adpcm2);
    }
}

void dd_sonido_aviso(Dd *g, int que, int32_t dato)
{
    DdSonido *s = &g->son;
    if (que == A_MODO) {
        ym_modo(g, (u8)dato);
        return;
    }
    s->pestillo = (u8)dato;                     /* DD_A_PESTILLO */
    if (!s->pendiente) reparto_linea(&g->rep, L_IRQ, 1);
    s->pendiente = 1;
}

void dd_oraculo_del_juego(OraculoForma *f, const Dd *g)
{
    oraculo_region(f, "comun", "sub", 0x8000, sizeof g->comun, g->comun, 1);
    oraculo_region(f, "ram_segunda", "sub", 0x40, sizeof g->sub.ram, g->sub.ram, 1);
    oraculo_region(f, "ram_audio", "audio", 0, sizeof g->son.ram, g->son.ram, 1);
}
