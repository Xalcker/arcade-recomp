/*
 * Bus del 68000 de X-Men. Lo llama el núcleo (nucleos/m68k); cada acceso cuesta 4 ciclos.
 *
 * Memorias: ROM (0x000000-0x0FFFFF, solo lectura), RAM de sprites (0x100000-0x100FFF), RAM (0x101000-0x101FFF), paleta
 * (0x104000-0x104FFF), RAM de trabajo (0x110000-0x113FFF) y la RAM del K052109 (los bytes impares de 0x18C000-0x197FFF).
 * E/S: 0x108000 control, 0x108020 K053246, 0x108040-0x108055 K054321 y latches, 0x108060 K053251, 0x10A000-0x10A005 puertos
 * (0x10A000 escrito es el perro guardián) y 0x10A00C la lectura de la ROM de sprites. Lo que no tiene dispositivo se lee
 * como 0, como en MAME (medido con mame0289, ver ficha.md).
 *
 * Registro de control (0x108000), medido en MAME 0.289: byte bajo, DI, CLK y CS de la EEPROM (bits 2, 3 y 4); byte alto, la
 * lectura de la ROM de tiles por la RAM del K052109 (bit 8) y la de sprites por el K053246 (bit 9). El puerto 0x10A004 da en
 * el bit 6 la salida de la EEPROM y en el 7 su línea de listo.
 */
#include "xmen.h"
#include "xmen_oraculo.h"
#include "xmen_placa.h"

static inline u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }

/* Dónde cae una dirección de memoria normal (16 bits), o NULL si no hay */
static u8 *celda(Xmen *g, uint32_t a)
{
    if (a < XM_ROM_TAM) return &g->rom[a];
    if (a - XM_RAM_BASE < XM_RAM_TAM) return &g->ram[a - XM_RAM_BASE];
    if (a - XM_SPR_BASE < XM_SPR_TAM) return &g->spr[a - XM_SPR_BASE];
    if (a - XM_RAM2_BASE < XM_RAM2_TAM) return &g->ram2[a - XM_RAM2_BASE];
    if (a - XM_PAL_BASE < XM_PAL_TAM) return &g->pal[a - XM_PAL_BASE];
    return NULL;
}

static void anotar_paleta(Xmen *g, uint32_t a)
{
    if (a - XM_PAL_BASE < XM_PAL_TAM) g->pal_escrita[(a - XM_PAL_BASE) >> 1] = 1;
}

static void sin_dispositivo(Xmen *g, uint32_t a)
{
    g->unmapped++;
    g->ult_sin_dispositivo = a;
}

void xmen_puertos_en_reposo(Xmen *g)
{
    g->p1p3 = 0xFFFF;
    g->p2p4 = 0xFFFF;
    g->eeprom_puerto = 0xFFFF;
}

/* El tile_callback: el color depende de la capa. El código es solo el byte bajo: el alto está en la RAM de vídeo extra
 * (0x4000 del K052109) y lo añade el núcleo (K052109Vista.codigo_alto) */
void xmen_tile(int capa, int banco, int color, uint8_t codigo_bajo, uint32_t *codigo, int *colsel)
{
    (void)banco;
    *codigo = codigo_bajo;
    *colsel = capa == 0 ? (color & 0xF0) >> 4 : (color & 0x7C) >> 2;
}

/* La CPU lee la ROM de tiles por la ventana del K052109 (RMRD): en X-Men el byte alto del código es el sub-banco de lectura */
static u8 leer_rom_tiles(const K052109 *k, uint16_t off)
{
    const uint32_t codigo = (uint32_t)((off & 0x1FFF) >> 5) | (uint32_t)k->romsubbank << 8;
    return k->rom ? k->rom[((codigo << 5) | (off & 0x1Fu)) & k->rom_mask] : 0;
}

/* El puerto de la EEPROM: start, servicio y los bits que salen del chip */
static u16 puerto_eeprom(const Xmen *g)
{
    return (u16)((g->eeprom_puerto & ~0x00C0u) | (er5911_do(&g->ee) ? 0x40u : 0) | (g->cyc >= g->ee_listo_en && er5911_rdy(&g->ee) ? 0x80u : 0));
}

/* Lo que se lee de la E/S como palabra. Lo que es solo de escritura da 0 y se cuenta como sin dispositivo */
static u16 leer_es(Xmen *g, uint32_t a)
{
    uint32_t dir = a & ~1u;
    if (dir - XM_TILES_BASE < XM_TILES_VENTANA) {   /* el K052109 solo está en el byte bajo (la dirección impar) */
        uint16_t off = (uint16_t)((dir - XM_TILES_BASE) >> 1);
        return g->k052109.rmrd ? leer_rom_tiles(&g->k052109, off) : k052109_read(&g->k052109, off, xmen_tile);
    }
    switch (dir) {
    case 0x108050: return 0;                        /* K054321: ocupado */
    case 0x108054:
        xmen_sonido_hasta(g, g->cyc > 4 ? g->cyc - 4 : 0);    /* antes, el Z80 hasta el instante de la lectura */
        return k321_principal_leer(&g->son.k321, 10);
    case 0x10A000: return g->p2p4;
    case 0x10A002: return g->p1p3;
    case 0x10A004: return puerto_eeprom(g);
    case 0x10A00C: return (u16)(k053246_read(&g->k053247, 0) << 8 | k053246_read(&g->k053247, 1));
    default: sin_dispositivo(g, a); return 0;
    }
}

/* Lo que lee el programa de la E/S, que además se anota en el volcado */
static u16 leer_observado(Xmen *g, uint32_t a, int bytes)
{
    u16 w = leer_es(g, a);
    if (xmen_oraculo_activo) xmen_oraculo_lectura(g, a, bytes == 2 ? w : (u16)((a & 1) ? (w & 0xFF) : (w >> 8)), bytes);
    return w;
}

uint16_t m68k_fetch(Xmen *g, uint32_t a)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    u8 *p = celda(g, a);
    if (!p) return leer_es(g, a);
    return be16(p);
}

uint8_t m68k_rd8(Xmen *g, uint32_t a)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    u8 *p = celda(g, a);
    if (p) return *p;
    u16 w = leer_observado(g, a, 1);
    return (u8)((a & 1) ? w : w >> 8);
}

uint16_t m68k_rd16(Xmen *g, uint32_t a)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    u8 *p = celda(g, a);
    /* La lectura del vector de una IRQ (0x6C o 0x74): es el punto que se mide contra MAME */
    if (g->al_leer_vector && (a == 0x6Cu || a == 0x74u)) g->al_leer_vector(g, (int)(a - 0x60u) / 4);
    if (p) return be16(p);
    return leer_observado(g, a, 2);
}

/* El registro de control: la EEPROM, y las líneas de lectura de las ROM de gráficos */
static void control(Xmen *g, u16 v, u16 mascara)
{
    const u16 antes = g->control;
    g->control = (u16)((g->control & ~mascara) | (v & mascara));
    if (mascara & 0x00FFu) {
        er5911_di(&g->ee, (v >> 2) & 1);
        er5911_cs(&g->ee, (v >> 4) & 1, g->cyc);
        const int escribia = er5911_escribiendo(&g->ee);
        er5911_clk(&g->ee, (v >> 3) & 1, g->cyc);
        if (!escribia && er5911_escribiendo(&g->ee)) g->ee_listo_en = g->cyc + XM_EE_ESCRITURA;
    }
    if (mascara & 0xFF00u) {
        g->k052109.rmrd = (u8)((v >> 8) & 1);
        g->k053247.objcha = (u8)((v >> 9) & 1);
        /* el bit 10 pide la IRQ del Z80 en su flanco de subida */
        if (~antes & g->control & 0x0400u) xmen_sonido_aviso(g, XM_AVISO_IRQ, 0);
        /* el bit 11 a 0 calla la salida */
        if ((antes ^ g->control) & 0x0800u) xmen_sonido_aviso(g, XM_AVISO_MUDO, !(g->control & 0x0800u));
    }
}

/* Lo que se escribe en la E/S, con la máscara del bus: 0xFFFF una palabra, 0xFF00 el byte par y 0x00FF el impar */
static void escribir_es(Xmen *g, uint32_t a, u16 v, u16 mascara)
{
    uint32_t dir = a & ~1u;
    if (dir - XM_TILES_BASE < XM_TILES_VENTANA) {   /* el K052109 solo está en el byte bajo */
        if (!(mascara & 0x00FFu)) return;
        uint16_t off = (uint16_t)((dir - XM_TILES_BASE) >> 1);
        k052109_write(&g->k052109, off, (u8)v);
        if (off == 0x1D00u && xmen_oraculo_activo) xmen_oraculo_escritura(g, dir, v, 0x00FFu);
        return;
    }
    if (xmen_oraculo_activo && dir != 0x10A000u) xmen_oraculo_escritura(g, dir, v, mascara);
    if (dir - 0x108020u < 8u) {                     /* K053246: cada byte es un registro */
        int off = (int)(dir - 0x108020u);
        if (mascara & 0xFF00u) k053246_write(&g->k053247, off, (u8)(v >> 8));
        if (mascara & 0x00FFu) k053246_write(&g->k053247, off + 1, (u8)v);
        return;
    }
    if (dir - 0x108060u < 0x20u) {                  /* K053251: un registro por palabra, en el byte bajo */
        if (mascara & 0x00FFu) k053251_write(&g->k053251, (int)((dir - 0x108060u) >> 1), (u8)v);
        return;
    }
    switch (dir) {
    case 0x108000: control(g, v, mascara); return;
    /* K054321 (bytes impares): canales, volumen y latches */
    case 0x108040: case 0x108044: case 0x108046: case 0x108048: case 0x10804C: case 0x10804E:
        if (mascara & 0x00FFu) xmen_sonido_aviso(g, (int)((dir - 0x108040u) >> 1), (u8)v);
        return;
    case 0x10A000: xmen_perro(g); return;
    default: sin_dispositivo(g, a); return;
    }
}

void m68k_wr8(Xmen *g, uint32_t a, uint8_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < XM_ROM_TAM) return;                /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (p) { *p = v; anotar_paleta(g, a); return; }
    escribir_es(g, a, (u16)((a & 1) ? v : v << 8), (u16)((a & 1) ? 0x00FFu : 0xFF00u));
}

void m68k_wr16(Xmen *g, uint32_t a, uint16_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < XM_ROM_TAM) return;                /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (p) { p[0] = (u8)(v >> 8); p[1] = (u8)v; anotar_paleta(g, a); return; }
    escribir_es(g, a, v, 0xFFFFu);
}

/* Sin ciclos, sin cuenta y sin efectos: lo usa el núcleo al salir del código generado y la placa para ver el código que sigue */
uint16_t m68k_peek16(Xmen *g, uint32_t a)
{
    u8 *p = celda(g, a & 0xFFFFFFu);
    return p ? be16(p) : 0;
}

/* Instrucción RESET: en este arcade no hay un periférico que deba reiniciarse aquí (como en MAME) */
void m68k_reset_line(Xmen *g) { (void)g; }
