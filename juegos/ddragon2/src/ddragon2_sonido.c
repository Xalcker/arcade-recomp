/*
 * El sonido de Double Dragon II: lo que ve su CPU, un Z80 a 3,58 MHz, y sus voces, un MSM6295. El YM2151, el pestillo y la mezcla son los de la placa
 * (dd_audio.h). El mapa:
 *
 *   0x0000-0x7FFF   ROM
 *   0x8000-0x87FF   RAM
 *   0x8800-0x8801   YM2151, que pide la INT con sus temporizadores
 *   0x9800          MSM6295
 *   0xA000          lo que deja la principal, que llega con la NMI. Leerlo la suelta
 */
#include "dd_oraculo.h"
#include "ddragon2_z80.h"

/* --- El MSM6295 --- */

void dd_sonido_voces(Dd *g, u64 n)
{
    DdAudio *a = &g->audio;
    for (; a->voz_n < n; a->voz_n++) a->voz_flujo[0][a->voz_n % DD_VOZ_FLUJO] = (float)okim_muestra(&g->son.oki, g->muestras) / 2048.0f;
}

/* --- Lo que ve la CPU --- */

u8 ddragon2_sonido_leer(Dd *g, u16 a)
{
    if (a < 0x8000u) return g->sonido_rom[a];
    if (a < 0x8800u) return g->son.ram[a - 0x8000u];
    switch (a) {
    case 0x8800: case 0x8801: return dd_ym_leer(g, a & 1);
    case 0x9800:
        dd_voces_hasta(g, g->rep.ahora);
        return okim_leer(&g->son.oki);
    case 0xA000: return dd_pestillo_leer(g);
    default: return ddragon2_ajeno(&g->son.z, a);
    }
}

void ddragon2_sonido_escribir(Dd *g, u16 a, u8 v)
{
    if (a < 0x8000u) return;                    /* ROM */
    if (a < 0x8800u) {
        g->son.ram[a - 0x8000u] = v;
        return;
    }
    const int ym = (a & 0xFFFEu) == 0x8800u;
    if (!ym && a != 0x9800u) {
        ddragon2_ajeno(&g->son.z, a);
        return;
    }
    if (oraculo_activo) oraculo_escritura_de(g, "audio", a, v);
    if (ym) dd_ym_escribir(g, a & 1, v);
    else {
        dd_voces_hasta(g, g->rep.ahora);
        okim_escribir(&g->son.oki, g->muestras, v);
    }
}

/* --- Lo que pide la placa --- */

void dd_sonido_encender(Dd *g)
{
    okim_iniciar(&g->son.oki);
    ddragon2_z80_encender(g, DD_DEL_SONIDO);
}

void dd_sonido_reiniciar(Dd *g)
{
    okim_iniciar(&g->son.oki);
    g->son.z.t.irq = 0;
    z80_tramos_nmi(&g->son.z.t, 0);
    ddragon2_z80_reiniciar(g, DD_DEL_SONIDO);
}

u32 dd_sonido_correr(Dd *g, u32 ciclos) { return ddragon2_z80_correr(g, DD_DEL_SONIDO, ciclos); }

void dd_sonido_linea(Dd *g, int linea, int estado)
{
    if (linea == DD_L_PESTILLO) z80_tramos_nmi(&g->son.z.t, estado);
    else g->son.z.t.irq = (u8)estado;
}

/* El MSM6295 no tiene reloj propio: sus muestras salen al pedirlas */
void dd_sonido_reloj(Dd *g, int reloj, u64 hora)
{
    (void)g;
    (void)reloj;
    (void)hora;
}

void dd_oraculo_del_juego(OraculoForma *f, const Dd *g)
{
    oraculo_region(f, "comun", "sub", 0xC000, sizeof g->comun, g->comun, 1);
    oraculo_region(f, "ram_audio", "audio", 0x8000, sizeof g->son.ram, g->son.ram, 1);
}
