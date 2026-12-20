/* Konami K053260 — implementación propia según el modelo de MAME. */
#include "k053260.h"
#include <string.h>

K053260 g_k053260;

static const int8_t kadpcm_delta[16] = { 0, 1, 2, 4, 8, 16, 32, 64, -128, -64, -32, -16, -8, -4, -2, -1 };
/* Multiplicadores de pan (izquierda, derecha) en formato 1.16: 65536 vale 1,0. Corresponden a ángulos de 0, 24, 35, 45,
 * 55, 66 y 90 grados; el pan 0 no suena. Se multiplican por el volumen de 7 bits y el producto se desplaza 15 bits. */
static const int32_t pan_tab[8][2] = {
    { 0, 0 }, { 65536, 0 }, { 59870, 26656 }, { 53684, 37950 }, { 46341, 46341 }, { 37950, 53684 }, { 26656, 59870 }, { 0, 65536 }
};

void k053260_reset(void)
{
    const uint8_t *rom = g_k053260.rom;
    uint32_t sz = g_k053260.rom_size;
    memset(&g_k053260, 0, sizeof(g_k053260));
    g_k053260.rom = rom;
    g_k053260.rom_size = sz;
}

void k053260_main_write(int off, uint8_t v) { g_k053260.portdata[off & 1] = v; }
uint8_t k053260_main_read(int off) { return g_k053260.portdata[2 + (off & 1)]; }

static void key_on(K053260Voice *v)
{
    /* En ADPCM el bit bajo de la posición es el nibble y cada paso empieza incrementando: la voz parte de 1 para que el
     * primer nibble sea el bajo del primer byte. Con 0 se oye un nibble desplazado y la muestra sale con continua. */
    v->position = v->kadpcm ? 1 : 0;
    v->counter = 0x1000 - 64;
    v->output = 0;
    v->playing = 1;
}

static void key_off(K053260Voice *v)
{
    v->playing = 0;
    v->position = 0;
    v->output = 0;
}

void k053260_write(int off, uint8_t d)
{
    K053260 *k = &g_k053260;
    off &= 0x3F;
    if (off >= 0x08 && off <= 0x27) {
        K053260Voice *v = &k->v[(off - 8) / 8];
        switch ((off - 8) & 7) {
        case 0: v->pitch = (uint16_t)((v->pitch & 0x0F00) | d); break;
        case 1: v->pitch = (uint16_t)((v->pitch & 0x00FF) | ((d & 0x0F) << 8)); break;
        case 2: v->length = (v->length & 0xFF00) | d; break;
        case 3: v->length = (v->length & 0x00FF) | ((uint32_t)d << 8); break;
        case 4: v->start = (v->start & 0x1FFF00) | d; break;
        case 5: v->start = (v->start & 0x1F00FF) | ((uint32_t)d << 8); break;
        case 6: v->start = (v->start & 0x00FFFF) | ((uint32_t)(d & 0x1F) << 16); break;
        default: v->volume = d & 0x7F; break;
        }
        return;
    }
    switch (off) {
    case 0x02:
    case 0x03:
        k->portdata[off] = d;
        break;
    case 0x28: {
        uint8_t rising = (uint8_t)(d & ~k->keyon);
        for (int i = 0; i < 4; i++) {
            k->v[i].reverse = (d >> (i + 4)) & 1;
            if (rising & (1 << i))
                key_on(&k->v[i]);
            else if (!(d & (1 << i)))
                key_off(&k->v[i]);
        }
        k->keyon = d;
        break;
    }
    case 0x2A:
        for (int i = 0; i < 4; i++) {
            k->v[i].loop = (d >> i) & 1;
            k->v[i].kadpcm = (d >> (i + 4)) & 1;
        }
        break;
    case 0x2C:
        k->v[0].pan = d & 7;
        k->v[1].pan = (d >> 3) & 7;
        break;
    case 0x2D:
        k->v[2].pan = d & 7;
        k->v[3].pan = (d >> 3) & 7;
        break;
    case 0x2F:
        k->mode = d & 7;
        break;
    default:
        break;
    }
}

uint8_t k053260_read(int off)
{
    K053260 *k = &g_k053260;
    off &= 0x3F;
    switch (off) {
    case 0x00:
    case 0x01:
        return k->portdata[off];
    case 0x29: {
        uint8_t r = 0;
        for (int i = 0; i < 4; i++)
            if (k->v[i].playing)
                r |= (uint8_t)(1 << i);
        return r;
    }
    case 0x2E:
        if ((k->mode & 1) && k->rom) {
            K053260Voice *v = &k->v[0];
            uint32_t a = v->start + v->position;
            v->position = (v->position + 1) & 0xFFFF;
            return a < k->rom_size ? k->rom[a] : 0;
        }
        return 0;
    default:
        return 0;
    }
}

static uint8_t rom_byte(const K053260 *k, uint32_t a)
{
    a &= 0x1FFFFF;
    return a < k->rom_size ? k->rom[a] : 0;
}

static void voice_step(K053260 *k, K053260Voice *v)
{
    v->position++;
    uint32_t bytepos = v->position >> (v->kadpcm ? 1 : 0);
    if (bytepos > v->length) {
        if (v->loop) {
            v->position = 0;
            v->output = 0;
            bytepos = 0;
        } else {
            v->playing = 0;
            return;
        }
    }
    uint8_t romdata = rom_byte(k, v->reverse ? v->start - bytepos : v->start + bytepos);
    if (v->kadpcm) {
        if (v->position & 1)
            romdata >>= 4;
        v->output = (int8_t)(v->output + kadpcm_delta[romdata & 0x0F]);
    } else {
        v->output = (int8_t)romdata;
    }
}

void k053260_sample(int32_t *l, int32_t *r)
{
    K053260 *k = &g_k053260;
    int32_t sl = 0, sr = 0;
    if (k->mode & 2) {
        for (int i = 0; i < 4; i++) {
            K053260Voice *v = &k->v[i];
            if (!v->playing)
                continue;
            v->counter += 64;
            while (v->counter >= 0x1000 && v->playing) {
                v->counter = v->counter - 0x1000 + v->pitch;
                voice_step(k, v);
            }
            if (!v->playing)
                continue;
            sl += (v->output * (v->volume * pan_tab[v->pan][0])) >> 15;
            sr += (v->output * (v->volume * pan_tab[v->pan][1])) >> 15;
        }
    }
    if (sl > 32767) sl = 32767;
    if (sl < -32768) sl = -32768;
    if (sr > 32767) sr = 32767;
    if (sr < -32768) sr = -32768;
    *l = sl;
    *r = sr;
}
