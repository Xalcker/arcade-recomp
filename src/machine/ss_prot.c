/*
 * Protección de Sunset Riders (0x1C0800). Es la simulación que usa MAME para ssriders: el juego escribe
 * un comando de 16 bits en la RAM 0x1058FC y un dato en 0x105A0A, y lee 0x1C0800 para obtener la
 * respuesta. La lógica se escribe de nuevo a partir de la de MAME (tmnt2.cpp); MAME la describe como
 * «derivada de una versión pirata», así que no está confirmada con la placa original.
 *
 * Un comando que la simulación no conoce devuelve 0xFFFF, se cuenta en est_prot_desconocida y queda el
 * PC y el comando para revisarlos (es lo que F2 debe medir: ninguno en el arranque).
 */
#include "ss.h"
#include "ss_prot.h"

/* Palabra de la RAM principal (las direcciones de la protección caen todas en 0x104000-0x107FFF) */
static int ram16(const Ss *g, u32 a)
{
    u32 o = a - SS_RAM_BASE;
    return (g->ram[o] << 8) | g->ram[o + 1];
}

u16 ss_prot_rd(Ss *g)
{
    int dato = ram16(g, 0x105A0Au);
    int cmd = ram16(g, 0x1058FCu);
    g->est_prot_lecturas++;

    switch (cmd) {
    case 0x100B:
        /* el juego la lee dos veces seguidas; MAME devuelve siempre este valor */
        return 0x0064;
    case 0x6003:
        return (u16)(dato & 0x000F);
    case 0x6004:
        return (u16)(dato & 0x001F);
    case 0x6000:
        return (u16)(dato & 0x0001);
    case 0x0000:
        return (u16)(dato & 0x00FF);
    case 0x6007:
        return (u16)(dato & 0x00FF);
    case 0x8ABC: {
        /* tabla de colisiones: la posición de la pantalla (0x105818, 0x105CB0 y el scroll 0x1040C8) */
        int d = -ram16(g, 0x105818u);
        d = ((d / 8 - 4) & 0x1F) * 0x40;
        d += (((ram16(g, 0x105CB0u) + ram16(g, 0x1040C8u) - 6) / 8) + 12) & 0x3F;
        return (u16)d;
    }
    default:
        g->est_prot_desconocida++;
        g->prot_pc = (u32)g->cpu.pc;
        g->prot_cmd = (u32)cmd;
        return 0xFFFFu;
    }
}

/* MAME escribe aquí la prioridad de los sprites en el chip K053245 (ssriders_protection_w). Eso se
 * aplica en F4, con el dibujo de sprites: aquí solo se cuenta. */
void ss_prot_wr(Ss *g, u32 indice)
{
    if (indice == 1) g->est_prot_prio++;
}
