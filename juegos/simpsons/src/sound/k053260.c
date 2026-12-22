/* Konami K053260 de Simpsons: adaptador sobre el núcleo común (src/nucleos/k053260). Ver k053260.h. */
#include "k053260.h"
#include <string.h>

K053260 g_k053260;

void k053260_reset(void)
{
    const uint8_t *rom = g_k053260.rom;
    uint32_t sz = g_k053260.rom_size;
    memset(&g_k053260, 0, sizeof(g_k053260));
    g_k053260.rom = rom;
    g_k053260.rom_size = sz;
    k260_reiniciar(&g_k053260.chip);
}

void k053260_main_write(int off, uint8_t v) { g_k053260.portdata[off & 1] = v; }
uint8_t k053260_main_read(int off) { return g_k053260.portdata[2 + (off & 1)]; }

void k053260_write(int off, uint8_t d)
{
    K053260 *k = &g_k053260;
    off &= 0x3F;
    if (off == 0x02 || off == 0x03) {   /* puertos del Z80 a la CPU principal */
        k->portdata[off] = d;
        return;
    }
    k260_escribir(&k->chip, (uint8_t)off, d);
}

uint8_t k053260_read(int off)
{
    K053260 *k = &g_k053260;
    off &= 0x3F;
    switch (off) {
    case 0x00:
    case 0x01:
        return k->portdata[off];
    case 0x29:
        return k260_estado(&k->chip);
    case 0x2E:
        if ((k->chip.modo & 1) && k->rom)
            return k260_leer_rom(&k->chip, k->rom, k->rom_size);
        return 0;
    default:
        return 0;
    }
}

void k053260_sample(int32_t *l, int32_t *r)
{
    int32_t s[2];
    k260_muestra(&g_k053260.chip, g_k053260.rom, g_k053260.rom_size, s);
    *l = s[0];
    *r = s[1];
}
