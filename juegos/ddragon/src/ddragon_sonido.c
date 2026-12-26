/*
 * El sonido de Double Dragon: lo que ve su CPU (ddragon_sonido_cpu.c) y sus voces, los dos MSM5205. El YM2151, el pestillo y la mezcla son los de
 * la placa (dd_audio.h). El mapa:
 *
 *   0x0000-0x0FFF   RAM
 *   0x1000          lo que deja la principal. Leerlo suelta la IRQ
 *   0x1800          qué MSM5205 están parados (bits 0 y 1)
 *   0x2800-0x2801   YM2151, que pide la FIRQ con sus temporizadores
 *   0x3800-0x3807   los dos MSM5205: empezar, hasta dónde, desde dónde y parar. El bit 0 dice cuál
 *   0x8000-0xFFFF   ROM
 *
 * Cada MSM5205 recorre su ROM solo, un nibble por muestra, a 7812,5 Hz: el circuito que se la lee está aquí (toma_muestra).
 */
#include <string.h>

#include "dd_oraculo.h"
#include "ddragon_sonido.h"

/* Los relojes que agrega a los de la placa */
enum { R_VCK = DD_R_JUEGO, R_TOMA };

/* En attosegundos: un ciclo del MSM5205 y medio VCK */
#define MSM_CICLO (REPARTO_SEGUNDO / DD_VOZ_HZ)
#define MEDIO_VCK (MSM_CICLO * (MSM5205_S48 / 2))

/* --- Los dos MSM5205 --- */

void dd_sonido_voces(Dd *g, u64 n)
{
    DdAudio *a = &g->audio;
    float v[2];
    for (int i = 0; i < 2; i++) v[i] = (float)msm5205_salida(&g->son.voz[i].chip) / MSM5205_ESCALA;
    for (; a->voz_n < n; a->voz_n++)
        for (int i = 0; i < 2; i++) a->voz_flujo[i][a->voz_n % DD_VOZ_FLUJO] = v[i];
}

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
    case 0x1000: return dd_pestillo_leer(g);
    case 0x1800: return (u8)(s->voz[0].parada | s->voz[1].parada << 1);
    case 0x2800: case 0x2801: return dd_ym_leer(g, a & 1);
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
    if (ym) dd_ym_escribir(g, a & 1, v);
    else voz_escribir(&s->voz[a & 1], a >> 1 & 3, v);
}

/* --- Lo que pide la placa --- */

static void chips_a_cero(DdSonido *s)
{
    s->irq = s->firq = 0;
    for (int i = 0; i < 2; i++) {
        s->voz[i] = (DdVoz){ .parada = 1 };
        msm5205_iniciar(&s->voz[i].chip);
    }
    s->vck = 0;
}

void dd_sonido_encender(Dd *g)
{
    chips_a_cero(&g->son);
    reparto_reloj(&g->rep, R_VCK, MEDIO_VCK);
    ddragon_sonido_cpu_reiniciar(g);
}

/* El VCK de los MSM5205 no se para */
void dd_sonido_reiniciar(Dd *g)
{
    chips_a_cero(&g->son);
    ddragon_sonido_cpu_reiniciar(g);
}

void dd_sonido_linea(Dd *g, int linea, int estado)
{
    if (linea == DD_L_PESTILLO) g->son.irq = (u8)estado;
    else g->son.firq = (u8)estado;
}

void dd_sonido_reloj(Dd *g, int reloj, u64 hora)
{
    DdSonido *s = &g->son;
    if (reloj == R_VCK) {                       /* los dos llevan el mismo reloj, y van a la vez */
        s->vck ^= 1;
        if (!s->vck) reparto_reloj(&g->rep, R_TOMA, hora + MSM5205_TRAS_VCK * MSM_CICLO);
        reparto_reloj(&g->rep, R_VCK, hora + MEDIO_VCK);
        return;
    }
    dd_voces_hasta(g, hora);
    toma_muestra(&s->voz[0], g->adpcm1);
    toma_muestra(&s->voz[1], g->adpcm2);
}

void dd_oraculo_del_juego(OraculoForma *f, const Dd *g)
{
    oraculo_region(f, "comun", "sub", 0x8000, sizeof g->comun, g->comun, 1);
    oraculo_region(f, "ram_segunda", "sub", 0x40, sizeof g->sub.ram, g->sub.ram, 1);
    oraculo_region(f, "ram_audio", "audio", 0, sizeof g->son.ram, g->son.ram, 1);
}
