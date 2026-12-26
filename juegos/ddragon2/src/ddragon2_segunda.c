/*
 * La segunda CPU de Double Dragon II, un Z80 a 4 MHz. Espera a que la principal la avise con su NMI; entonces mueve los sprites en la RAM común, suelta
 * el aviso y le pide la IRQ a la principal. El mapa:
 *
 *   0x0000-0xBFFF   ROM
 *   0xC000-0xC3FF   la RAM común. La principal solo ve la primera mitad
 *   0xD000          escribir ahí suelta su NMI
 *   0xE000          y ahí, le pide la IRQ a la principal
 */
#include "dd_oraculo.h"
#include "ddragon2_z80.h"

u8 ddragon2_segunda_leer(Dd *g, u16 a)
{
    if (a < 0xC000u) return g->segunda_rom[a];
    if (a < 0xC000u + DD_COMUN_TAM) return g->comun[a - 0xC000u];
    return ddragon2_ajeno(&g->sub.z, a);
}

void ddragon2_segunda_escribir(Dd *g, u16 a, u8 v)
{
    if (a >= 0xC000u && a < 0xC000u + DD_COMUN_TAM) g->comun[a - 0xC000u] = v;
    else if (a == 0xD000u || a == 0xE000u) {
        if (oraculo_activo) oraculo_escritura_de(g, "sub", a, v);
        if (a == 0xD000u) reparto_linea(&g->rep, DD_L_SEGUNDA_AVISO, 0);
        else reparto_linea(&g->rep, DD_L_IRQ, 1);
    } else if (a >= 0xC000u) ddragon2_ajeno(&g->sub.z, a);
}

void dd_segunda_encender(Dd *g) { ddragon2_z80_encender(g, DD_SEGUNDA); }
void dd_segunda_reiniciar(Dd *g) { ddragon2_z80_reiniciar(g, DD_SEGUNDA); }
u32  dd_segunda_correr(Dd *g, u32 ciclos) { return ddragon2_z80_correr(g, DD_SEGUNDA, ciclos); }
void dd_segunda_linea(Dd *g, int estado) { z80_tramos_nmi(&g->sub.z.t, estado); }
