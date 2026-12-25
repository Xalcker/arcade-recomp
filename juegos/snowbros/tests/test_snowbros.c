/*
 * Pruebas de G1 y G2 de Snow Bros sin ROM de ningún juego: el entrelazado del programa del 68000, la lista de sets, los errores
 * del cargador, el bus de la placa (ROM, RAM, paleta, sprites, E/S y lo que no tiene dispositivo), el 68000 corriendo sobre
 * ese bus, la placa (las tres IRQ de cada cuadro, sus reconocimientos, el perro guardián y el volcado del oráculo), el
 * sonido y el estado guardado. Las
 * pruebas con tus ROM (los 6 sets, la ROM del 68000 y los volcados contra MAME) están en test_snowbros.py.
 *
 *   clang -std=c99 -Wall -Wextra -I ../src -I ../../../nucleos/m68k -I ../../../nucleos/m68k_irq -I ../../../nucleos/sha1 \
 *         -I ../../../nucleos/crc32 -o test_snowbros test_snowbros.c ../src/snowbros_load.c ../src/snowbros_bus.c \
 *         ../src/snowbros_placa.c ../src/snowbros_oraculo.c ../../../nucleos/m68k/m68k.c ../../../nucleos/m68k_irq/m68k_irq.c \
 *         ../../../nucleos/sha1/sha1.c ../../../nucleos/crc32/crc32.c && ./test_snowbros CARPETA_TEMPORAL
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bus.h"
#include "snowbros_estado.h"
#include "snowbros_load.h"
#include "snowbros_oraculo.h"
#include "snowbros_placa.h"
#include "snowbros_sonido.h"
#include "snowbros_video.h"

static Snowbros g;     /* 600 KB: no cabe en la pila */

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

static void w16(u32 a, u16 v) { g.rom[a] = (u8)(v >> 8); g.rom[a + 1] = (u8)v; }
static void w32(u32 a, u32 v) { w16(a, (u16)(v >> 16)); w16(a + 2, (u16)v); }
static u16 ram16(u32 a) { return (u16)(g.ram[a - SB_RAM_BASE] << 8 | g.ram[a - SB_RAM_BASE + 1]); }

static u8 mitad[2][0x20000];

static void t_entrelazar(void)
{
    for (int k = 0; k < 2; k++)
        for (size_t i = 0; i < 0x20000; i++) mitad[k][i] = (u8)(i * 7 + (size_t)k * 61 + 1);
    memset(g.rom, 0xAA, sizeof g.rom);
    snowbros_entrelazar(&g, mitad[0], mitad[1]);
    CHECK(g.rom[0] == mitad[0][0] && g.rom[1] == mitad[1][0] && g.rom[2] == mitad[0][1] && g.rom[3] == mitad[1][1],
          "el primer archivo aporta los bytes pares y el segundo los impares");
    CHECK(g.rom[0x3FFFE] == mitad[0][0x1FFFF] && g.rom[0x3FFFF] == mitad[1][0x1FFFF], "y la ROM acaba en 0x03FFFF");
}

static void t_sets_y_errores(const char *carpeta)
{
    static const char *const esperados[] = { "snowbros", "snowbrosa", "snowbrosb", "snowbrosc", "snowbrosd", "snowbrosj" };
    CHECK(snowbros_num_sets() == 6, "son 6 sets, no %d", snowbros_num_sets());
    for (int i = 0; i < 6; i++) {
        const char *n = snowbros_nombre_de_set(i);
        CHECK(n && strcmp(n, esperados[i]) == 0, "set %d: %s, no %s", i, n ? n : "(NULL)", esperados[i]);
    }
    CHECK(snowbros_nombre_de_set(-1) == NULL && snowbros_nombre_de_set(6) == NULL, "fuera de rango no hay set");

    char err[512] = "";
    CHECK(snowbros_cargar_set(&g, carpeta, "snowbroswb", err, sizeof err) == 1 && strstr(err, "set desconocido: snowbroswb"),
          "el bootleg no es un set: «%s»", err);
    memset(g.rom, 0x55, sizeof g.rom);
    err[0] = 0;
    CHECK(snowbros_cargar_set(&g, "no_existe", "snowbros", err, sizeof err) == 1 && strstr(err, "no se pudo abrir"),
          "sin carpeta: «%s»", err);
    CHECK(g.rom[0] == 0x55 && g.rom[0x3FFFF] == 0x55, "y no se toca la ROM que hubiera");
}

/* Escribe una imagen y la carga */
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
    CHECK(snowbros_cargar_imagen(&g, ruta, err, sizeof err) == 0, "imagen de 8 bytes: «%s»", err);
    CHECK(g.rom[0] == 1 && g.rom[7] == 8 && g.rom[8] == 0 && g.zrom[0] == 0 && g.gfx[SB_GFX_TAM - 1] == 0,
          "la imagen va al principio y lo demás queda en 0");
    CHECK(g.dip_a == 0xFE && g.dip_b == 0xFF, "con los DIP de fábrica: %02x %02x", g.dip_a, g.dip_b);

    f = fopen(ruta, "wb");
    if (!f) return;
    fwrite(ocho, 1, 7, f);
    fclose(f);
    CHECK(snowbros_cargar_imagen(&g, ruta, err, sizeof err) == 1 && strstr(err, "de 8 a"), "7 bytes no llegan: «%s»", err);
    CHECK(snowbros_cargar_imagen(&g, "no_existe", err, sizeof err) == 1 && strstr(err, "no se pudo abrir"), "sin archivo: «%s»", err);
    remove(ruta);
}

static void t_bus(void)
{
    const char *mal = bus_error(&m68k_mapa);
    CHECK(!mal, "el mapa: %s", mal);
    memset(&g, 0, sizeof g);
    w16(0, 0x1234);
    w16(SB_ROM_TAM - 2, 0xBEEF);

    g.cyc = 0;
    CHECK(m68k_fetch(&g, 0) == 0x1234 && g.cyc == 4, "buscar una instrucción cuesta 4 ciclos");
    CHECK(m68k_rd16(&g, SB_ROM_TAM - 2) == 0xBEEF && g.cyc == 8, "leer la última palabra de la ROM");
    CHECK(m68k_rd8(&g, 0) == 0x12 && m68k_rd8(&g, 1) == 0x34 && g.cyc == 16, "y byte a byte");
    CHECK(m68k_rd16(&g, 0x1000000) == 0x1234, "el bus es de 24 bits");

    m68k_wr16(&g, 0, 0xFFFF);
    m68k_wr8(&g, 1, 0xFF);
    CHECK(g.rom[0] == 0x12 && g.rom[1] == 0x34, "la ROM no se escribe");
    CHECK(g.unmapped == 0, "y escribir en ella no cuenta como sin dispositivo");

    m68k_wr16(&g, SB_RAM_BASE, 0xA55A);
    m68k_wr8(&g, SB_RAM_BASE + SB_RAM_TAM - 1, 0x7E);
    CHECK(m68k_rd16(&g, SB_RAM_BASE) == 0xA55A && m68k_rd8(&g, SB_RAM_BASE + SB_RAM_TAM - 1) == 0x7E, "la RAM, 16 KB en 0x100000");
    m68k_wr16(&g, SB_PAL_BASE, 0x1234);
    m68k_wr8(&g, SB_PAL_BASE + SB_PAL_TAM - 1, 0x56);
    CHECK(m68k_rd16(&g, SB_PAL_BASE) == 0x1234 && m68k_rd8(&g, SB_PAL_BASE + SB_PAL_TAM - 1) == 0x56, "la paleta, 512 bytes en 0x600000");
    CHECK(g.unmapped == 0, "sin contarlo");

    static const u32 huecos[] = { 0x040000, 0x080000, 0x104000, 0x600200, 0xC00000, 0xFFFFFE };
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
    static const u32 escritura[] = { 0x200000, 0x400000, 0x500006, 0x800000, 0x900000, 0xA00000 };
    for (size_t i = 0; i < sizeof escritura / sizeof escritura[0]; i++)
        CHECK(m68k_rd16(&g, escritura[i]) == 0, "%06x se lee como 0", (unsigned)escritura[i]);

    g.cyc = 0;
    g.unmapped = 0;
    CHECK(m68k_peek16(&g, SB_RAM_BASE) == 0xA55A && m68k_peek16(&g, 0x500000) == 0 && g.cyc == 0 && g.unmapped == 0,
          "mirar la memoria no cuesta ciclos, no toca la E/S ni cuenta");
}

static void t_es(void)
{
    memset(&g, 0, sizeof g);
    snowbros_sonido_encender(&g);
    g.dip_a = 0xFE;
    g.dip_b = 0xFF;
    CHECK(m68k_rd16(&g, 0x500000) == 0x7FFE && m68k_rd16(&g, 0x500002) == 0x7FFF && m68k_rd16(&g, 0x500004) == 0xFF00,
          "en reposo: %04x %04x %04x", m68k_rd16(&g, 0x500000), m68k_rd16(&g, 0x500002), m68k_rd16(&g, 0x500004));
    snowbros_entradas(&g, 0x51, 0x02, 0x05, 0x03);      /* P1: arriba, B1 y B3; P2: abajo; monedas 1 y 3; los dos start */
    CHECK(m68k_rd16(&g, 0x500000) == 0x2EFE, "P1 en los bits 8-14 de DSW1: %04x", m68k_rd16(&g, 0x500000));
    CHECK(m68k_rd16(&g, 0x500002) == 0x7DFF, "P2 en DSW2: %04x", m68k_rd16(&g, 0x500002));
    CHECK(m68k_rd16(&g, 0x500004) == 0xB800, "start 1 y 2 y monedas 1 y 3: %04x", m68k_rd16(&g, 0x500004));
    CHECK(m68k_rd8(&g, 0x500000) == 0x2E && m68k_rd8(&g, 0x500001) == 0xFE, "byte a byte");
    g.tilt = 1;
    g.monedas = 2;
    CHECK(m68k_rd16(&g, 0x500004) == 0xD400, "moneda 2 y tilt: %04x", m68k_rd16(&g, 0x500004));

    g.latch_68k = 0x5A;
    CHECK(m68k_rd16(&g, 0x300000) == 0x005A && m68k_rd8(&g, 0x300001) == 0x5A && m68k_rd8(&g, 0x300000) == 0,
          "el latch del Z80, en el byte bajo");
    m68k_wr16(&g, 0x300000, 0xAB12);
    CHECK(g.latch_z80 == 0x12, "hacia el Z80, el byte bajo de la palabra");
    m68k_wr8(&g, 0x300000, 0x77);
    CHECK(g.latch_z80 == 0x12, "un byte en la dirección par no llega");
    m68k_wr8(&g, 0x300001, 0x34);
    CHECK(g.latch_z80 == 0x34, "y en la impar sí");
    m68k_wr16(&g, 0x400000, 0x8000);
    CHECK(g.volteo == 0x80, "el volteo, el byte alto");

    /* La RAM de sprites guarda un byte por palabra y lo devuelve duplicado */
    m68k_wr16(&g, SB_SPR_BASE, 0x12AB);
    CHECK(g.spr[0] == 0xAB && m68k_rd16(&g, SB_SPR_BASE) == 0xABAB && m68k_rd8(&g, SB_SPR_BASE + 1) == 0xAB,
          "una palabra guarda el byte bajo");
    m68k_wr8(&g, SB_SPR_BASE + 2, 0x56);
    CHECK(g.spr[1] == 0x56 && m68k_rd16(&g, SB_SPR_BASE + 2) == 0x5656, "un byte par también se guarda");
    m68k_wr8(&g, SB_SPR_BASE + SB_SPR_VENTANA - 1, 0x78);
    CHECK(g.spr[SB_SPR_TAM - 1] == 0x78, "y la ventana acaba en 0x701FFF");

    g.irq_pend = (1 << 2) | (1 << 3) | (1 << 4);
    m68k_wr16(&g, 0x800000, 0);
    CHECK(g.irq_pend == ((1 << 2) | (1 << 3)), "0x800000 reconoce la de nivel 4: %02x", g.irq_pend);
    m68k_wr8(&g, 0x900001, 0);
    CHECK(g.irq_pend == (1 << 2), "0x900000, la de 3");
    m68k_wr8(&g, 0xA00000, 0);
    CHECK(g.irq_pend == 0, "0xA00000, la de 2");
}

/* El 68000 sobre este bus: reset, un bucle de ADDQ en la RAM y lo que no tiene dispositivo */
static void t_cpu(void)
{
    memset(&g, 0, sizeof g);
    w32(0, SB_RAM_BASE + SB_RAM_TAM - 2);   /* SSP */
    w32(4, 0x200);                          /* PC */
    w16(0x200, 0x7000);                     /* moveq #0,d0 */
    w16(0x202, 0x5280);                     /* addq.l #1,d0 */
    w16(0x204, 0x33C0);                     /* move.w d0,$100000.l */
    w32(0x206, SB_RAM_BASE);
    w16(0x20A, 0x3239);                     /* move.w $c00000.l,d1 (sin dispositivo) */
    w32(0x20C, 0xC00000);
    w16(0x210, 0x60F0);                     /* bra.s $202 */
    m68k_reset(&g);
    CHECK(g.cpu.pc == 0x200 && (g.cpu.a[7] & 0xFFFFFF) == SB_RAM_BASE + SB_RAM_TAM - 2 && g.cyc == 40,
          "reset: PC=%06X SSP=%06X ciclos=%llu", (unsigned)g.cpu.pc, (unsigned)g.cpu.a[7], (unsigned long long)g.cyc);
    for (int i = 0; i < 1 + 3 * 4; i++) m68k_step(&g);    /* moveq y tres vueltas del bucle */
    CHECK(ram16(SB_RAM_BASE) == 3, "el contador llega a 3: %u", (unsigned)ram16(SB_RAM_BASE));
    CHECK(g.unmapped == 3 && g.ult_sin_dispositivo == 0xC00000, "tres lecturas sin dispositivo: %u en %06x",
          (unsigned)g.unmapped, (unsigned)g.ult_sin_dispositivo);
    CHECK(!g.cpu.halted, "no se detiene");
}

/*
 * Un programa que enciende las IRQ y, en cada manejador, cuenta en la RAM, reconoce su línea y vuelve. El bucle principal no
 * hace nada. Con `perro` != 0, además toca el perro guardián en cada vuelta.
 */
static void programa_irq(int perro)
{
    memset(&g, 0, sizeof g);
    w32(0, SB_RAM_BASE + SB_RAM_TAM - 2);
    w32(4, 0x200);
    static const struct { u32 vector, manejador, ack, cuenta; } irq[3] = {
        { 0x68, 0x300, 0xA00000, SB_RAM_BASE + 0 }, { 0x6C, 0x320, 0x900000, SB_RAM_BASE + 2 },
        { 0x70, 0x340, 0x800000, SB_RAM_BASE + 4 } };
    for (int i = 0; i < 3; i++) {
        u32 h = irq[i].manejador;
        w32(irq[i].vector, h);
        w16(h, 0x5279); w32(h + 2, irq[i].cuenta);      /* addq.w #1,cuenta.l */
        w16(h + 6, 0x33C0); w32(h + 8, irq[i].ack);     /* move.w d0,ack.l */
        w16(h + 12, 0x4E73);                            /* rte */
    }
    w16(0x200, 0x46FC); w16(0x202, 0x2000);             /* move #$2000,sr */
    if (perro) {
        w16(0x204, 0x33C0); w32(0x206, 0x200000);       /* move.w d0,$200000.l */
        w16(0x20A, 0x60F8);                             /* bra.s $204 */
    } else {
        w16(0x204, 0x60FE);                             /* bra.s $204 */
    }
    g.dip_a = 0xFE;
    g.dip_b = 0xFF;
    snowbros_encender(&g);
}

static void t_irq(void)
{
    programa_irq(0);
    CHECK(g.cyc == 34 && g.cpu.pc == 0x200, "el reset deja el primer fetch en el ciclo 34: %llu", (unsigned long long)g.cyc);
    snowbros_cuadro(&g);                    /* el primer cuadro no tiene vblank: solo líneas 32 y 128 */
    CHECK(ram16(SB_RAM_BASE + 4) == 1 && ram16(SB_RAM_BASE + 2) == 1 && ram16(SB_RAM_BASE) == 0,
          "cuadro 0: una IRQ 4 y una 3 (%u, %u, %u)", ram16(SB_RAM_BASE + 4), ram16(SB_RAM_BASE + 2), ram16(SB_RAM_BASE));
    for (int i = 0; i < 9; i++) snowbros_cuadro(&g);
    CHECK(ram16(SB_RAM_BASE + 4) == 10 && ram16(SB_RAM_BASE + 2) == 10 && ram16(SB_RAM_BASE) == 9,
          "en 10 cuadros, 10 de nivel 4, 10 de 3 y 9 de 2: %u %u %u", ram16(SB_RAM_BASE + 4), ram16(SB_RAM_BASE + 2),
          ram16(SB_RAM_BASE));
    CHECK(g.cyc >= snowbros_ciclo_de(10, 0) && g.cyc < snowbros_ciclo_de(10, 0) + 200, "y para en el vblank: %llu",
          (unsigned long long)g.cyc);
    CHECK(snowbros_ciclo_de(0, 0) == 0 && snowbros_ciclo_de(23, 0) == 3199999,
          "23 cuadros son 0,4 s justos y MAME queda una pizca antes: %llu", (unsigned long long)snowbros_ciclo_de(23, 0));
    CHECK(snowbros_ciclo_de(206, 54) == 28689545, "la línea 32 del cuadro 206, redondeada hacia abajo: %llu",
          (unsigned long long)snowbros_ciclo_de(206, 54));
}

static void t_watchdog(void)
{
    programa_irq(0);                        /* nunca toca el perro: no se arma y no reinicia */
    for (int i = 0; i < 250; i++) snowbros_cuadro(&g);
    CHECK(g.wd_reinicios == 0, "sin un primer toque no reinicia: %u", (unsigned)g.wd_reinicios);

    programa_irq(1);                        /* lo toca sin parar: no reinicia */
    for (int i = 0; i < 250; i++) snowbros_cuadro(&g);
    CHECK(g.wd_reinicios == 0, "tocándolo no reinicia: %u", (unsigned)g.wd_reinicios);
    CHECK(g.wd_armado == 1, "y queda armado");

    w16(0x20A, 0x60FE);                     /* deja de tocarlo: reinicia a los 3 s */
    u64 ultimo = g.wd_ini;
    int cuadros = 0;
    while (!g.wd_reinicios && cuadros < 300) { snowbros_cuadro(&g); cuadros++; }
    CHECK(g.wd_reinicios == 1, "reinicia");
    CHECK(cuadros >= 171 && cuadros <= 174, "a los 3 s (172,5 cuadros) del último toque: %d", cuadros);
    CHECK(g.cyc - ultimo >= SB_CICLOS_WATCHDOG, "24 millones de ciclos");
}

/* El volcado de unos cuadros de ese programa: cabecera, una muestra por IRQ de nivel 4 y los reconocimientos */
static void t_oraculo(const char *carpeta)
{
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/volcado_c.txt", carpeta);
    programa_irq(0);
    CHECK(snowbros_oraculo_abrir(&g, ruta, "snowbros", 3) == 0, "no se pudo abrir %s", ruta);
    for (int i = 0; i < 6; i++) snowbros_cuadro(&g);
    CHECK(snowbros_oraculo_hecho(), "pedidas 3 muestras, hay más de 3 IRQ");
    snowbros_oraculo_cerrar();

    static char texto[16384];
    FILE *f = fopen(ruta, "rb");
    CHECK(f != NULL, "no se pudo leer %s", ruta);
    if (!f) return;
    size_t n = fread(texto, 1, sizeof texto - 1, f);
    texto[n] = 0;
    fclose(f);
    CHECK(strncmp(texto, "# oraculo 1\n# juego snowbros\n# set snowbros\n", 43) == 0, "cabecera");
    CHECK(strstr(texto, "# region spr main 700000 2000\n") != NULL, "la región de sprites es la ventana de 8 KB");
    CHECK(strstr(texto, "\nH 1 ") && strstr(texto, "\nH 3 ") && !strstr(texto, "\nH 4 "), "tres muestras");
    CHECK(strstr(texto, "\nW 1 main 800000 0000\n") != NULL, "el reconocimiento de la IRQ 4 va en su cuadro");
    CHECK(strstr(texto, "# fin cuadros 3 fotogramas ") != NULL, "el pie");
    CHECK(strchr(texto, '\r') == NULL, "finales de línea LF");
}

static u8 rgb[SB_ANCHO * SB_ALTO * 3];

/* Escribe un sprite de 8 bytes: atributos (paleta y bits), x, y, código bajo y el byte 7 (código alto y volteos) */
static void sprite(int n, u8 atrib, u8 x, u8 y, u8 codigo, u8 alto)
{
    u8 *s = g.spr_vblank + n * 8;
    s[3] = atrib; s[4] = x; s[5] = y; s[6] = codigo; s[7] = alto;
}

/* La pluma de un píxel de la imagen: la paleta de t_video pone rojo = los 5 bits bajos y verde = los 3 altos */
static int pluma(int x, int y)
{
    const u8 *p = rgb + (y * SB_ANCHO + x) * 3;
    return (p[0] >> 3) | (p[1] >> 3) << 5;
}

static void pixel_de_tile(u32 tile, int x, int y, u8 color)
{
    u8 *p = g.gfx + tile * 128u + ((y >> 3) * 2 + (x >> 3)) * 32 + (y & 7) * 4 + (x & 7) / 2;
    *p = (u8)(x & 1 ? (*p & 0xF0) | color : (*p & 0x0F) | color << 4);
}

static void dibujar(void) { snowbros_video_dibujar(&g, rgb); }

static void t_video(void)
{
    memset(&g, 0, sizeof g);
    g.volteo = 0x80;                                    /* sin voltear */
    for (int i = 0; i < 256; i++) {
        u16 v = (u16)((i & 31) | (i >> 5) << 5);
        g.pal[i * 2] = (u8)(v >> 8);
        g.pal[i * 2 + 1] = (u8)v;
        g.pal_escrita[i] = 1;
    }
    pixel_de_tile(1, 0, 0, 1);                          /* una marca en cada cuadrante y en el píxel de al lado y el de abajo */
    pixel_de_tile(1, 8, 0, 2);
    pixel_de_tile(1, 0, 8, 3);
    pixel_de_tile(1, 8, 8, 4);
    pixel_de_tile(1, 1, 0, 5);
    pixel_de_tile(1, 0, 1, 6);
    pixel_de_tile(0x101, 0, 0, 7);

    dibujar();
    CHECK(pluma(0, 0) == 0xF0 && pluma(255, 223) == 0xF0, "lo que ningún sprite tapa es la pluma 0xF0: %02x", pluma(0, 0));

    sprite(0, 0x20, 10, 21, 1, 0);                      /* paleta 2; la línea 21 es la 5 de la imagen */
    dibujar();
    CHECK(pluma(10, 5) == 0x21 && pluma(18, 5) == 0x22 && pluma(10, 13) == 0x23 && pluma(18, 13) == 0x24,
          "los cuatro cuadrantes: %02x %02x %02x %02x", pluma(10, 5), pluma(18, 5), pluma(10, 13), pluma(18, 13));
    CHECK(pluma(11, 5) == 0x25 && pluma(10, 6) == 0x26, "dos píxeles por byte, el izquierdo arriba: %02x %02x", pluma(11, 5),
          pluma(10, 6));
    CHECK(pluma(12, 5) == 0xF0 && pluma(9, 5) == 0xF0, "el color 0 es transparente");

    sprite(0, 0x20, 10, 21, 1, 0x80);                   /* volteo horizontal */
    dibujar();
    CHECK(pluma(25, 5) == 0x21 && pluma(17, 5) == 0x22 && pluma(24, 5) == 0x25, "volteo horizontal");
    sprite(0, 0x20, 10, 21, 1, 0x40);                   /* volteo vertical */
    dibujar();
    CHECK(pluma(10, 20) == 0x21 && pluma(10, 12) == 0x23 && pluma(10, 19) == 0x26, "volteo vertical");

    sprite(0, 0x20, 10, 21, 1, 0x01);                   /* código 0x101: los bits altos van en el byte 7 */
    dibujar();
    CHECK(pluma(10, 5) == 0x27, "código alto: %02x", pluma(10, 5));

    sprite(0, 0x20, 10, 21, 1, 0);
    sprite(1, 0x34, 20, 30, 1, 0);                      /* bit 2: relativo al anterior */
    dibujar();
    CHECK(pluma(30, 35) == 0x31, "posición relativa: %02x", pluma(30, 35));
    sprite(1, 0x37, 0xF8, 0xF0, 1, 0);                  /* relativo y negativo: -8 y -16 */
    dibujar();
    CHECK(pluma(2, 0) == 0xF0 && pluma(10, 5) == 0x21 && pluma(2, 13 - 16 + 3) == 0xF0, "relativo negativo");

    memset(g.spr_vblank, 0, sizeof g.spr_vblank);
    sprite(0, 0x21, 0xF8, 21, 1, 0);                    /* x = -8: se ve desde la columna 8 del tile */
    dibujar();
    CHECK(pluma(0, 5) == 0x22 && pluma(0, 13) == 0x24, "x negativa: %02x %02x", pluma(0, 5), pluma(0, 13));
    sprite(0, 0x20, 0xFF, 21, 1, 0);                    /* x = 255: solo su primera columna */
    dibujar();
    CHECK(pluma(255, 5) == 0x21, "x al borde: %02x", pluma(255, 5));
    sprite(0, 0x20, 10, 8, 1, 0);                       /* y = 8: la línea 16 es la primera visible; se ve la fila 8 */
    dibujar();
    CHECK(pluma(10, 0) == 0x23, "recorte por arriba: %02x", pluma(10, 0));

    sprite(0, 0x20, 10, 21, 1, 0);
    g.volteo = 0;                                       /* pantalla volteada: x = 240 - x, y = 240 - y y los volteos */
    dibujar();
    CHECK(pluma(245, 218) == 0x21 && pluma(237, 218) == 0x22 && pluma(245, 210) == 0x23, "pantalla volteada: %02x %02x %02x",
          pluma(245, 218), pluma(237, 218), pluma(245, 210));

    g.volteo = 0x80;
    g.pal[0xF0 * 2] = 0x7F; g.pal[0xF0 * 2 + 1] = 0xFF;    /* xBGR de 5 bits: blanco */
    memset(g.spr_vblank, 0, sizeof g.spr_vblank);
    dibujar();
    CHECK(rgb[0] == 0xFF && rgb[1] == 0xFF && rgb[2] == 0xFF, "blanco es FF FF FF");
    g.pal[0xF0 * 2] = 0x00; g.pal[0xF0 * 2 + 1] = 0x10;    /* rojo 16: 16 << 3 | 16 >> 2 */
    dibujar();
    CHECK(rgb[0] == 0x84 && rgb[1] == 0 && rgb[2] == 0, "rojo 16: %02x %02x %02x", rgb[0], rgb[1], rgb[2]);
    g.pal_escrita[0xF0] = 0;                                /* sin escribir: el color inicial de MAME */
    dibujar();
    CHECK(rgb[0] == 0 && rgb[1] == 0 && rgb[2] == 0, "la pluma 0xF0 empieza en negro: %02x %02x %02x", rgb[0], rgb[1], rgb[2]);
    g.pal_escrita[0x25] = 0;
    sprite(0, 0x20, 10, 21, 1, 0);
    dibujar();
    CHECK(rgb[(5 * SB_ANCHO + 11) * 3] == 0xFF && rgb[(5 * SB_ANCHO + 11) * 3 + 1] == 0 && rgb[(5 * SB_ANCHO + 11) * 3 + 2] == 0xFF,
          "la 0x25 sin escribir es magenta (rojo y azul)");

    memset(&g, 0, sizeof g);                                /* el bus anota qué entradas se escribieron */
    m68k_wr16(&g, SB_PAL_BASE + 4, 0x1234);
    m68k_wr8(&g, SB_PAL_BASE + 7, 0x56);
    CHECK(g.pal_escrita[2] == 1 && g.pal_escrita[3] == 1 && g.pal_escrita[1] == 0 && g.pal_escrita[4] == 0,
          "solo las entradas escritas");
}

/* La imagen sale de la copia que se hizo al empezar el vblank, no de la RAM de sprites de ahora */
static void t_vblank_de_sprites(void)
{
    programa_irq(0);
    g.spr[3] = 0x20; g.spr[6] = 1;
    snowbros_cuadro(&g);
    CHECK(g.spr_vblank[3] == 0x20 && g.spr_vblank[6] == 1, "al empezar el cuadro se copia la RAM de sprites");
    g.spr[3] = 0x70;
    CHECK(g.spr_vblank[3] == 0x20, "y la copia no cambia con la RAM");
    snowbros_cuadro(&g);
    CHECK(g.spr_vblank[3] == 0x70, "hasta el vblank siguiente");
}

/* Un programa de Z80 que arranca el temporizador 1, avisa por el latch, cuenta sus IRQ y devuelve por el latch cada byte que
 * le llega con la NMI (contando también las NMI) */
static void programa_z80(void)
{
    static const u8 inicio[] = {
        0x31, 0xF0, 0x87,               /* ld sp,$87f0 */
        0xED, 0x56,                     /* im 1 */
        0x3E, 0x02, 0xD3, 0x02, 0x3E, 0x8A, 0xD3, 0x03,     /* registro 2 = $8a: temporizador 1 */
        0x3E, 0x04, 0xD3, 0x02, 0x3E, 0x21, 0xD3, 0x03,     /* registro 4 = $21: lo arranca y enmascara el 2 */
        0x3E, 0x03, 0xD3, 0x04,         /* 3 al latch */
        0xFB,                           /* ei */
        0x18, 0xFE };                   /* jr $ */
    static const u8 irq[] = {
        0xDB, 0x02, 0x32, 0x01, 0x80,   /* in a,(2) / ld ($8001),a */
        0x21, 0x02, 0x80, 0x34,         /* ld hl,$8002 / inc (hl) */
        0x3E, 0x04, 0xD3, 0x02, 0x3E, 0xA1, 0xD3, 0x03,     /* reconoce la IRQ */
        0xFB, 0xED, 0x4D };             /* ei / reti */
    static const u8 nmi[] = {
        0xF5, 0xE5,                     /* push af / push hl */
        0xDB, 0x04, 0x32, 0x00, 0x80,   /* in a,(4) / ld ($8000),a */
        0xD3, 0x04,                     /* out (4),a */
        0x21, 0x03, 0x80, 0x34,         /* ld hl,$8003 / inc (hl) */
        0xE1, 0xF1, 0xED, 0x45 };       /* pop hl / pop af / retn */
    memset(g.zrom, 0, sizeof g.zrom);
    memcpy(g.zrom, inicio, sizeof inicio);
    memcpy(g.zrom + 0x38, irq, sizeof irq);
    memcpy(g.zrom + 0x66, nmi, sizeof nmi);
}

#define MS(n) ((u64)(n) * 8000u)        /* ciclos del 68000 en n milisegundos */

static void t_sonido(void)
{
    memset(&g, 0, sizeof g);
    programa_z80();
    snowbros_sonido_encender(&g);
    CHECK(g.z80.ix == 0xFFFF && g.z80.iy == 0xFFFF && g.z80.f == 0x40 && g.z80.a == 0, "registros de encendido como en MAME");

    snowbros_sonido_hasta(&g, MS(10));
    CHECK(g.latch_68k == 3, "el Z80 avisa por el latch: %02x", g.latch_68k);
    CHECK(g.zram[2] == 0, "el temporizador 1 dura 11,33 ms: a los 10 no ha desbordado");
    snowbros_sonido_hasta(&g, MS(13));
    CHECK(g.zram[2] == 1 && g.zram[1] == 0xC6, "una IRQ, con el estado 0xC6: %u %02x", g.zram[2], g.zram[1]);
    snowbros_sonido_hasta(&g, MS(1000));
    CHECK(g.zram[2] == 88, "en un segundo, 88 periodos de 67968 T: %u", g.zram[2]);
    CHECK(g.zt >= 6000000u && g.zt < 6000024u, "8 ciclos del 68000 son 6 T: %llu", (unsigned long long)g.zt);

    g.cyc = MS(1000);
    snowbros_latch_escribir(&g, 0x5A);
    CHECK(g.latch_pendiente && g.z80.nmi, "escribir el latch pide la NMI");
    CHECK(snowbros_latch_leer(&g) == 3, "el Z80 no ha corrido: aún está lo anterior");
    g.cyc += 400;                                       /* 50 us */
    CHECK(snowbros_latch_leer(&g) == 0x5A && g.zram[0] == 0x5A && g.zram[3] == 1 && !g.latch_pendiente, "el Z80 lo lee y lo devuelve: %02x",
          g.zram[0]);
    snowbros_latch_escribir(&g, 0x11);
    snowbros_latch_escribir(&g, 0x22);                  /* sin leer el anterior: la línea ya está alta, no hay otro flanco */
    g.cyc += 400;
    CHECK(snowbros_latch_leer(&g) == 0x22 && g.zram[3] == 2, "dos escrituras seguidas son una sola NMI: %u", g.zram[3]);

    u8 antes = g.zram[2];
    snowbros_sonido_reiniciar(&g);
    CHECK(g.z80.pc == 0 && g.zram[2] == antes && g.latch_68k == 0x22 && g.opl.t1 == OPL2_NUNCA, "reiniciar: Z80 y chip, no la RAM ni los latches");
    CHECK(g.z_sin_dispositivo == 0, "no se salió del mapa: %u en %04x", (unsigned)g.z_sin_dispositivo, g.z_ult_sin_dispositivo);
}

/* Cargar un estado y seguir da lo mismo que no haberlo cargado; uno de otro programa o dañado no toca la placa */
static void t_estado(void)
{
    programa_irq(1);
    programa_z80();
    for (int i = 0; i < 20; i++) snowbros_cuadro(&g);
    snowbros_latch_escribir(&g, 0x5A);                  /* queda una NMI pendiente en el estado */

    const size_t cabe = snowbros_estado_tam();
    u8 *a = malloc(cabe), *b = malloc(cabe), *c = malloc(cabe);
    CHECK(a && b && c, "memoria");
    if (!a || !b || !c) return;
    const size_t na = snowbros_estado_escribir(&g, a, cabe);
    CHECK(na > 0 && na <= cabe, "se guarda: %zu de %zu", na, cabe);
    CHECK(snowbros_estado_escribir(&g, b, cabe - 1) == 0, "sin sitio no se escribe");

    for (int i = 0; i < 20; i++) snowbros_cuadro(&g);
    const size_t nb = snowbros_estado_escribir(&g, b, cabe);
    CHECK(g.zram[0] == 0x5A && g.aud_n > 0, "el Z80 atendió la NMI y hubo audio: %02x", g.zram[0]);

    char err[256] = "";
    g.dip_a = 0x12;                                     /* los interruptores son del gabinete: no los mueve la carga */
    CHECK(snowbros_estado_leer(&g, a, na, err, sizeof err) == 0, "se carga: «%s»", err);
    CHECK(g.dip_a == 0x12, "y los DIP se quedan: %02x", g.dip_a);
    g.dip_a = 0xFE;
    for (int i = 0; i < 20; i++) snowbros_cuadro(&g);
    const size_t nc = snowbros_estado_escribir(&g, c, cabe);
    CHECK(nb == nc && memcmp(b, c, nb) == 0, "cargar y seguir da lo mismo que seguir: %zu y %zu bytes", nb, nc);

    a[na - 1] ^= 1;
    CHECK(snowbros_estado_leer(&g, a, na, err, sizeof err) == 1 && strstr(err, "dañado"), "dañado: «%s»", err);
    a[na - 1] ^= 1;
    CHECK(snowbros_estado_leer(&g, a, na - 1, err, sizeof err) == 1 && strstr(err, "truncado"), "truncado: «%s»", err);
    CHECK(snowbros_estado_leer(&g, a, 3, err, sizeof err) == 1, "tres bytes no son un estado");
    g.rom[0x30000] ^= 1;
    CHECK(snowbros_estado_leer(&g, a, na, err, sizeof err) == 1 && strstr(err, "otro set"), "otro programa: «%s»", err);
    g.rom[0x30000] ^= 1;
    CHECK(snowbros_estado_escribir(&g, a, cabe) == nc && memcmp(a, c, nc) == 0, "una carga que falla no toca la placa");
    free(a);
    free(b);
    free(c);
}

int main(int argc, char **argv)
{
    const char *carpeta = argc > 1 ? argv[1] : ".";
    t_entrelazar();
    t_sets_y_errores(carpeta);
    t_imagen(carpeta);
    t_bus();
    t_es();
    t_cpu();
    t_irq();
    t_watchdog();
    t_oraculo(carpeta);
    t_video();
    t_vblank_de_sprites();
    t_sonido();
    t_estado();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
