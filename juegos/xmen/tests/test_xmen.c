/*
 * Pruebas de X-Men sin ROM de ningún juego: el armado de las regiones, la lista de sets, los errores del cargador, el bus de la
 * placa (ROM, RAM, paleta, sprites, K052109, puertos, EEPROM y lo que no tiene dispositivo), el 68000 corriendo sobre ese bus,
 * la placa (cuadro, IRQ y perro guardián) y el vídeo con gráficos inventados. Las pruebas con tus ROM (los 11 sets y las
 * imágenes, contra MAME) están en test_xmen.py.
 *
 *   clang -std=c99 -Wall -Wextra -I ../src -I ../../../nucleos/m68k -I ../../../nucleos/m68k_irq -I ../../../nucleos/er5911 \
 *         -I ../../../nucleos/k052109 -I ../../../nucleos/k053247 -I ../../../nucleos/k053251 -I ../../../nucleos/sha1 \
 *         -I ../../../nucleos/crc32 -I ../../../nucleos/png -I ../../../nucleos/ym2151 -I ../../../nucleos/z80 \
 *         -I ../../../nucleos/k054321 -I ../../../nucleos/k054539 -I ../../../nucleos/remuestreo -o test_xmen test_xmen.c ../src/xmen_load.c ../src/xmen_bus.c \
 *         ../src/xmen_placa.c ../src/xmen_oraculo.c ../src/xmen_video.c ../../../nucleos/png/png.c ../../../nucleos/m68k/m68k.c ../../../nucleos/m68k_irq/m68k_irq.c \
 *         ../../../nucleos/er5911/eeprom_er5911.c ../../../nucleos/k052109/k052109.c ../../../nucleos/k053247/k053247.c \
 *         ../../../nucleos/k053251/k053251.c ../../../nucleos/sha1/sha1.c ../../../nucleos/crc32/crc32.c ../src/xmen_sonido.c \
 *         ../../../nucleos/ym2151/opm.c ../../../nucleos/ym2151/opm_temporizadores.c ../../../nucleos/z80/z80.c \
 *         ../../../nucleos/k054321/k321.c ../../../nucleos/k054539/k539.c ../../../nucleos/remuestreo/lofi.c \
 *         && ./test_xmen CARPETA_TEMPORAL
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bus.h"
#include "xmen_load.h"
#include "xmen_placa.h"
#include "xmen_video.h"

static Xmen g;     /* 9 MB: no cabe en la pila */

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

static void w16(u32 a, u16 v) { g.rom[a] = (u8)(v >> 8); g.rom[a + 1] = (u8)v; }
static void w32(u32 a, u32 v) { w16(a, (u16)(v >> 16)); w16(a + 2, (u16)v); }

static void t_regiones(void)
{
    static u8 par[0x100], impar[0x100], dst[0x200];
    for (int i = 0; i < 0x100; i++) { par[i] = (u8)(i * 7 + 1); impar[i] = (u8)(i * 7 + 62); }
    xmen_entrelazar(dst, par, impar, 0x100);
    CHECK(dst[0] == par[0] && dst[1] == impar[0] && dst[2] == par[1] && dst[0x1FF] == impar[0xFF],
          "el primer archivo aporta los bytes pares y el segundo los impares");

    memset(dst, 0, sizeof dst);
    xmen_entrelazar_palabras(dst, par, 8, 8, 2);
    CHECK(dst[0] == 0 && dst[1] == 0 && dst[2] == par[0] && dst[3] == par[1] && dst[4] == 0 && dst[10] == par[2] &&
              dst[11] == par[3] && dst[26] == par[6],
          "cada archivo aporta palabras de 2 bytes en su lugar del grupo");
}

static void t_sets_y_errores(const char *carpeta)
{
    static const char *const esperados[] = { "xmen", "xmen2pa", "xmen2pe", "xmen2pj", "xmen2pu", "xmena", "xmenaa", "xmenj",
                                             "xmenja", "xmenu", "xmenua" };
    CHECK(xmen_num_sets() == 11, "son 11 sets, no %d", xmen_num_sets());
    for (int i = 0; i < 11; i++) {
        const char *n = xmen_nombre_de_set(i);
        CHECK(n && strcmp(n, esperados[i]) == 0, "set %d: %s, no %s", i, n ? n : "(NULL)", esperados[i]);
    }
    CHECK(xmen_nombre_de_set(-1) == NULL && xmen_nombre_de_set(11) == NULL, "fuera de rango no hay set");

    char err[512] = "";
    CHECK(xmen_cargar_set(&g, carpeta, "xmen6p", err, sizeof err) == 1 && strstr(err, "set desconocido: xmen6p"),
          "los de 6 jugadores no son un set: «%s»", err);
    memset(g.rom, 0x55, sizeof g.rom);
    err[0] = 0;
    CHECK(xmen_cargar_set(&g, "no_existe", "xmen", err, sizeof err) == 1 && strstr(err, "no se pudo abrir"),
          "sin carpeta: «%s»", err);
    CHECK(g.rom[0] == 0x55 && g.rom[XM_ROM_TAM - 1] == 0x55, "y no se toca la ROM que hubiera");
}

static void t_imagen(const char *carpeta)
{
    char ruta[1024], err[512] = "";
    snprintf(ruta, sizeof ruta, "%s/imagen.bin", carpeta);
    static const u8 ocho[9] = { 1, 2, 3, 4, 5, 6, 7, 8, 9 };

    FILE *f = fopen(ruta, "wb");
    CHECK(f != NULL, "no se pudo escribir %s", ruta);
    if (!f) return;
    fwrite(ocho, 1, 8, f);
    fclose(f);
    memset(&g, 0xAA, sizeof g);
    CHECK(xmen_cargar_imagen(&g, ruta, err, sizeof err) == 0, "imagen de 8 bytes: «%s»", err);
    CHECK(g.rom[0] == 1 && g.rom[7] == 8 && g.rom[8] == 0 && g.zrom[0] == 0 && g.pcm[XM_PCM_TAM - 1] == 0,
          "la imagen va al principio y lo demás queda en 0");
    CHECK(g.nv_fabrica[0] == 0xFF && g.nv_fabrica[XM_NV_TAM - 1] == 0xFF, "con la EEPROM borrada");

    f = fopen(ruta, "wb");
    if (!f) return;
    fwrite(ocho, 1, 7, f);
    fclose(f);
    CHECK(xmen_cargar_imagen(&g, ruta, err, sizeof err) == 1 && strstr(err, "de 8 a"), "7 bytes no llegan: «%s»", err);
    CHECK(xmen_cargar_imagen(&g, "no_existe", err, sizeof err) == 1 && strstr(err, "no se pudo abrir"), "sin archivo: «%s»", err);
    remove(ruta);
}

static void t_bus(void)
{
    const char *mal = bus_error(&m68k_mapa);
    CHECK(!mal, "el mapa: %s", mal);
    memset(&g, 0, sizeof g);
    xmen_puertos_en_reposo(&g);
    w16(0, 0x1234);
    w16(XM_ROM_TAM - 2, 0xBEEF);

    g.cyc = 0;
    CHECK(m68k_fetch(&g, 0) == 0x1234 && g.cyc == 4, "buscar una instrucción cuesta 4 ciclos");
    CHECK(m68k_rd16(&g, XM_ROM_TAM - 2) == 0xBEEF && g.cyc == 8, "leer la última palabra de la ROM");
    CHECK(m68k_rd8(&g, 0) == 0x12 && m68k_rd8(&g, 1) == 0x34 && g.cyc == 16, "y byte a byte");
    CHECK(m68k_rd16(&g, 0x1000000) == 0x1234, "el bus es de 24 bits");

    m68k_wr16(&g, 0, 0xFFFF);
    m68k_wr8(&g, 1, 0xFF);
    CHECK(g.rom[0] == 0x12 && g.rom[1] == 0x34, "la ROM no se escribe");
    CHECK(g.unmapped == 0, "y escribir en ella no cuenta como sin dispositivo");

    static const struct { u32 base, tam; const char *nombre; } mem[] = {
        { XM_RAM_BASE, XM_RAM_TAM, "RAM" }, { XM_SPR_BASE, XM_SPR_TAM, "sprites" },
        { XM_RAM2_BASE, XM_RAM2_TAM, "RAM de 0x101000" }, { XM_PAL_BASE, XM_PAL_TAM, "paleta" },
    };
    for (size_t i = 0; i < sizeof mem / sizeof mem[0]; i++) {
        m68k_wr16(&g, mem[i].base, (u16)(0xA500 + i));
        m68k_wr8(&g, mem[i].base + mem[i].tam - 1, (u8)(0x70 + i));
        CHECK(m68k_rd16(&g, mem[i].base) == 0xA500 + i && m68k_rd8(&g, mem[i].base + mem[i].tam - 1) == 0x70 + i, "%s: %04x",
              mem[i].nombre, m68k_rd16(&g, mem[i].base));
    }
    CHECK(g.unmapped == 0, "sin contarlo");

    /* El K052109: solo el byte bajo (dirección impar) */
    m68k_wr16(&g, XM_TILES_BASE + 0x20, 0x1234);
    CHECK(g.k052109.ram[0x10] == 0x34 && m68k_rd16(&g, XM_TILES_BASE + 0x20) == 0x0034, "una palabra guarda el byte bajo");
    CHECK(m68k_rd8(&g, XM_TILES_BASE + 0x21) == 0x34 && m68k_rd8(&g, XM_TILES_BASE + 0x20) == 0, "el par se lee como 0");
    m68k_wr8(&g, XM_TILES_BASE + 0x24, 0xAB);
    CHECK(g.k052109.ram[0x12] == 0, "un byte par no escribe");
    m68k_wr8(&g, XM_TILES_BASE + XM_TILES_VENTANA - 1, 0xCD);
    CHECK(g.k052109.ram[sizeof g.k052109.ram - 1] == 0xCD && g.unmapped == 0, "la ventana acaba en 0x197FFF");

    static const u32 huecos[] = { 0x105000, 0x10C000, 0x114000, 0x180000, 0x18BFFE, 0x198000, 0x200000, 0xFFFFFE };
    for (size_t i = 0; i < sizeof huecos / sizeof huecos[0]; i++) {
        u32 antes = g.unmapped;
        CHECK(m68k_rd16(&g, huecos[i]) == 0 && m68k_rd8(&g, huecos[i]) == 0 && m68k_fetch(&g, huecos[i]) == 0,
              "%06x sin dispositivo se lee como 0", (unsigned)huecos[i]);
        CHECK(g.unmapped == antes + 3 && g.ult_sin_dispositivo == huecos[i], "y se cuenta (%06x)", (unsigned)huecos[i]);
        m68k_wr16(&g, huecos[i], 0x1234);
        m68k_wr8(&g, huecos[i], 0x56);
        CHECK(g.unmapped == antes + 5, "las escrituras también (%06x)", (unsigned)huecos[i]);
    }
    /* Lo que solo se escribe se lee como 0 */
    static const u32 escritura[] = { 0x108000, 0x108020, 0x108040, 0x108060 };
    for (size_t i = 0; i < sizeof escritura / sizeof escritura[0]; i++)
        CHECK(m68k_rd16(&g, escritura[i]) == 0, "%06x se lee como 0", (unsigned)escritura[i]);

    g.cyc = 0;
    g.unmapped = 0;
    CHECK(m68k_peek16(&g, XM_RAM_BASE) == 0xA500 && m68k_peek16(&g, 0x10A000) == 0 && g.cyc == 0 && g.unmapped == 0,
          "mirar la memoria no cuesta ciclos, no toca la E/S ni cuenta");
}

static void t_es(void)
{
    memset(&g, 0, sizeof g);
    xmen_puertos_en_reposo(&g);
    er5911_init(&g.ee, NULL);
    CHECK(m68k_rd16(&g, 0x10A000) == 0xFFFF && m68k_rd16(&g, 0x10A002) == 0xFFFF && m68k_rd16(&g, 0x10A004) == 0xFFFF,
          "en reposo todos los puertos dan 1");
    g.p1p3 = 0x1234;
    CHECK(m68k_rd16(&g, 0x10A002) == 0x1234 && m68k_rd8(&g, 0x10A002) == 0x12 && m68k_rd8(&g, 0x10A003) == 0x34, "byte a byte");

    xmen_sonido_encender(&g);                    /* con la ROM a cero, el Z80 solo hace NOP */
    g.son.k321.latch[2] = 0x5A;
    CHECK(m68k_rd16(&g, 0x108054) == 0x005A && m68k_rd8(&g, 0x108055) == 0x5A, "el latch del Z80, en el byte bajo");
    m68k_wr16(&g, 0x10804C, 0xAB12);
    m68k_wr8(&g, 0x10804F, 0x34);
    xmen_sonido_hasta(&g, 1000);                 /* los avisos del 68000 se aplican cuando el Z80 llega a su instante */
    CHECK(g.son.k321.latch[0] == 0x12 && g.son.k321.latch[1] == 0x34, "los latches hacia el Z80, en el byte bajo");
    m68k_wr8(&g, 0x10804C, 0x77);
    xmen_sonido_hasta(&g, 2000);
    CHECK(g.son.k321.latch[0] == 0x12, "un byte en la dirección par no llega");

    m68k_wr16(&g, 0x108000, 0x1234);
    CHECK(g.control == 0x1234, "el registro de control");
    m68k_wr16(&g, 0x108000, 0x0300);
    CHECK(g.k052109.rmrd == 1 && g.k053247.objcha == 1, "el byte alto abre las ROM de gráficos");
    m68k_wr8(&g, 0x108000, 0x00);
    CHECK(g.k052109.rmrd == 0 && g.k053247.objcha == 0 && g.control == 0x0000, "y las cierra");

    m68k_wr8(&g, 0x18FA01, 0x04);
    CHECK(g.k052109.irq_enable == 1, "el registro 0x1D00 del K052109 habilita las IRQ");

    m68k_wr16(&g, 0x108020, 0x1122);
    m68k_wr8(&g, 0x108027, 0x88);
    CHECK(g.k053247.regs[0] == 0x11 && g.k053247.regs[1] == 0x22 && g.k053247.regs[7] == 0x88 && g.k053247.regs[6] == 0,
          "K053246: cada byte es un registro");
    m68k_wr16(&g, 0x108062, 0xFFC5);
    CHECK(g.k053251.regs[1] == 0x05, "K053251: un registro por palabra, los 6 bits bajos: %02x", g.k053251.regs[1]);
    CHECK(g.unmapped == 0, "todo tiene dispositivo");
}

/* El vídeo: los tiles de X-Men, la lectura de la ROM de tiles, la paleta sin escribir y un sprite */
static void t_video(void)
{
    uint32_t codigo;
    int colsel;
    xmen_tile(0, 3, 0xA7, 0x5C, &codigo, &colsel);
    CHECK(codigo == 0x5C && colsel == 0xA, "capa FIX: el color son los bits 4-7: %x %x", (unsigned)codigo, colsel);
    xmen_tile(1, 3, 0xA7, 0x5C, &codigo, &colsel);
    CHECK(codigo == 0x5C && colsel == 0x9, "capas A y B: los bits 2-6: %x %x", (unsigned)codigo, colsel);

    memset(&g, 0, sizeof g);
    static u8 tiles[0x100000], sprites[0x10000];
    g.k052109.rom = tiles;
    g.k052109.rom_mask = sizeof tiles - 1;
    g.k053247.rom = sprites;
    g.k053247.rom_mask = sizeof sprites - 1;
    tiles[((0x0200 | 0x07) << 5) + 3] = 0x9C;
    m68k_wr16(&g, 0x108000, 0x0100);                /* RMRD */
    m68k_wr8(&g, XM_TILES_BASE + 0x1E00 * 2 + 1, 0x02);
    CHECK(m68k_rd8(&g, XM_TILES_BASE + (0x07 << 5 | 3) * 2 + 1) == 0x9C, "con RMRD el sub-banco es el byte alto del código");
    m68k_wr16(&g, 0x108000, 0x0000);

    static u8 rgb[XM_ANCHO * XM_ALTO * 3];
    xmen_video_dibujar(&g, rgb);
    CHECK(rgb[0] == 0xFF && rgb[1] == 0 && rgb[2] == 0, "el fondo sin paleta es la pluma 1 como en MAME: %d %d %d", rgb[0],
          rgb[1], rgb[2]);
    m68k_wr16(&g, XM_PAL_BASE + 2, 0x03E0);
    CHECK(g.pal_escrita[1] == 1 && g.pal_escrita[0] == 0, "se anota la entrada escrita");
    m68k_wr8(&g, XM_PAL_BASE + 5, 0x1F);
    CHECK(g.pal_escrita[2] == 1, "también con un byte");
    xmen_video_dibujar(&g, rgb);
    CHECK(rgb[0] == 0 && rgb[1] == 0xFF && rgb[2] == 0, "y ya se ve su color: %d %d %d", rgb[0], rgb[1], rgb[2]);

    /* Un sprite de 16x16 con orden 0 (el DMA de Simpsons lo quitaría) en la esquina (10, 10) de la imagen */
    memset(sprites, 0x22, 128);                     /* el tile 0 entero con la pluma 2 */
    static const u16 s[7] = { 0x8000, 0, 992, 69, 0x40, 0x40, 0x0001 };
    for (int i = 0; i < 7; i++) m68k_wr16(&g, XM_SPR_BASE + (u32)i * 2, s[i]);
    m68k_wr16(&g, XM_PAL_BASE + (16 + 2) * 2, 0x001F);
    xmen_video_dibujar(&g, rgb);
    const u8 *p = rgb + (10 * XM_ANCHO + 10) * 3, *q = rgb + (25 * XM_ANCHO + 25) * 3, *f = rgb + (26 * XM_ANCHO + 26) * 3;
    CHECK(p[0] == 0xFF && p[1] == 0 && q[0] == 0xFF, "el sprite en (10, 10): %d %d %d", p[0], p[1], p[2]);
    CHECK(f[1] == 0xFF && rgb[(9 * XM_ANCHO + 9) * 3 + 1] == 0xFF, "y nada fuera");
}

/* La EEPROM por el registro de control: DI, CLK y CS en los bits 2, 3 y 4, y DO en el bit 6 de 0x10A004 */
static void linea_ee(int cs, int clk, int di) { m68k_wr16(&g, 0x108000, (u16)(cs << 4 | clk << 3 | di << 2)); }
static void pulso(int di) { linea_ee(1, 0, di); linea_ee(1, 1, di); linea_ee(1, 0, di); }
static int leer_ee(unsigned dir)
{
    linea_ee(0, 0, 0);
    linea_ee(1, 0, 0);
    pulso(1);                                   /* bit de inicio */
    unsigned v = (2u << 9) | dir;               /* READ y la dirección, el bit alto primero */
    for (int b = 10; b >= 0; b--) pulso((int)((v >> b) & 1u));
    int r = 0;
    for (int i = 0; i < 8; i++) { pulso(1); r = r << 1 | ((m68k_rd16(&g, 0x10A004) >> 6) & 1); }
    linea_ee(0, 0, 0);
    return r;
}

static void t_eeprom(void)
{
    memset(&g, 0, sizeof g);
    xmen_puertos_en_reposo(&g);
    u8 imagen[XM_NV_TAM];
    for (unsigned i = 0; i < XM_NV_TAM; i++) imagen[i] = (u8)(i ^ 0x5A);
    er5911_init(&g.ee, imagen);
    CHECK(leer_ee(0) == 0x5A && leer_ee(5) == (5 ^ 0x5A) && leer_ee(127) == (127 ^ 0x5A), "la EEPROM se lee por el bus");
    CHECK(g.unmapped == 0, "sin nada sin dispositivo");
}

/* El 68000 sobre este bus: reset, un ADDQ en la RAM y lo que no tiene dispositivo */
static void t_cpu(void)
{
    memset(&g, 0, sizeof g);
    xmen_puertos_en_reposo(&g);
    w32(0, XM_RAM_BASE + XM_RAM_TAM);        /* SSP */
    w32(4, 0x200);                           /* PC */
    w16(0x200, 0x7000);                      /* moveq #0,d0 */
    w16(0x202, 0x5280);                      /* addq.l #1,d0 */
    w16(0x204, 0x33C0);                      /* move.w d0,$110000.l */
    w32(0x206, XM_RAM_BASE);
    w16(0x20A, 0x3239);                      /* move.w $114000.l,d1 (sin dispositivo) */
    w32(0x20C, 0x114000);
    w16(0x210, 0x4E72);                      /* stop #$2700 */
    w16(0x212, 0x2700);
    m68k_reset(&g);
    CHECK(g.cpu.a[7] == XM_RAM_BASE + XM_RAM_TAM && g.cpu.pc == 0x200, "reset: SSP y PC de los vectores");
    for (int i = 0; i < 6 && !g.cpu.stopped; i++) m68k_step(&g);
    CHECK(g.cpu.stopped, "el programa llega al STOP");
    CHECK(g.ram[1] == 1 && (g.cpu.d[1] & 0xFFFF) == 0, "escribió en la RAM y leyó 0 sin dispositivo");
    CHECK(g.unmapped == 1, "una lectura sin dispositivo: %u", (unsigned)g.unmapped);
}

/* Un programa que habilita (o no) las IRQ del K052109 y espera en STOP */
static void programa_irq(u16 habilitar)
{
    memset(&g, 0, sizeof g);
    w32(0, XM_RAM_BASE + XM_RAM_TAM);
    w32(4, 0x200);
    w32(0x6C, 0x300);                        /* IRQ 3 */
    w32(0x74, 0x300);                        /* IRQ 5 */
    w16(0x200, 0x13FC);                      /* move.b #n,$18fa01.l */
    w16(0x202, habilitar);
    w32(0x204, 0x18FA01);
    w16(0x208, 0x4E72);                      /* stop #$2000 */
    w16(0x20A, 0x2000);
    w16(0x20C, 0x60FA);                      /* bra al stop */
    w16(0x300, 0x4E73);                      /* rte */
    xmen_encender(&g, NULL);
}

static void t_irq(void)
{
    CHECK(xmen_ciclo_de(0, 0) == 0 && xmen_ciclo_de(1, 0) == 270335, "el fotograma dura 270336 ciclos");

    programa_irq(4);
    for (int i = 0; i < 3; i++) xmen_cuadro(&g);
    CHECK(g.irq_por_nivel[3] == 2 && g.irq_por_nivel[5] == 3, "IRQ 3 en cada vblank y 5 en la línea 0: %u y %u",
          (unsigned)g.irq_por_nivel[3], (unsigned)g.irq_por_nivel[5]);

    programa_irq(0);
    for (int i = 0; i < 3; i++) xmen_cuadro(&g);
    CHECK(g.irq_por_nivel[3] == 0 && g.irq_por_nivel[5] == 0, "sin habilitarlas no llega ninguna");
}

static void t_perro(void)
{
    for (int tocar = 0; tocar <= 1; tocar++) {
        memset(&g, 0, sizeof g);
        w32(0, XM_RAM_BASE + XM_RAM_TAM);
        w32(4, 0x200);
        w16(0x200, 0x4A79);                  /* tst.w $110000.l */
        w32(0x202, XM_RAM_BASE);
        w16(0x206, 0x660E);                  /* bne.s al bucle */
        w16(0x208, 0x33FC);                  /* move.w #1,$110000.l */
        w16(0x20A, 1);
        w32(0x20C, XM_RAM_BASE);
        w16(0x210, 0x33C0);                  /* move.w d0,$10a000.l */
        w32(0x212, 0x10A000);
        w16(0x216, 0x60FE);                  /* bra.s al mismo sitio */
        xmen_encender(&g, NULL);
        if (!tocar) g.ram[1] = 1;            /* con la marca puesta se salta el toque */
        for (int i = 0; i < 400; i++) xmen_cuadro(&g);
        CHECK(g.wd_reinicios == (u32)tocar, "tocar %d: %u reinicios", tocar, (unsigned)g.wd_reinicios);
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "uso: test_xmen CARPETA_TEMPORAL\n"); return 2; }
    t_regiones();
    t_sets_y_errores(argv[1]);
    t_imagen(argv[1]);
    t_bus();
    t_es();
    t_video();
    t_eeprom();
    t_cpu();
    t_irq();
    t_perro();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
