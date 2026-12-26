/*
 * El sonido que comparten los juegos de la placa technos-ddragon (ver dd_audio.h).
 */
#include <string.h>

#include "dd_placa.h"

/* En attosegundos: un ciclo del YM2151, y de una mezcla a la siguiente */
#define YM_CICLO  (REPARTO_SEGUNDO / DD_YM_RELOJ)
#define MEZCLAS_HZ 50u
#define ENTRE_MEZCLAS (REPARTO_SEGUNDO / MEZCLAS_HZ)

/* --- Las muestras de cada chip, hasta la hora de cada acceso, contando la que cae en ella, como MAME ---
 * Una hora en attosegundos da la vuelta a los 18 segundos: se cuenta desde la última mezcla. Una CPU puede ir hasta un ciclo detrás de ella: lo que
 * haga ahí no pide más muestras, porque la mezcla ya las sacó */

static u64 muestras_en(const DdAudio *s, u64 hora, u32 hz)
{
    if (reparto_antes(hora, s->origen)) return 0;
    const u64 x = s->mezclas % MEZCLAS_HZ * ENTRE_MEZCLAS + (hora - s->origen);
    return s->mezclas / MEZCLAS_HZ * hz + (x / 1000000000u * hz + x % 1000000000u * hz / 1000000000u) / 1000000000u + 1u;
}

static void ym_hasta(DdAudio *s, u64 hora)
{
    for (const u64 n = muestras_en(s, hora, DD_YM_HZ); s->ym_n < n; s->ym_n++) {
        int32_t m[2];
        opm_muestra(&s->opm, m);
        for (int c = 0; c < 2; c++) s->ym_flujo[c][s->ym_n % DD_YM_FLUJO] = (float)m[c] / 32768.0f;
    }
}

void dd_voces_hasta(Dd *g, u64 hora) { dd_sonido_voces(g, muestras_en(&g->audio, hora, DD_VOZ_HZ)); }

/* --- El pestillo --- */

u8 dd_pestillo_leer(Dd *g)
{
    if (g->audio.pendiente) {
        g->audio.pendiente = 0;
        reparto_linea(&g->rep, DD_L_PESTILLO, 0);
    }
    return g->audio.pestillo;
}

/* --- El YM2151 --- */

/* Su línea y su reloj, tras cambiar algo de los temporizadores */
static void ym_al_dia(Dd *g)
{
    DdAudio *s = &g->audio;
    const u8 pide = (u8)opm_temp_irq(&s->temp);
    const u64 vence = opm_temp_siguiente(&s->temp);
    if (pide != s->ym_pide) reparto_linea(&g->rep, DD_L_YM, pide);
    s->ym_pide = pide;
    if (vence == OPM_NUNCA) reparto_sin_reloj(&g->rep, DD_R_YM);
    else reparto_reloj(&g->rep, DD_R_YM, s->origen + vence);
}

/* El registro de los temporizadores no se escribe en el acto: MAME corta antes el tramo y pone a todas las CPU a esa hora */
static void ym_modo(Dd *g, u8 v)
{
    DdAudio *s = &g->audio;
    opm_modo(&s->opm, v);
    opm_temp_control(&s->temp, &s->opm, v, g->rep.ahora - s->origen, s->opm.relojes, YM_CICLO);
    ym_al_dia(g);
}

void dd_ym_vence(Dd *g, u64 hora)
{
    DdAudio *s = &g->audio;
    if (opm_temp_csm(&s->temp, &s->opm)) ym_hasta(s, hora);
    opm_temp_vencer(&s->temp, &s->opm, YM_CICLO);
    ym_al_dia(g);
}

u8 dd_ym_leer(Dd *g, int dir)
{
    DdAudio *s = &g->audio;
    if (!dir) return 0xFF;                      /* con A0 = 0 no contesta */
    ym_hasta(s, g->rep.ahora);
    return opm_temp_estado(&s->temp, reparto_antes(g->rep.ahora, s->origen) ? 0 : g->rep.ahora - s->origen);
}

void dd_ym_escribir(Dd *g, int dir, u8 v)
{
    DdAudio *s = &g->audio;
    ym_hasta(s, g->rep.ahora);
    if (!dir) {
        s->ym_dir = v;
        return;
    }
    if (s->ym_dir == 0x14) reparto_avisar(&g->rep, DD_A_YM, v);
    else opm_escribir(&s->opm, s->ym_dir, v);
    opm_temp_ocupar(&s->temp, g->rep.ahora - s->origen, YM_CICLO);
}

/* --- La mezcla --- */

void dd_audio_mezclar(Dd *g, u64 hora)
{
    DdAudio *s = &g->audio;
    float suma[DD_AUD_HZ / MEZCLAS_HZ + 1] = { 0 };
    ym_hasta(s, hora);
    dd_voces_hasta(g, hora);
    opm_temp_mover(&s->temp, hora - s->origen);
    s->origen = hora;
    s->mezclas++;
    const u32 n = (u32)(s->mezclas * (DD_AUD_HZ / MEZCLAS_HZ) + 1u - s->aud_n);         /* la primera vez, con la muestra 0 */
    for (int c = 0; c < 2; c++) lofi_mezclar(&s->rs_ym, s->ym_flujo[c], DD_YM_FLUJO - 1u, suma, s->aud_n, DD_YM_GANANCIA, n);
    for (int i = 0; i < DD_VOCES; i++) lofi_mezclar(&s->rs_voz, s->voz_flujo[i], DD_VOZ_FLUJO - 1u, suma, s->aud_n, DD_VOZ_GANANCIA, n);
    for (u32 i = 0; i < n; i++) {
        const float v = suma[i] * 32768.0f;
        s->salida[(s->aud_n + i) % DD_AUD_ANILLO] = (int16_t)(v >= 32767.0f ? 32767 : v <= -32768.0f ? -32768 : (int)v);
    }
    s->aud_n += n;
}

size_t dd_audio_leer(Dd *g, int16_t *dst, size_t max)
{
    DdAudio *s = &g->audio;
    if (s->aud_n - s->aud_leidas > DD_AUD_ANILLO) s->aud_leidas = s->aud_n - DD_AUD_ANILLO;     /* nadie leía: se pierde lo más viejo */
    size_t n = 0;
    for (; n < max && s->aud_leidas < s->aud_n; n++, s->aud_leidas++) dst[2 * n] = dst[2 * n + 1] = s->salida[s->aud_leidas % DD_AUD_ANILLO];
    return n;
}

void dd_audio_estado(Dd *g, EstadoPlaca *e)
{
    DdAudio *s = &g->audio;
    const u64 ym = estado_flujo_desde(s->aud_n, s->rs_ym.fs, s->rs_ym.ft), voz = estado_flujo_desde(s->aud_n, s->rs_voz.fs, s->rs_voz.ft);
    for (int i = 0; i < 2; i++) estado_anillo(e, s->ym_flujo[i], sizeof s->ym_flujo[i][0], DD_YM_FLUJO, ym, s->ym_n);
    for (int i = 0; i < DD_VOCES; i++) estado_anillo(e, s->voz_flujo[i], sizeof s->voz_flujo[i][0], DD_VOZ_FLUJO, voz, s->voz_n);
    estado_anillo(e, s->salida, sizeof s->salida[0], DD_AUD_ANILLO, s->aud_leidas, s->aud_n);
}

/* --- Lo que pide la placa --- */

static void a_cero(DdAudio *s)
{
    opm_temp_iniciar(&s->temp);
    s->ym_dir = s->ym_pide = s->pendiente = 0;
}

void dd_audio_encender(Dd *g)
{
    DdAudio *s = &g->audio;
    opm_iniciar(&s->opm);
    a_cero(s);
    lofi_iniciar(&s->rs_ym, DD_YM_HZ, DD_AUD_HZ);
    lofi_iniciar(&s->rs_voz, DD_VOZ_HZ, DD_AUD_HZ);
}

void dd_audio_reiniciar(Dd *g)
{
    opm_reiniciar(&g->audio.opm);
    a_cero(&g->audio);
    reparto_sin_reloj(&g->rep, DD_R_YM);
}

void dd_audio_aviso(Dd *g, int que, int32_t dato)
{
    DdAudio *s = &g->audio;
    if (que == DD_A_YM) {
        ym_modo(g, (u8)dato);
        return;
    }
    s->pestillo = (u8)dato;                     /* DD_A_PESTILLO */
    if (!s->pendiente) reparto_linea(&g->rep, DD_L_PESTILLO, 1);
    s->pendiente = 1;
}
