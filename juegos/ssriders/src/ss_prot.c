/*
 * Protección de Sunset Riders (0x1C0800). Es la simulación que usa MAME para ssriders: el juego escribe
 * un comando de 16 bits en la RAM 0x1058FC y un dato en 0x105A0A, y lee 0x1C0800 para obtener la
 * respuesta. La lógica se escribe de nuevo a partir de la de MAME (tmnt2.cpp); MAME la describe como
 * «derivada de una versión pirata», así que no está confirmada con la placa original.
 *
 * Un comando que la simulación no conoce devuelve 0xFFFF, se cuenta en est_prot_desconocida y queda el
 * PC y el comando para revisarlos (es lo que F2 debe medir: ninguno en el arranque).
 */
#include "kt2_io.h"
#include "ss_prot.h"

/* Palabra de la RAM principal (las direcciones de la protección caen todas en 0x104000-0x107FFF) */
static int ram16(const Kt2 *g, u32 a)
{
    u32 o = a - KT2_RAM_BASE;
    return (g->ram[o] << 8) | g->ram[o + 1];
}

/* 0x1C0800 contesta la simulación; 0x1C0802 no tiene lectura (como en MAME) y cuenta como sin dispositivo */
int kt2_prot_leer(Kt2 *g, u32 a, u16 *v)
{
    if (a == 0x1C0800u) *v = ss_prot_rd(g);
    else { g->unmapped++; *v = 0xFFFFu; }
    return 1;
}

void kt2_prot_escribir(Kt2 *g, u32 palabra, u16 dato, u16 lanes)
{
    (void)dato; (void)lanes;
    ss_prot_wr(g, palabra);
}

u16 ss_prot_rd(Kt2 *g)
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

/* Escribir en 0x1C0802 crea los atributos de prioridad de los sprites (ssriders_protection_w de MAME):
 * recorre las prioridades lógicas 1, 2, 4... 0x80 (la del byte alto de la palabra 3 de cada sprite) y, en
 * ese orden, reparte prioridades de hardware 1, 2, 3... en el byte bajo de la palabra 0. Sin esto el
 * dibujo descarta todos los sprites con prioridad 0 y no salen los jugadores ni los enemigos.
 * Un sprite i ocupa 128 bytes de la RAM de la CPU (0x180000 + 128 * i). */
void ss_prot_wr(Kt2 *g, u32 indice)
{
    if (indice != 1) return;
    g->est_prot_prio++;
    int hardware = 1;
    for (int logica = 1; logica < 0x100; logica <<= 1) {
        for (int i = 0; i < 128; i++) {
            if (g->spr[128 * i + 6] == logica) g->spr[128 * i + 1] = (u8)hardware++;
        }
    }
}
