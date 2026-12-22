/*
 * Pruebas de G1, G2, G4, G5 y G7 de TMNT2 sin ROM de ningún juego: el CRC-32, el entrelazado del programa del 68000, la lista de
 * sets, los errores del cargador, el bus de la placa (ROM, RAM y lo que no tiene dispositivo), el 68000 corriendo sobre ese bus, y
 * la E/S (entradas, monedas, EEPROM, watchdog, IRQ de nivel 4, el control de cuadro y el volcado del oráculo), la protección 053990
 * que arma sprites, el búfer de sprites del K053245, el sonido (G5: el mapa del Z80, los latches, los timers del YM2151, la IRQ y el
 * NMI del Z80 y la mezcla del audio), el guardado de estado, el teclado y el remuestreo del programa de juego (G7). Las pruebas con
 * tus ROM (los 7 sets, la ROM del 68000 contra MAME, los volcados, las imágenes y el audio) están en test_tmnt2.py y
 * test_tmnt2_sonido.py.
 *
 *   clang -std=c99 -Wall -Wextra -I ../src -I ../../../nucleos/m68k -I ../../../nucleos/sha1 -I ../../../nucleos/er5911 \
 *         -I ../../../nucleos/z80 -I ../../../nucleos/k053260 -I ../../../nucleos/ym2151 \
 *         -o test_tmnt2 test_tmnt2.c ../src/tmnt2_load.c ../src/tmnt2_bus.c ../src/tmnt2_io.c ../src/tmnt2_placa.c \
 *         ../src/tmnt2_oraculo.c ../src/tmnt2_prot.c ../src/tmnt2_video.c ../src/tmnt2_sonido.c ../src/tmnt2_estado.c \
 *         ../src/tmnt2_frontal.c ../../../nucleos/m68k/m68k.c \
 *         ../../../nucleos/sha1/sha1.c ../../../nucleos/er5911/eeprom_er5911.c ../../../nucleos/z80/z80.c \
 *         ../../../nucleos/k053260/k260.c ../../../nucleos/ym2151/opm.c -lm && ./test_tmnt2
 */
#include <stdio.h>
#include <string.h>

#include "tmnt2_estado.h"
#include "tmnt2_frontal.h"
#include "tmnt2_io.h"
#include "tmnt2_load.h"
#include "tmnt2_oraculo.h"
#include "tmnt2_placa.h"
#include "tmnt2_prot.h"
#include "tmnt2_sonido.h"

static Tmnt2 g;     /* 3 MB: no cabe en la pila */

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

static void w16(u32 a, u16 v) { g.rom[a] = (u8)(v >> 8); g.rom[a + 1] = (u8)v; }
static void w32(u32 a, u32 v) { w16(a, (u16)(v >> 16)); w16(a + 2, (u16)v); }
static u16 ram16(u32 a) { return (u16)(g.ram[a - TMNT2_RAM_BASE] << 8 | g.ram[a - TMNT2_RAM_BASE + 1]); }

static void t_crc32(void)
{
    CHECK(tmnt2_crc32("123456789", 9) == 0xCBF43926u, "CRC-32 de «123456789»: %08x", (unsigned)tmnt2_crc32("123456789", 9));
    CHECK(tmnt2_crc32("", 0) == 0, "CRC-32 del vacío");
    unsigned char ceros[4] = { 0, 0, 0, 0 };
    CHECK(tmnt2_crc32(ceros, 4) == 0x2144DF1Cu, "CRC-32 de cuatro ceros: %08x", (unsigned)tmnt2_crc32(ceros, 4));
}

static u8 mitad[4][0x20000];

static void t_entrelazar(void)
{
    for (int k = 0; k < 4; k++)
        for (size_t i = 0; i < 0x20000; i++) mitad[k][i] = (u8)(i * 7 + (size_t)k * 61 + 1);
    memset(g.rom, 0xAA, sizeof g.rom);
    tmnt2_entrelazar(&g, mitad[0], mitad[1], mitad[2], mitad[3]);
    CHECK(g.rom[0] == mitad[0][0] && g.rom[1] == mitad[1][0] && g.rom[2] == mitad[0][1] && g.rom[3] == mitad[1][1],
          "02 aporta los bytes pares y 03 los impares del primer cuarto");
    CHECK(g.rom[0x3FFFE] == mitad[0][0x1FFFF] && g.rom[0x3FFFF] == mitad[1][0x1FFFF], "el primer cuarto acaba en 0x3FFFF");
    CHECK(g.rom[0x40000] == mitad[2][0] && g.rom[0x40001] == mitad[3][0], "04 y 05 empiezan en 0x040000");
    CHECK(g.rom[0x7FFFE] == mitad[2][0x1FFFF] && g.rom[0x7FFFF] == mitad[3][0x1FFFF], "y acaban en 0x07FFFF");
    int ceros = 1;
    for (size_t i = TMNT2_ROM_DATOS; i < TMNT2_ROM_TAM; i++) if (g.rom[i]) { ceros = 0; break; }
    CHECK(ceros, "0x080000-0x0FFFFF queda en 0 (la ventana de ROM es de 1 MB, los archivos llenan 512 KB)");
}

static void t_sets_y_errores(void)
{
    static const char *const esperados[] = { "tmnt2", "tmht22pe", "tmht24pe", "tmnt22pu", "tmnt24pu", "tmnt2a", "tmnt2o" };
    CHECK(tmnt2_num_sets() == 7, "7 sets (el padre y 6 clones), hay %d", tmnt2_num_sets());
    for (int i = 0; i < 7; i++)
        CHECK(tmnt2_nombre_de_set(i) && strcmp(tmnt2_nombre_de_set(i), esperados[i]) == 0, "el set %d es %s", i, esperados[i]);
    CHECK(tmnt2_nombre_de_set(-1) == NULL && tmnt2_nombre_de_set(7) == NULL, "fuera de rango: NULL");
    /* Los controles de cada set (MAME: ssridr4p, ssrid4ps y ssriders): jugadores y si hay botón Start */
    static const int controles[][2] = { { 4, 0 }, { 2, 1 }, { 4, 0 }, { 2, 1 }, { 4, 1 }, { 4, 1 }, { 4, 1 } };
    for (int i = 0; i < 7; i++) {
        int jug = 0, start = -1;
        CHECK(tmnt2_controles_de_set(esperados[i], &jug, &start) == 0 && jug == controles[i][0] && start == controles[i][1],
              "%s: %d jugadores y Start %d (salen %d y %d)", esperados[i], controles[i][0], controles[i][1], jug, start);
    }
    int jug = 7, start = 7;
    CHECK(tmnt2_controles_de_set("ssriders", &jug, &start) == 1 && jug == 7 && start == 7, "un set desconocido no toca nada");

    char err[256] = "";
    CHECK(tmnt2_cargar_set(&g, ".", "ssriders", NULL, err, sizeof err) == 1 && strstr(err, "set desconocido: ssriders"),
          "set desconocido: «%s»", err);
    err[0] = 0;
    CHECK(tmnt2_cargar_set(&g, "carpeta/que/no/existe", "tmnt2", NULL, err, sizeof err) == 1 && strstr(err, "no se pudo abrir"),
          "carpeta que no existe: «%s»", err);
    err[0] = 0;
    CHECK(tmnt2_verificar_graficos("carpeta/que/no/existe", "tmnt2a", err, sizeof err) == 1 && strstr(err, "no se pudo abrir"),
          "gráficos de una carpeta que no existe: «%s»", err);
    err[0] = 0;
    CHECK(tmnt2_verificar_graficos(".", "nada", err, sizeof err) == 1 && strstr(err, "set desconocido: nada"), "gráficos de un set desconocido");
}

/* --- El bus --- */

static void t_bus(void)
{
    memset(&g, 0, sizeof g);
    w32(0, 0x00104B00u);
    w32(4, 0x00001000u);
    w16(0x1234, 0xBEEF);
    g.rom[0x5000] = 0x5A;

    g.cyc = 0;
    CHECK(m68k_rd16(&g, 0x1234) == 0xBEEF && g.cyc == 4, "ROM: palabra en big-endian y 4 ciclos");
    CHECK(m68k_rd8(&g, 0x1234) == 0xBE && m68k_rd8(&g, 0x1235) == 0xEF, "ROM: bytes");
    CHECK(m68k_fetch(&g, 0x1234) == 0xBEEF, "ROM: fetch");
    CHECK(m68k_rd8(&g, 0x5000) == 0x5A, "ROM: byte suelto");
    CHECK(m68k_rd16(&g, 0x0FFFFE) == 0, "ROM: la ventana llega a 0x0FFFFF (los 512 KB de arriba son 0)");
    CHECK(m68k_rd16(&g, 0xFF001234u) == 0xBEEF, "las direcciones son de 24 bits");
    CHECK(g.unmapped == 0, "nada de eso es «sin dispositivo»");

    m68k_wr16(&g, 0x1234, 0x0000);
    m68k_wr8(&g, 0x5000, 0x00);
    CHECK(m68k_rd16(&g, 0x1234) == 0xBEEF && m68k_rd8(&g, 0x5000) == 0x5A, "la ROM no se escribe");

    m68k_wr16(&g, 0x104000, 0xCAFE);
    CHECK(m68k_rd16(&g, 0x104000) == 0xCAFE && m68k_rd8(&g, 0x104000) == 0xCA && m68k_rd8(&g, 0x104001) == 0xFE, "RAM: palabra y bytes");
    m68k_wr8(&g, 0x107FFF, 0x77);
    m68k_wr16(&g, 0x107FFE, 0x1177);
    CHECK(m68k_rd16(&g, 0x107FFE) == 0x1177 && g.ram[0x3FFF] == 0x77, "RAM: la última palabra es 0x107FFE");
    CHECK(g.unmapped == 0, "la RAM va de 0x104000 a 0x107FFF");

    CHECK(m68k_rd16(&g, 0x103FFE) == 0 && g.unmapped == 1 && g.ult_sin_dispositivo == 0x103FFE, "justo antes de la RAM: sin dispositivo");
    CHECK(m68k_rd16(&g, 0x108000) == 0 && g.unmapped == 2 && g.ult_sin_dispositivo == 0x108000, "justo después de la RAM: sin dispositivo");
    CHECK(m68k_rd8(&g, 0x100000) == 0 && g.unmapped == 3, "justo después de la ROM: sin dispositivo, se lee 0");
    CHECK(m68k_fetch(&g, 0x800000) == 0 && g.unmapped == 4, "fetch sin dispositivo");
    m68k_wr16(&g, 0x108000, 0xFFFF);
    m68k_wr8(&g, 0x200000, 0xFF);
    CHECK(g.unmapped == 6 && m68k_rd16(&g, 0x108000) == 0, "escribir donde no hay nada no deja rastro");

    u64 c0 = g.cyc;
    u32 sd = g.unmapped;
    CHECK(m68k_peek16(&g, 0x1234) == 0xBEEF && m68k_peek16(&g, 0x104000) == 0xCAFE && m68k_peek16(&g, 0x108000) == 0,
          "peek lee ROM, RAM y 0 donde no hay nada");
    CHECK(g.cyc == c0 && g.unmapped == sd, "peek no gasta ciclos ni cuenta");
}

/* --- El 68000 sobre el bus --- */

static void t_cpu(void)
{
    memset(&g, 0, sizeof g);
    w32(0, 0x00104B00u);          /* SSP: la cima de la pila, dentro de la RAM */
    w32(4, 0x00001000u);          /* PC */
    w32(VEC_AUTO1 * 4 + 12, 0x00002000u);     /* autovector del nivel 4 (VEC_AUTO1 + 3) = 0x70 */
    w16(0x1000, 0x33FC); w16(0x1002, 0x1234); w16(0x1004, 0x0010); w16(0x1006, 0x4000);   /* MOVE.W #$1234,$104000.L */
    w16(0x1008, 0x60FE);                                                                  /* BRA.S * */
    w16(0x2000, 0x4E71);                                                                  /* NOP: el manejador */

    tmnt2_encender(&g, NULL);
    CHECK(g.cpu.a[7] == 0x104B00 && g.cpu.pc == 0x1000 && g.cpu.s == 1 && g.cpu.ipm == 7, "reset: SSP y PC de los vectores 0 y 1");
    CHECK(g.cyc == 40 && g.unmapped == 0, "reset: 40 ciclos y sin accesos fuera de ROM y RAM");

    g.cyc = 0;
    int c = m68k_step(&g);
    CHECK(c == 20 && ram16(0x104000) == 0x1234 && g.cpu.pc == 0x1008, "MOVE.W #imm,(xxx).L: 20 ciclos y escribe la RAM (%d, PC %X)", c, g.cpu.pc);
    CHECK(m68k_step(&g) == 10 && g.cpu.pc == 0x1008, "BRA.S *: 10 ciclos y se queda");

    /* La IRQ de nivel 4 (la del K052109): 44 ciclos, autovector 28 en 0x70, y apila SR y PC en la RAM */
    m68k_set_sr(&g.cpu, 0x2000);
    g.cpu.ipl = 4;
    g.cyc = 0;
    c = m68k_step(&g);
    CHECK(c == 44 && g.cpu.pc == 0x2000 && g.cpu.ipm == 4 && g.exc_count[VEC_AUTO1 + 3] == 1, "IRQ 4: 44 ciclos y salta a 0x2000 (%d, PC %X)", c, g.cpu.pc);
    CHECK(g.cpu.a[7] == 0x104AFA && ram16(0x104AFA) == 0x2000 && ram16(0x104AFC) == 0 && ram16(0x104AFE) == 0x1008,
          "apila el SR (2000) y el PC (001008) en la RAM: SP %X", g.cpu.a[7]);
    g.cpu.ipl = 0;
    CHECK(m68k_step(&g) == 4 && g.cpu.pc == 0x2002, "el manejador corre desde la ROM");
    CHECK(g.unmapped == 0, "todo sin salir de ROM y RAM");

    /* La E/S: una lectura de 0x1C0102 (el puerto de la EEPROM) da DO, RDY, las teclas sin pulsar y NVBLK, y no es «sin dispositivo» */
    w16(0x1000, 0x3039); w16(0x1002, 0x001C); w16(0x1004, 0x0102);    /* MOVE.W $1C0102.L,D0 (antes del reset: la cola de prefetch sale de aquí) */
    g.ram[0] = 0x55; g.exc_count[VEC_TRAP0] = 3; g.unmapped = 9;
    tmnt2_encender(&g, NULL);
    CHECK(g.ram[0] == 0 && g.exc_count[VEC_TRAP0] == 0 && g.unmapped == 0, "el encendido limpia la RAM y los contadores");
    g.cpu.d[0] = 0xFFFFFFFFu;
    m68k_step(&g);
    CHECK((g.cpu.d[0] & 0xFFFF) == 0x00F3 && g.unmapped == 0,
          "MOVE.W $1C0102,D0: 00F3 (DO 1, RDY 1, bits 4-6 y 7 sin pulsar, NVBLK 0: el arranque está en el vblank) (D0 %08X)", (unsigned)g.cpu.d[0]);
}

/* --- La E/S (G2) --- */

static void io_preparar(void)
{
    memset(&g, 0, sizeof g);
    w32(0, 0x00104B00u);
    w32(4, 0x00001000u);
    tmnt2_encender(&g, NULL);
}

static void t_io(void)
{
    io_preparar();

    /* Puertos de entrada: activos bajos, de 0 a 7 bits en el byte bajo */
    CHECK(m68k_rd16(&g, 0x1C0000) == 0x00FF && m68k_rd16(&g, 0x1C0006) == 0x00FF && m68k_rd16(&g, 0x1C0100) == 0x00FF,
          "P1 a P4 y COINS sin pulsar: 00FF");
    tmnt2_pulsar(&g, 0, 0x11, 1);
    CHECK(m68k_rd16(&g, 0x1C0000) == 0x00EE && m68k_rd8(&g, 0x1C0001) == 0xEE && m68k_rd8(&g, 0x1C0000) == 0x00, "P1 con dos botones: EE");
    tmnt2_pulsar(&g, 0, 0x01, 0);
    CHECK(m68k_rd16(&g, 0x1C0000) == 0x00EF, "soltar un botón");
    tmnt2_pulsar(&g, 3, 0x80, 1);
    CHECK(m68k_rd16(&g, 0x1C0006) == 0x007F && m68k_rd16(&g, 0x1C0002) == 0x00FF, "P4 y solo P4");
    tmnt2_pulsar_monedas(&g, 0x05, 1);
    CHECK(m68k_rd16(&g, 0x1C0100) == 0x00FA, "monedas 1 y 3: FA");
    tmnt2_pulsar_monedas(&g, 0x05, 0);
    CHECK(m68k_rd16(&g, 0x1C0100) == 0x00FF, "y soltarlas");

    /* Memoria de dispositivos sin lógica: paleta, sprites, la RAM de 0x1C0500, la protección (solo escritura) y el chip de tiles */
    m68k_wr16(&g, 0x140002, 0xBEEF);
    CHECK(m68k_rd16(&g, 0x140002) == 0xBEEF && m68k_rd8(&g, 0x140002) == 0xBE && m68k_rd8(&g, 0x140003) == 0xEF, "paleta: palabra y bytes");
    m68k_wr8(&g, 0x140003, 0x11);
    CHECK(m68k_rd16(&g, 0x140002) == 0xBE11, "paleta: un byte impar no toca el par");
    m68k_wr16(&g, 0x183FFE, 0x1234);
    CHECK(m68k_rd16(&g, 0x183FFE) == 0x1234, "sprites: la última palabra es 0x183FFE");
    m68k_wr16(&g, 0x1C0500, 0xCAFE);
    m68k_wr8(&g, 0x1C057F, 0x7E);
    CHECK(m68k_rd16(&g, 0x1C0500) == 0xCAFE && m68k_rd8(&g, 0x1C057F) == 0x7E, "RAM de 0x1C0500");
    CHECK(g.unmapped == 0, "nada de eso es «sin dispositivo»");

    m68k_wr16(&g, 0x1C0810, 0x1234);
    m68k_wr8(&g, 0x1C081F, 0x55);
    CHECK(g.prot[0x10] == 0x12 && g.prot[0x11] == 0x34 && g.prot[0x1F] == 0x55 && g.est_prot_escrituras == 2, "la protección guarda lo escrito");
    CHECK(m68k_rd16(&g, 0x1C0810) == 0 && m68k_rd16(&g, 0x1C0800) == 0, "y no se lee (MAME: solo escritura): 0");
    CHECK(m68k_rd16(&g, 0x1C0200) == 0 && m68k_rd16(&g, 0x1C0300) == 0 && m68k_rd16(&g, 0x5C0604) == 0 && m68k_rd16(&g, 0x5C0700) == 0,
          "lo que solo se escribe se lee 0 (medido en MAME)");
    CHECK(g.unmapped == 0, "y no es «sin dispositivo»");

    /* K052109: la palabra y el byte par llegan a la mitad baja; el byte impar, a la alta (+0x2000) */
    m68k_wr16(&g, 0x600000, 0xAB12);
    CHECK(g.k52109[0] == 0xAB && g.k52109[0x2000] == 0, "K052109: una palabra solo escribe el byte alto");
    m68k_wr8(&g, 0x600001, 0x34);
    CHECK(g.k52109[0x2000] == 0x34 && m68k_rd16(&g, 0x600000) == 0xAB00 && m68k_rd8(&g, 0x600001) == 0x34, "K052109: el byte impar va a la otra mitad");

    /* K053260 del lado del 68000: se escribe en los puertos 0 y 1 (byte impar) y se lee lo del Z80 en el 2 y el 3 */
    m68k_wr8(&g, 0x5C0601, 0x5A);
    m68k_wr8(&g, 0x5C0603, 0xA5);
    CHECK(g.k53260[0] == 0x5A && g.k53260[1] == 0xA5, "K053260: dos puertos de escritura");
    g.k53260[2] = 0x11; g.k53260[3] = 0x22;
    CHECK(m68k_rd8(&g, 0x5C0601) == 0x11 && m68k_rd8(&g, 0x5C0603) == 0x22 && m68k_rd8(&g, 0x5C0600) == 0, "K053260: dos puertos de lectura");

    /* K053251 y K053244 */
    m68k_wr8(&g, 0x5C0705, 0x66);
    CHECK(g.k53251[2] == 0x66, "K053251: solo el byte impar, una celda cada dos direcciones");
    m68k_wr16(&g, 0x5A0004, 0x7788);
    CHECK(m68k_rd16(&g, 0x5A0004) == 0x7788 && m68k_rd16(&g, 0x5A0006) == 0x7788, "K053244: A1 no está conectada, así que la mitad alta es un espejo");
}

/* Un bit de la EEPROM por el puerto: DI, CS y CLK en el byte bajo de 0x1C0200 */
static void ee_linea(int di, int cs, int clk) { m68k_wr8(&g, 0x1C0201, (u8)(di | cs << 1 | clk << 2)); }
static void ee_bit(int di) { ee_linea(di, 1, 0); ee_linea(di, 1, 1); ee_linea(di, 1, 0); }
static int ee_do(void) { return m68k_rd8(&g, 0x1C0103) & 1; }

static void t_eeprom(void)
{
    u8 imagen[128];
    for (int i = 0; i < 128; i++) imagen[i] = (u8)(i * 3 + 1);
    memset(&g, 0, sizeof g);
    w32(0, 0x00104B00u); w32(4, 0x00001000u);
    tmnt2_encender(&g, imagen);

    /* READ de la celda 5 con las tres líneas por el puerto, como el juego */
    ee_linea(0, 0, 0);
    ee_linea(0, 1, 0);                       /* CS arriba */
    g.cyc += 8;                              /* el bit de inicio llega en un ciclo posterior al de la subida de CS */
    ee_bit(1);                               /* inicio */
    ee_bit(1); ee_bit(0);                    /* READ: 10 */
    for (int b = 8; b >= 0; b--) ee_bit((5 >> b) & 1);   /* dirección de 9 bits */
    CHECK(ee_do() == 0, "tras el comando READ, DO vale 0 (el bit ficticio)");
    int v = 0;
    for (int i = 0; i < 8; i++) { ee_bit(1); v = (v << 1) | ee_do(); }
    CHECK(v == imagen[5], "READ por el puerto: la celda 5 (%02X, se esperaba %02X)", v, imagen[5]);
    ee_linea(0, 0, 0);
    CHECK(g.reg_1c0200 == 0, "el último valor escrito queda en reg_1c0200");

    /* El byte alto de 0x1C0200 no llega a la EEPROM */
    ee_linea(0, 1, 0);
    m68k_wr8(&g, 0x1C0200, 0x07);
    CHECK(g.reg_1c0200 == 0x02, "un byte par de 0x1C0200 no cambia las líneas");
    ee_linea(0, 0, 0);

    /* NVBLK (bit 3): 1 fuera del vblank y 0 dentro; el servicio (bit 7) es activo bajo */
    g.cuadro_ini = g.cyc;
    CHECK((m68k_rd8(&g, 0x1C0103) & 0x08) == 0, "NVBLK vale 0 al empezar el cuadro: MAME marca vblank hasta la línea 16");
    g.cyc = g.cuadro_ini + 16 * TMNT2_CICLOS_LINEA - 8;
    CHECK((m68k_rd8(&g, 0x1C0103) & 0x08) == 0, "...y todavía en el último acceso antes de la línea 16");
    g.cyc = g.cuadro_ini + 16 * TMNT2_CICLOS_LINEA;
    CHECK((m68k_rd8(&g, 0x1C0103) & 0x08) != 0, "NVBLK vale 1 desde la línea 16");
    g.cyc = g.cuadro_ini + TMNT2_CICLOS_VBLANK - 8;
    CHECK((m68k_rd8(&g, 0x1C0103) & 0x08) != 0, "...hasta la línea 240");
    g.cyc = g.cuadro_ini + TMNT2_CICLOS_VBLANK;
    CHECK((m68k_rd8(&g, 0x1C0103) & 0x08) == 0, "NVBLK vale 0 desde la línea 240");
    CHECK((m68k_rd8(&g, 0x1C0103) & 0x80) != 0, "servicio sin pulsar: bit 7 en 1");
    g.servicio = 1;
    CHECK((m68k_rd8(&g, 0x1C0103) & 0x80) == 0, "servicio pulsado: bit 7 en 0");
}

static void t_irq_y_watchdog(void)
{
    memset(&g, 0, sizeof g);
    w32(0, 0x00104B00u); w32(4, 0x00001000u);
    w32(0x70, 0x00002000u);                   /* autovector del nivel 4 */
    w16(0x1000, 0x60FE);                      /* BRA.S * */
    w16(0x2000, 0x60FE);                      /* el manejador, también un bucle */
    tmnt2_encender(&g, NULL);
    m68k_set_sr(&g.cpu, 0x2000);              /* máscara de interrupciones en 0 */

    /* La IRQ de nivel 4: solo con el bit 2 de 0x1D00 (0x603A00) habilitado, al llegar el vblank, y se baja al escribir 0 */
    tmnt2_cuadro(&g);
    CHECK(g.est_irq == 0 && g.cpu.ipl == 0 && g.cuadros == 1, "sin habilitar, el vblank no pide IRQ");
    m68k_wr16(&g, 0x603A00, 0x0400);
    tmnt2_cuadro_inicio(&g);
    CHECK(g.irq_k52109 == 0x04, "0x1D00 guarda el byte alto de la palabra escrita");
    m68k_run(&g, tmnt2_despues);
    CHECK(g.est_irq == 1, "con el bit 2, el vblank pide la IRQ de nivel 4");
    CHECK(g.exc_count[VEC_AUTO1 + 3] == 1, "y el 68000 la atiende por el autovector 28 (si lo deja la máscara)");
    m68k_wr16(&g, 0x603A00, 0x0000);
    CHECK(g.cpu.ipl == 0 && g.est_irq_ack == 1, "escribir 0 en 0x1D00 reconoce la IRQ y baja la línea");
    CHECK(g.est_irq_reg_w == 2, "dos escrituras al registro");

    /* El watchdog: se reinicia a los 3 s sin tocarlo, y tocarlo (escribir o leer) lo evita */
    io_preparar();
    g.cyc = 48000000u - 100;                  /* 3 s a 16 MHz: el valor por omisión del watchdog de MAME */
    m68k_wr16(&g, 0x1C0400, 0);
    CHECK(g.wd_ultimo == g.cyc && g.est_wd_toques == 1, "escribir en 0x1C0400 lo toca");
    CHECK(m68k_rd16(&g, 0x1C0400) == 0 && g.est_wd_toques == 2, "leerlo también (y da 0)");
    g.cpu.ipl = 4;
    g.cuadro_ini = 0;
    g.cyc = g.wd_ultimo + 48000000u - 1;
    tmnt2_despues(&g);
    CHECK(g.est_wd_reset == 0, "un ciclo antes de los 3 s no reinicia");
    g.cyc++;
    tmnt2_despues(&g);
    CHECK(g.est_wd_reset == 1 && g.reinicio_wd == 1 && g.cpu.ipl == 0 && g.cpu.s == 1, "a los 3 s reinicia el 68000 y baja la IRQ");
}

static char salida_volcado[4096];
/* ---- G4: la protección 053990 arma sprites y el K053244 copia la RAM de sprites a su búfer ---- */

static u16 spr16(u32 a) { return (u16)(g.spr[a - 0x180000u] << 8 | g.spr[a - 0x180000u + 1]); }

/* Una entrada de la ROM (0x002000): código, banderas, x local e y local */
static void prot_entrada(u16 codigo, u16 banderas, int x, int y)
{
    w16(0x2000, codigo); w16(0x2002, banderas); w16(0x2004, (u16)x); w16(0x2006, (u16)y);
}

/* Las variables del objeto (24 palabras en la RAM, 0x105000): banderas, posición global y zoom */
static void prot_vars(u16 f2, int xmod, int ymod, int zmod, u16 xzoom, u16 yzoom, u16 color)
{
    memset(&g.ram[0x1000], 0, 48);
    m68k_wr16(&g, 0x105000, f2);
    m68k_wr16(&g, 0x10500C, (u16)xmod);
    m68k_wr16(&g, 0x10500E, (u16)ymod);
    m68k_wr16(&g, 0x105010, (u16)zmod);
    m68k_wr16(&g, 0x10501C, xzoom);
    m68k_wr16(&g, 0x10501E, yzoom);
    m68k_wr16(&g, 0x10502A, color);
}

/* Los parámetros del chip (origen 0x002000, destino 0x180100 y variables 0x105000) y la orden; con `dispara`, la palabra de disparo */
static void prot_orden(u16 orden, int dispara)
{
    m68k_wr16(&g, 0x1C0800, 0x2000); m68k_wr16(&g, 0x1C0802, 0x0000);
    m68k_wr16(&g, 0x1C0804, 0x0100); m68k_wr16(&g, 0x1C0806, 0x0018);
    m68k_wr16(&g, 0x1C0808, 0x5000); m68k_wr16(&g, 0x1C080A, 0x0010);
    m68k_wr16(&g, 0x1C0810, orden);
    if (dispara) m68k_wr16(&g, 0x1C0818, 0);
}

/* Lo que el chip dejó en el sprite de destino: atributos, código, y, x y atributos 2 con el color */
static void prot_resultado(u16 attr1, u16 codigo, int y, int x, u16 attr2_color, const char *caso)
{
    CHECK(spr16(0x180100) == attr1, "%s: atributos 1: %04x, se esperaba %04x", caso, spr16(0x180100), attr1);
    CHECK(spr16(0x180104) == codigo, "%s: código: %04x, se esperaba %04x", caso, spr16(0x180104), codigo);
    CHECK(spr16(0x180108) == (u16)y, "%s: y: %04x, se esperaba %04x", caso, spr16(0x180108), (u16)y);
    CHECK(spr16(0x18010C) == (u16)x, "%s: x: %04x, se esperaba %04x", caso, spr16(0x18010C), (u16)x);
    CHECK(spr16(0x180118) == attr2_color, "%s: atributos 2 y color: %04x, se esperaba %04x", caso, spr16(0x180118), attr2_color);
}

static void t_prot(void)
{
    io_preparar();
    /* Sin orden o sin el byte alto de la palabra 12, no hace nada */
    prot_entrada(0x1234, 0x1085, 10, -4);
    prot_vars(0x8060, 100, 50, 3, 0, 0, 0x0700);
    prot_orden(0x8100, 1);
    CHECK(g.est_prot_ignoradas == 1 && g.est_prot_sprites == 0 && spr16(0x180104) == 0, "otra orden (0x81): se ignora y no escribe");
    prot_orden(0x8200, 0);
    m68k_wr8(&g, 0x1C0819, 0);
    CHECK(g.est_prot_sprites == 0, "una escritura al byte bajo de la palabra de disparo no dispara");
    CHECK(g.prot[0x10] == 0x82 && g.prot[0x11] == 0x00 && g.est_prot_escrituras >= 9, "los parámetros se guardan");

    /* Sin escala (f2 & 0x3B == 0x20): x e y locales más la posición global; la altura suma también z */
    m68k_wr8(&g, 0x1C0818, 0);                             /* el byte par (el alto) sí dispara */
    CHECK(g.est_prot_sprites == 1, "el byte alto de la palabra 12 dispara");
    prot_resultado(0x8400, 0x1234, -4 + 3 + 50, 10 + 100, 0x80 | 0x60 | 7, "sin escala");

    /* Con zoom: la curva (ver tmnt2_prot.c) estira x con zoom 0x6F00 y encoge y con zoom 0x2000 */
    prot_vars(0x8040, 100, 50, 3, 0x6F00, 0x2000, 0x0700);
    prot_orden(0x8200, 1);
    prot_resultado(0x8400, 0x1234, -1 + 3 + 50, 21 + 100, 0x80 | 0x40 | 7, "zoom x estirado e y encogido");
    prot_entrada(0x1234, 0x1085, -10, 100);
    prot_vars(0x8040, 0, 0, 0, 0x6F00, 0x2000, 0x0700);
    prot_orden(0x8200, 1);
    CHECK((int16_t)spr16(0x18010C) == -21 && (int16_t)spr16(0x180108) == 26, "la curva respeta el signo: -10 a -21 y 100 a 26");
    prot_vars(0x8040, 0, 0, 0, 0x4F00, 0x0400, 0x0700);
    prot_orden(0x8200, 1);
    CHECK((int16_t)spr16(0x18010C) == -10 && (int16_t)spr16(0x180108) == 0, "zoom 0x4F00: sin cambio; zoom 0x0400: la altura se pierde");
    /* Valores grandes, donde el exponente 1,891292 y la constante de la curva se notan (con 1,89 salen 216, -216 y 1597) */
    prot_entrada(0x1234, 0x1085, 100, -100);
    prot_vars(0x8040, 0, 0, 0, 0x6F00, 0x6F00, 0x0700);
    prot_orden(0x8200, 1);
    CHECK((int16_t)spr16(0x18010C) == 217 && (int16_t)spr16(0x180108) == -217, "la curva con 100 y -100 a zoom 0x6F00: 217 y -217");
    prot_entrada(0x1234, 0x1085, 300, 0);
    prot_vars(0x8040, 0, 0, 0, 0x8F00, 0x4F00, 0x0700);
    prot_orden(0x8200, 1);
    CHECK((int16_t)spr16(0x18010C) == 1604, "la curva con 300 a zoom 0x8F00: 1604");

    /* Volteo en x: invierte la x local y el bit 0x1000 */
    prot_entrada(0x1234, 0x1085, 10, -4);
    prot_vars(0xC040, 100, 50, 3, 0x6F00, 0x2000, 0x0700);
    prot_orden(0x8200, 1);
    prot_resultado(0x9400, 0x1234, -1 + 3 + 50, -21 + 100, 0x80 | 0x40 | 7, "volteo en x");

    /* Mantener la proporción (f2 & 0x14): el zoom de y es el de x, y el bit 0x4000 de los atributos */
    prot_vars(0x8054, 100, 50, 3, 0x6F00, 0x2000, 0x0700);
    prot_orden(0x8200, 1);
    prot_resultado(0xC400, 0x1234, -8 + 3 + 50, 21 + 100, 0x80 | 0x40 | 7, "mantener la proporción");

    /* Color: el modificador manda salvo con el color base 0xF o con la orden de sombra (byte bajo 1) */
    prot_entrada(0x1234, 0x108F, 10, -4);
    prot_vars(0x8060, 100, 50, 3, 0, 0, 0x0700);
    prot_orden(0x8200, 1);
    CHECK((spr16(0x180118) & 0x1F) == 0x0F, "color base 0xF: no se modifica");
    prot_entrada(0x1234, 0x1085, 10, -4);
    prot_orden(0x8201, 1);
    prot_resultado(0x8400, 0x1234, -4 + 50, 10 + 100, 0x80 | 0x60 | 5, "sombra (orden 0x8201): sin z ni modificador de color");
    prot_vars(0x8060, 100, 50, 3, 0, 0, 0x2000);
    prot_orden(0x8200, 1);
    CHECK((spr16(0x180118) & 0x1F) == 5, "un modificador de color mayor que 0x1F no se aplica");

    /* Lo que el chip lee: la ROM del programa, la RAM, la RAM de sprites; lo demás, 0 */
    w16(0x7FFFE, 0xABCD);
    m68k_wr16(&g, 0x107FFE, 0x1357);
    m68k_wr16(&g, 0x183FFE, 0x2468);
    CHECK(tmnt2_prot_leer_palabra(&g, 0x7FFFEu / 2) == 0xABCD && tmnt2_prot_leer_palabra(&g, 0x107FFEu / 2) == 0x1357 &&
          tmnt2_prot_leer_palabra(&g, 0x183FFEu / 2) == 0x2468, "lee la ROM, la RAM y los sprites");
    w16(0x80000, 0x1111);
    CHECK(tmnt2_prot_leer_palabra(&g, 0x80000u / 2) == 0 && tmnt2_prot_leer_palabra(&g, 0x108000u / 2) == 0 &&
          tmnt2_prot_leer_palabra(&g, 0x140000u / 2) == 0, "lo demás se lee 0 (la ROM por encima de 0x07FFFF también)");
}

static void t_k53245(void)
{
    io_preparar();
    /* El K053245 ve 0x800 bytes de los 0x4000: la palabra i del chip es la ((i & 7) << 1) | ((i >> 3) << 6) de la RAM */
    m68k_wr16(&g, 0x180000, 0x8001);          /* palabra 0 del sprite 0: activo y prioridad 1 */
    m68k_wr16(&g, 0x180018, 0x00E7);          /* palabra 6 del sprite 0: atributos 2 y color (palabra 12 de la RAM) */
    m68k_wr16(&g, 0x180002, 0x7777);          /* palabra 1 de la RAM: A1 no llega al chip */
    m68k_wr16(&g, 0x180080, 0x8003);          /* palabra 0 del sprite 1 (palabra 64 de la RAM) */
    m68k_wr16(&g, 0x183F90, 0x1357);          /* el último sprite (127, desde 0x183F80): su palabra 4 es la 4 * 2 = 8 de su bloque de 64 */
    CHECK(g.k53245_buf[0] == 0 && g.k53245_buf[8] == 0, "el búfer sigue vacío mientras el juego no toca el registro 6");
    m68k_wr8(&g, 0x5A000C, 0);                /* el byte alto del registro 6: copia */
    CHECK(g.k53245_buf[0] == 0x8001 && g.k53245_buf[6] == 0x00E7 && g.k53245_buf[8] == 0x8003, "copia la RAM de sprites al búfer: palabras 0 y 6 del sprite 0 y 0 del 1");
    CHECK(g.k53245_buf[1] == 0, "las palabras de la RAM que no llegan al chip no están en el búfer");
    CHECK(g.k53245_buf[127 * 8 + 4] == 0x1357, "el último sprite");
    m68k_wr8(&g, 0x5A000D, 0);                /* el byte bajo: limpia la palabra 0 de cada sprite */
    CHECK(g.k53245_buf[0] == 0 && g.k53245_buf[8] == 0 && g.k53245_buf[6] == 0x00E7 && g.k53245_buf[127 * 8 + 4] == 0x1357,
          "limpiar solo borra la palabra 0 de cada sprite");
    m68k_wr16(&g, 0x5A0004, 0x7788);          /* otros registros no tocan el búfer */
    CHECK(g.k53245_buf[6] == 0x00E7, "los demás registros no copian ni limpian");
    memset(g.k53245_buf, 0, sizeof g.k53245_buf);
    CHECK(m68k_rd16(&g, 0x5A000C) == 0 && g.k53245_buf[0] == 0x8001 && g.k53245_buf[8] == 0x8003, "leer el registro 6 también copia, y da 0");
    memset(g.k53245_buf, 0, sizeof g.k53245_buf);
    m68k_wr16(&g, 0x5A000E, 0);               /* A1 no está conectada: 0x5A000E es un espejo de 0x5A000C (palabra completa) */
    CHECK(g.k53245_buf[0] == 0 && g.k53245_buf[6] == 0x00E7, "el espejo copia y limpia");
}

static const char *carpeta_tmp = ".";           /* donde escribe el volcado de la prueba (argv[1]) */

/* --- El sonido (G5): el mapa del Z80, el YM2151, el K053260 y el audio --- */

/* El Z80 se prepara con el programa de zrom ya puesto: tmnt2_encender lo deja en reset (PC 0) con los chips a cero */
static void sonido_preparar(void)
{
    memset(&g, 0, sizeof g);
    w32(0, 0x00104B00u);
    w32(4, 0x00001000u);
    w16(0x1000, 0x60FE);
}

/* Muestras (izquierda y derecha) del anillo de audio de la placa, como las lee quien graba el WAV */
static size_t leer_audio(int16_t *dst, size_t max) { return tmnt2_audio_leer(&g, dst, max); }

static void t_sonido(void)
{
    /* Mapa del Z80: ROM 0x0000-0xEFFF (no se escribe), RAM 0xF000-0xF7FF y lo demás sin dispositivo (se lee 0xFF) */
    sonido_preparar();
    g.zrom[0x1234] = 0x5A;
    g.zrom[0xEFFF] = 0xA5;
    g.zrom[0xF000] = 0x77;                    /* fuera de la ventana de ROM: el Z80 ve RAM */
    g.zram[3] = 0x99;
    tmnt2_encender(&g, NULL);
    CHECK(g.zram[3] == 0 && g.z80.pc == 0 && g.nmi_linea == 1, "el encendido pone a cero la RAM del Z80 y deja el Z80 en reset");
    CHECK(z80_read(&g, 0x1234) == 0x5A && z80_read(&g, 0xEFFF) == 0xA5, "Z80: la ROM llega a 0xEFFF");
    z80_write(&g, 0x1234, 0x00);
    CHECK(z80_read(&g, 0x1234) == 0x5A, "Z80: la ROM no se escribe");
    z80_write(&g, 0xF000, 0x11);
    z80_write(&g, 0xF7FF, 0x22);
    CHECK(z80_read(&g, 0xF000) == 0x11 && z80_read(&g, 0xF7FF) == 0x22 && g.zram[0] == 0x11 && g.zram[0x7FF] == 0x22,
          "Z80: RAM de 0xF000 a 0xF7FF");
    CHECK(g.est_z80_sin_dispositivo == 0, "nada de eso es «sin dispositivo»");
    CHECK(z80_read(&g, 0xF900) == 0xFF && z80_read(&g, 0xFB00) == 0xFF && z80_read(&g, 0xFC00) == 0xFF && z80_read(&g, 0xFFFF) == 0xFF &&
          g.est_z80_sin_dispositivo == 4 && g.z80_ult_sin_dispositivo == 0xFFFF, "Z80: sin dispositivo se lee 0xFF y se cuenta");
    z80_write(&g, 0xF900, 0x55);
    CHECK(g.est_z80_sin_dispositivo == 5, "y escribir ahí tampoco hace nada");
    CHECK(z80_in(&g, 0x12) == 0xFF && g.est_z80_sin_dispositivo == 6, "el Z80 no tiene E/S");
    z80_out(&g, 0x12, 0);
    CHECK(g.est_z80_sin_dispositivo == 7, "ni salida");

    /* Latches con el 68000: el Z80 lee 0xFA00-0xFA01 (lo que el 68000 escribió en 0x5C0601 y 0x5C0603) y escribe 0xFA02-0xFA03 */
    m68k_wr8(&g, 0x5C0601, 0x5A);
    m68k_wr8(&g, 0x5C0603, 0xA5);
    CHECK(z80_read(&g, 0xFA00) == 0x5A && z80_read(&g, 0xFA01) == 0xA5 && g.est_z80_latch == 2, "K053260: el Z80 lee los latches del 68000");
    z80_write(&g, 0xFA02, 0x11);
    z80_write(&g, 0xFA03, 0x22);
    CHECK(m68k_rd8(&g, 0x5C0601) == 0x11 && m68k_rd8(&g, 0x5C0603) == 0x22 && g.est_z80_estado == 2,
          "K053260: el 68000 lee lo que el Z80 escribe en 0xFA02 y 0xFA03");
    z80_write(&g, 0xFA00, 0x99);
    CHECK(g.k53260[0] == 0x5A, "el Z80 no escribe los latches del 68000");

    /* YM2151: 0xF800 elige el registro (se lee 0xFF) y 0xF801 da el dato (escritura) o el estado (lectura); tras cada escritura el
     * chip queda ocupado 64 ciclos de su reloj (286 del 68000) y el bit 7 del estado lo dice */
    tmnt2_encender(&g, NULL);
    CHECK(z80_read(&g, 0xF800) == 0xFF && z80_read(&g, 0xF801) == 0x00, "YM2151: el estado en reposo es 0 y 0xF800 no se lee");
    g.zreloj = 1000;
    z80_write(&g, 0xF800, 0x20);
    z80_write(&g, 0xF801, 0xC7);
    CHECK(g.opm.reg[0x20] == 0xC7 && g.ym_dir == 0x20, "YM2151: el dato va al registro elegido");
    CHECK(g.ym_ocupado_fin == 1000 + 286, "ocupado 64 ciclos del YM = 286 del 68000 (%llu)", (unsigned long long)g.ym_ocupado_fin);
    g.zreloj = 1000 + 285;
    CHECK((z80_read(&g, 0xF801) & 0x80) == 0x80, "ocupado hasta el ciclo 286");
    g.zreloj = 1000 + 286;
    CHECK((z80_read(&g, 0xF801) & 0x80) == 0, "y libre desde ahí");

    /* Los timers: A cuenta (1024 - NA) x 64 ciclos del YM y B (256 - NB) x 1024; su bandera sube solo con el enable del registro 0x14 */
    tmnt2_encender(&g, NULL);
    z80_write(&g, 0xF800, 0x10); z80_write(&g, 0xF801, 0xFF);     /* NA = 1020 (con 0x11 = 0): 4 x 64 = 256 ciclos del YM = 1144 del 68000 */
    z80_write(&g, 0xF800, 0x14); z80_write(&g, 0xF801, 0x01);     /* carga A, sin enable de la bandera */
    tmnt2_sonido_hasta(&g, 1200);
    CHECK((g.ym_estado & 1) == 0, "timer A sin el enable de su bandera: no sube");
    tmnt2_encender(&g, NULL);
    z80_write(&g, 0xF800, 0x10); z80_write(&g, 0xF801, 0xFF);
    z80_write(&g, 0xF800, 0x14); z80_write(&g, 0xF801, 0x05);     /* carga A y enable de la bandera A */
    /* El periodo son 256 ciclos del YM = 1144,24 ciclos del 68000: 1144 el primero. Con el Z80 en NOP (8 ciclos cada uno), el tiempo del
     * Z80 solo toma múltiplos de 8: 1136 antes del desbordamiento y 1144 en él */
    tmnt2_sonido_hasta(&g, 1136);
    CHECK((g.ym_estado & 1) == 0 && (z80_read(&g, 0xF801) & 1) == 0, "timer A: todavía no (periodo de 1144 ciclos)");
    tmnt2_sonido_hasta(&g, 1144);
    CHECK((g.ym_estado & 1) == 1 && (z80_read(&g, 0xF801) & 1) == 1, "timer A: la bandera sube al desbordar");
    z80_write(&g, 0xF800, 0x14); z80_write(&g, 0xF801, 0x15);     /* reset de la bandera A, sigue cargado */
    CHECK((g.ym_estado & 1) == 0, "escribir el bit 4 del 0x14 baja la bandera A");
    tmnt2_sonido_hasta(&g, 1144 + 1136);
    CHECK((g.ym_estado & 1) == 0, "y no vuelve a subir hasta el periodo siguiente");
    tmnt2_sonido_hasta(&g, 1144 + 1144 + 8);
    CHECK((g.ym_estado & 1) == 1, "pero sí en él (el timer sigue corriendo)");
    tmnt2_encender(&g, NULL);
    z80_write(&g, 0xF800, 0x10); z80_write(&g, 0xF801, 0xFF);     /* NA = 1023 (los 2 bits bajos van en el registro 0x11): 64 ciclos del YM = 286 del 68000 */
    z80_write(&g, 0xF800, 0x11); z80_write(&g, 0xF801, 0x03);
    z80_write(&g, 0xF800, 0x14); z80_write(&g, 0xF801, 0x05);
    tmnt2_sonido_hasta(&g, 280);
    CHECK((g.ym_estado & 1) == 0, "timer A con NA de 10 bits: todavía no (periodo de 286 ciclos)");
    tmnt2_sonido_hasta(&g, 288);
    CHECK((g.ym_estado & 1) == 1, "timer A con NA de 10 bits: los 2 bits bajos del registro 0x11 cuentan");
    tmnt2_encender(&g, NULL);
    z80_write(&g, 0xF800, 0x12); z80_write(&g, 0xF801, 0xFF);     /* NB = 255: un periodo de 1024 ciclos del YM (4577 del 68000) */
    z80_write(&g, 0xF800, 0x14); z80_write(&g, 0xF801, 0x0A);     /* carga B y enable de la bandera B */
    /* El primer periodo es más corto: 16 - ((muestras + 1) & 15) = 15 muestras de 64 ciclos del YM = 4291 ciclos del 68000 (el ajuste
     * de MAME, medido en Sunset); el segundo ya es de 4577 y llega a 4291 + 4577 = 8868 */
    tmnt2_sonido_hasta(&g, 4288);
    CHECK((g.ym_estado & 2) == 0, "timer B: todavía no (el primer periodo es de 4291 ciclos)");
    tmnt2_sonido_hasta(&g, 4296);
    CHECK((g.ym_estado & 2) == 2 && (g.ym_estado & 1) == 0, "timer B: sube la bandera B y no la A");
    z80_write(&g, 0xF800, 0x14); z80_write(&g, 0xF801, 0x2A);     /* baja la bandera B, sigue cargado */
    tmnt2_sonido_hasta(&g, 8864);
    CHECK((g.ym_estado & 2) == 0, "timer B: el segundo periodo es de 4577 ciclos (todavía no)");
    tmnt2_sonido_hasta(&g, 8872);
    CHECK((g.ym_estado & 2) == 2, "timer B: y sube en él");
    z80_write(&g, 0xF800, 0x14); z80_write(&g, 0xF801, 0x00);     /* se paran los dos timers */
    z80_write(&g, 0xF800, 0x14); z80_write(&g, 0xF801, 0x20);
    CHECK(g.ym_b_proximo == ~(u64)0 && g.ym_a_proximo == ~(u64)0 && (g.ym_estado & 2) == 0, "parar los timers y bajar la bandera B");

    /* La IRQ que pide el 68000 (kludge 0x5C0604) y el Z80 en IM 1: la rutina de 0x0038 escribe en la RAM del Z80 */
    sonido_preparar();
    static const u8 programa[] = { 0x31, 0x00, 0xF8,             /* 0000 LD SP,0xF800 */
                                   0xED, 0x56,                   /* 0003 IM 1 */
                                   0xFB,                         /* 0005 EI */
                                   0x18, 0xFE };                 /* 0006 JR $ */
    static const u8 rutina[] = { 0x3E, 0x77,                     /* 0038 LD A,0x77 */
                                 0x32, 0x00, 0xF0,               /* 003A LD (0xF000),A */
                                 0xFB, 0xED, 0x4D };             /* 003D EI; RETI */
    memcpy(g.zrom, programa, sizeof programa);
    memcpy(g.zrom + 0x38, rutina, sizeof rutina);
    g.zrom[0x66] = 0xED; g.zrom[0x67] = 0x45;                     /* 0066 RETN: la rutina del NMI */
    tmnt2_encender(&g, NULL);
    tmnt2_sonido_hasta(&g, 400);
    CHECK(g.zram[0] == 0 && g.est_z80_irq == 0, "sin la IRQ del 68000 la rutina no corre");
    m68k_wr16(&g, 0x5C0604, 0x1111);
    CHECK(g.z80.irq == 1 && g.est_z80_irq == 1 && g.est_sonido == 1, "el kludge pide la IRQ del Z80");
    tmnt2_sonido_hasta(&g, 800);
    CHECK(g.zram[0] == 0x77 && g.est_z80_irq_acep == 1 && g.z80.irq == 0, "el Z80 atiende la IRQ (IM 1) una vez y la línea baja");
    tmnt2_sonido_hasta(&g, 4000);
    CHECK(g.est_z80_irq_acep == 1, "no la atiende dos veces");
    /* Con un NMI y una IRQ a la vez, el Z80 atiende primero el NMI (que apaga las interrupciones) y la IRQ queda esperando: ni se
     * cuenta como aceptada ni baja su línea hasta que RETN las vuelve a permitir */
    g.zram[0] = 0;
    g.z80.nmi = 1;
    g.z80.irq = 1;
    tmnt2_sonido_hasta(&g, g.zreloj + 1);
    CHECK(g.est_z80_irq_acep == 1 && g.z80.irq == 1 && g.z80.nmi == 0 && g.zram[0] == 0, "NMI e IRQ a la vez: entra el NMI y la IRQ espera (aceptadas %u)", (unsigned)g.est_z80_irq_acep);
    tmnt2_sonido_hasta(&g, g.zreloj + 400);
    CHECK(g.est_z80_irq_acep == 2 && g.z80.irq == 0 && g.zram[0] == 0x77, "y la IRQ entra después del RETN");

    /* El NMI: el K053260 lo pide con la subida de su pin SH1 (cada 4 disparos de 16 ticks = unos 286 ciclos del 68000), pero la
     * línea empieza en alto tras el reset y solo vuelve a bajar cuando el Z80 escribe 0xFC00 */
    sonido_preparar();
    tmnt2_encender(&g, NULL);
    tmnt2_sonido_hasta(&g, 5000);
    CHECK(g.est_z80_nmi == 0 && g.nmi_linea == 1, "tras el reset la línea NMI está alta: no hay NMI");
    z80_write(&g, 0xFC00, 0x00);
    CHECK(g.nmi_linea == 0 && g.nmi_fin == g.zreloj + 8, "0xFC00 baja la línea y la bloquea 4 T (8 ciclos)");
    u64 fin_bloqueo = g.nmi_fin;
    while (!g.est_z80_nmi && g.zreloj < 30000) tmnt2_sonido_hasta(&g, g.zreloj + 1);
    CHECK(g.est_z80_nmi == 1 && g.nmi_linea == 1, "la subida siguiente de SH1 pide un NMI");
    /* SH1 sube en los disparos 0, 4, 8... del temporizador: el disparo n cae en 16 (n + 1) ticks de 3,579545 MHz, en ciclos del 68000 */
    u64 esperado = 0;
    for (u32 m = 0; ; m++) {
        u64 t = 16ull * (4u * m + 1u) * 16000000u / 3579545u;
        if (t >= fin_bloqueo) { esperado = t; break; }
    }
    CHECK(g.zreloj >= esperado && g.zreloj < esperado + 16, "el NMI llega en la primera subida de SH1 tras el bloqueo (ciclo %llu, esperado %llu)",
          (unsigned long long)g.zreloj, (unsigned long long)esperado);
    tmnt2_sonido_hasta(&g, g.zreloj + 5000);
    CHECK(g.est_z80_nmi == 1, "y no hay otro hasta que el Z80 vuelva a escribir 0xFC00");
    z80_write(&g, 0xFC00, 0x00);
    tmnt2_sonido_hasta(&g, g.zreloj + 1000);
    CHECK(g.est_z80_nmi == 2, "con el aviso, el segundo");

    /* La carrera con que se colgaba el programa del sonido (G6): libera la línea con LD (0xFC00),A y espera el NMI siguiente con HALT y
     * las interrupciones apagadas. Una subida de SH1 en mitad de la instrucción, antes de su ciclo de escritura, encuentra la línea
     * todavía activa y no es un flanco; si se tomara por posterior, el NMI entraría antes del HALT, nadie volvería a liberar la línea y
     * el Z80 quedaría dormido para siempre. Aquí el LD empieza en el ciclo 340 y la segunda subida cae en el 357 */
    sonido_preparar();
    static const u8 carrera[] = { 0x31, 0x00, 0xF8 };             /* 0000 LD SP,0xF800  (10 T = 20 ciclos) */
    memcpy(g.zrom, carrera, sizeof carrera);                      /* 40 NOP (8 ciclos cada uno) y, en el ciclo 340, LD (0xFC00),A */
    g.zrom[0x2B] = 0x32; g.zrom[0x2C] = 0x00; g.zrom[0x2D] = 0xFC;
    g.zrom[0x2E] = 0x76;                                          /* 002E HALT */
    g.zrom[0x2F] = 0x18; g.zrom[0x30] = 0xFE;                     /* 002F JR $ */
    static const u8 nmi[] = { 0x21, 0x00, 0xF0, 0x34, 0xED, 0x45 };   /* 0066 LD HL,0xF000; INC (HL); RETN */
    memcpy(g.zrom + 0x66, nmi, sizeof nmi);
    tmnt2_encender(&g, NULL);
    tmnt2_sonido_hasta(&g, 339);
    CHECK(g.z80.pc == 0x2B && g.zreloj == 340, "el LD (0xFC00),A empieza en el ciclo 340 (PC %04X, ciclo %llu)", g.z80.pc, (unsigned long long)g.zreloj);
    tmnt2_sonido_hasta(&g, 3000);
    CHECK(g.est_z80_nmi == 1 && g.zram[0] == 1 && !g.z80.halted && g.z80.pc >= 0x2F && g.z80.pc <= 0x30,
          "la subida durante la instrucción no es un flanco: el NMI llega con el Z80 ya en HALT y lo despierta (NMI %u, RAM %02X, HALT %d, PC %04X)",
          (unsigned)g.est_z80_nmi, g.zram[0], g.z80.halted, g.z80.pc);
    /* Y el caso contrario: con la línea ya libre (tras una escritura a 0xFC00), una subida durante otro LD (0xFC00),A, antes de su
     * ciclo de escritura, sí es un flanco y da el NMI. LD SP (ciclos 0-20), LD (0xFC00),A (20-46, libera la línea), tres NOP (hasta el
     * 70) y el segundo LD (0xFC00),A (70-96): la subida del ciclo 71 cae dentro, antes de su escritura */
    static const u8 libre[] = { 0x31, 0x00, 0xF8, 0x32, 0x00, 0xFC, 0x00, 0x00, 0x00, 0x32, 0x00, 0xFC, 0x76 };
    sonido_preparar();
    memcpy(g.zrom, libre, sizeof libre);
    memcpy(g.zrom + 0x66, nmi, sizeof nmi);
    tmnt2_encender(&g, NULL);
    tmnt2_sonido_hasta(&g, 200);
    CHECK(g.est_z80_nmi == 1 && g.zram[0] == 1, "con la línea libre, una subida de SH1 antes de la escritura da el NMI (NMI %u, RAM %02X)",
          (unsigned)g.est_z80_nmi, g.zram[0]);

    /* Audio: una muestra cada 64 ciclos del reloj de los chips (3,579545 MHz): 55930 por segundo. Tonos del YM2151 y del K053260
     * contra una copia de cada chip con las mismas escrituras y la mezcla de MAME (YM2151 a 1,0 y K053260 a 0,75 por lado, hecha con
     * enteros: 4 ym + 3 k, redondeado) */
    sonido_preparar();
    tmnt2_encender(&g, NULL);
    CHECK(g.aud_n == 0, "sin ciclos no hay muestras");
    tmnt2_audio_hasta(&g, 16000000u);
    CHECK(g.aud_n == 55930u, "un segundo del 68000 son 55930 muestras (%llu)", (unsigned long long)g.aud_n);
    static int16_t buf[2 * 9000];
    size_t n = leer_audio(buf, 9000);
    int callado = 1;
    for (size_t i = 0; i < 2 * n; i++) if (buf[i]) callado = 0;
    CHECK(n == TMNT2_AUD_ANILLO && callado, "el anillo guarda las %u últimas y sin voces suenan a 0", (unsigned)TMNT2_AUD_ANILLO);
    CHECK(leer_audio(buf, 9000) == 0, "y lo leído no se entrega otra vez");

    sonido_preparar();
    for (u32 i = 0; i < 0x80; i++) g.kmuestras[0x1000 + i] = (u8)(i < 0x40 ? 0x30 + i : 0x100 - 0x30 - (i - 0x40));
    tmnt2_encender(&g, NULL);
    static Opm yespejo;
    static K260 kespejo;
    opm_iniciar(&yespejo);
    k260_reiniciar(&kespejo);
    static const u8 ym_reg[][2] = { { 0x20, 0xC7 }, { 0x28, 0x4A }, { 0x30, 0x00 }, { 0x38, 0x00 }, { 0x40, 0x01 }, { 0x48, 0x01 },
                                    { 0x50, 0x01 }, { 0x58, 0x01 }, { 0x60, 0x00 }, { 0x68, 0x00 }, { 0x70, 0x00 }, { 0x78, 0x00 },
                                    { 0x80, 0x1F }, { 0x88, 0x1F }, { 0x90, 0x1F }, { 0x98, 0x1F }, { 0xA0, 0x00 }, { 0xA8, 0x00 },
                                    { 0xB0, 0x00 }, { 0xB8, 0x00 }, { 0xC0, 0x00 }, { 0xC8, 0x00 }, { 0xD0, 0x00 }, { 0xD8, 0x00 },
                                    { 0xE0, 0x0F }, { 0xE8, 0x0F }, { 0xF0, 0x0F }, { 0xF8, 0x0F }, { 0x08, 0x78 } };
    for (size_t i = 0; i < sizeof ym_reg / sizeof ym_reg[0]; i++) {
        z80_write(&g, 0xF800, ym_reg[i][0]);
        z80_write(&g, 0xF801, ym_reg[i][1]);
        opm_escribir(&yespejo, ym_reg[i][0], ym_reg[i][1]);
    }
    static const u8 k_reg[][2] = { { 0x08, 0x00 }, { 0x09, 0x01 }, { 0x0A, 0x40 }, { 0x0B, 0x00 }, { 0x0C, 0x00 }, { 0x0D, 0x10 },
                                   { 0x0E, 0x00 }, { 0x0F, 0x7F }, { 0x2C, 0x01 }, { 0x2F, 0x02 }, { 0x2A, 0x01 }, { 0x28, 0x01 } };   /* pan 1: solo a la izquierda */
    for (size_t i = 0; i < sizeof k_reg / sizeof k_reg[0]; i++) {
        z80_write(&g, 0xFA00 + k_reg[i][0], k_reg[i][1]);
        k260_escribir(&kespejo, k_reg[i][0], k_reg[i][1]);
    }
    tmnt2_audio_hasta(&g, 60000u);          /* 209 muestras */
    n = leer_audio(buf, 9000);
    CHECK(n == 209 && g.aud_n == 209, "60000 ciclos son 209 muestras (%llu)", (unsigned long long)g.aud_n);
    long iguales = 0, con_ym = 0, con_k = 0;
    for (size_t s = 0; s < n; s++) {
        int32_t ym[2], k[2];
        opm_muestra(&yespejo, ym);
        k260_muestra(&kespejo, g.kmuestras, TMNT2_KMUESTRAS_TAM, k);
        for (int c = 0; c < 2; c++) {
            long t = 4L * ym[c] + 3L * k[c];                      /* 4 x (ym + 0,75 k) */
            long esperado = t >= 0 ? (t + 2) / 4 : -((-t + 2) / 4);
            if (esperado < -32768) esperado = -32768;
            if (esperado > 32767) esperado = 32767;
            if (buf[2 * s + (size_t)c] == esperado) iguales++;
            if (ym[c]) con_ym++;
            if (k[c]) con_k++;
        }
    }
    CHECK(iguales == 2 * (long)n, "la mezcla es YM2151 + 0,75 K053260 en cada lado: %ld de %ld muestras", iguales, 2 * (long)n);
    CHECK(con_ym > 100 && con_k > 100, "y las dos fuentes suenan en la prueba (YM2151 %ld, K053260 %ld muestras)", con_ym, con_k);
    long izq_distinta_de_der = 0;
    for (size_t s = 0; s < n; s++) if (buf[2 * s] != buf[2 * s + 1]) izq_distinta_de_der++;
    CHECK(izq_distinta_de_der > 100, "con la voz del K053260 solo a la izquierda, los dos lados no son iguales (%ld muestras)", izq_distinta_de_der);
    CHECK(z80_read(&g, 0xFA29) == k260_estado(&kespejo) && (z80_read(&g, 0xFA29) & 1), "el estado de las voces (0xFA29) lo da el K053260");
    CHECK(z80_read(&g, 0xFA2E) == 0, "0xFA2E no lee la ROM de muestras con el bit 0 del modo en 0");

    /* El audio se genera de forma perezosa, pero hasta el instante de cada acceso del Z80 que mira o cambia las voces: una voz que se
     * enciende en el ciclo 0 y se apaga en el 40000 suena en las ~139 primeras muestras y no en las siguientes, y una voz corta ya
     * terminó cuando el Z80 lee el estado mucho después */
    sonido_preparar();
    for (u32 i = 0; i < 0x80; i++) g.kmuestras[0x1000 + i] = (u8)(0x30 + i);
    tmnt2_encender(&g, NULL);
    static const u8 voz_larga[][2] = { { 0x08, 0x00 }, { 0x09, 0x01 }, { 0x0A, 0x40 }, { 0x0B, 0x00 }, { 0x0C, 0x00 }, { 0x0D, 0x10 },
                                       { 0x0E, 0x00 }, { 0x0F, 0x7F }, { 0x2C, 0x04 }, { 0x2F, 0x02 }, { 0x2A, 0x01 }, { 0x28, 0x01 } };
    for (size_t i = 0; i < sizeof voz_larga / sizeof voz_larga[0]; i++) z80_write(&g, 0xFA00 + voz_larga[i][0], voz_larga[i][1]);
    g.zreloj = 40000;
    z80_write(&g, 0xFA28, 0x00);                                  /* apaga la voz 0 en el ciclo 40000 */
    tmnt2_audio_hasta(&g, 60000u);
    n = leer_audio(buf, 9000);
    long antes = 0, despues = 0;
    for (size_t s = 0; s < n; s++) {
        if (buf[2 * s] || buf[2 * s + 1]) { if (s < 139) antes++; else despues++; }
    }
    CHECK(n == 209 && antes > 100 && despues == 0, "una voz encendida en el ciclo 0 y apagada en el 40000 suena hasta ahí: %ld muestras antes, %ld después", antes, despues);
    tmnt2_encender(&g, NULL);
    z80_write(&g, 0xFA00 + 0x08, 0xFF); z80_write(&g, 0xFA00 + 0x09, 0x0F);      /* tono máximo */
    z80_write(&g, 0xFA00 + 0x0A, 0x02); z80_write(&g, 0xFA00 + 0x0B, 0x00);      /* 2 muestras */
    z80_write(&g, 0xFA00 + 0x0D, 0x10); z80_write(&g, 0xFA00 + 0x0F, 0x7F);
    z80_write(&g, 0xFA00 + 0x2F, 0x02);
    z80_write(&g, 0xFA28, 0x01);
    g.zreloj = 20000;
    CHECK(z80_read(&g, 0xFA29) == 0, "el estado de las voces es el del instante de la lectura: la voz corta ya terminó (%02X)", z80_read(&g, 0xFA29));

    /* La lectura de la ROM de muestras por 0xFA2E (modo con el bit 0) avanza la dirección de la voz 0 */
    tmnt2_encender(&g, NULL);
    z80_write(&g, 0xFA00 + 0x0C, 0x00); z80_write(&g, 0xFA00 + 0x0D, 0x10); z80_write(&g, 0xFA00 + 0x0E, 0x00);
    z80_write(&g, 0xFA00 + 0x2F, 0x01);
    CHECK(z80_read(&g, 0xFA2E) == g.kmuestras[0x1000] && z80_read(&g, 0xFA2E) == g.kmuestras[0x1001], "0xFA2E lee la ROM de muestras desde el inicio de la voz 0");

    /* Reiniciar la placa reinicia el Z80 y los chips, y no toca la RAM del Z80 ni los latches (MAME: machine_reset) */
    z80_write(&g, 0xF000, 0x42);
    g.k53260[0] = 0x33;
    g.z80.pc = 0x1234;
    z80_write(&g, 0xF800, 0x20); z80_write(&g, 0xF801, 0xC7);
    tmnt2_reset(&g);
    CHECK(g.z80.pc == 0 && g.nmi_linea == 1, "el reinicio de la placa reinicia el Z80 (PC 0x%04X, línea NMI %d)", g.z80.pc, g.nmi_linea);
    CHECK(g.opm.reg[0x20] == 0xC0 && g.ym_dir == 0 && g.ym_a_proximo == ~(u64)0,
          "y el YM2151 (el registro 0x20 vuelve a su valor de reset, 0xC0: %02X)", g.opm.reg[0x20]);
    CHECK(g.zram[0] == 0x42 && g.k53260[0] == 0x33, "pero no toca la RAM del Z80 ni los latches");
}

static void t_oraculo(void)
{
    char ruta[600];
    snprintf(ruta, sizeof ruta, "%s/tmnt2_test_volcado.txt", carpeta_tmp);
    io_preparar();
    w16(0x1000, 0x60FE);
    tmnt2_encender(&g, NULL);
    CHECK(tmnt2_oraculo_activo == 0, "sin volcado abierto, no se anota nada");
    m68k_wr8(&g, 0x1C0201, 0x02);            /* no se anota: el volcado no está abierto */
    CHECK(tmnt2_oraculo_abrir(&g, ruta, "tmnt2", 2) == 0 && tmnt2_oraculo_activo == 1, "abre el volcado");
    m68k_wr8(&g, 0x1C0201, 0x06);
    m68k_wr16(&g, 0x1C0300, 0x0102);
    m68k_wr8(&g, 0x5C0601, 0x5A);
    m68k_wr16(&g, 0x5C0604, 0x1111);
    m68k_wr16(&g, 0x140000, 0x2222);        /* no está declarado */
    z80_write(&g, 0xF801, 0x2A);            /* el YM2151 */
    z80_write(&g, 0xF000, 0x01);            /* la RAM del Z80: no está declarada como evento */
    z80_write(&g, 0xFA05, 0x07);            /* el K053260 */
    z80_write(&g, 0xFC00, 0x00);            /* el aviso del NMI */
    z80_write(&g, 0x0000, 0x55);            /* la ROM: no se escribe, no se anota */
    (void)m68k_rd8(&g, 0x1C0103);
    (void)m68k_rd16(&g, 0x1C0102);
    (void)m68k_rd16(&g, 0x1C0000);          /* no está declarado */
    tmnt2_oraculo_cerrar();
    CHECK(tmnt2_oraculo_activo == 0, "cierra el volcado");
    FILE *f = fopen(ruta, "rb");
    CHECK(f != NULL, "el archivo existe");
    if (f) {
        size_t n = fread(salida_volcado, 1, sizeof salida_volcado - 1, f);
        fclose(f);
        salida_volcado[n] = 0;
        CHECK(strstr(salida_volcado, "# oraculo 1\n# juego tmnt2\n# set tmnt2\n") == salida_volcado, "la cabecera empieza como pide el formato");
        CHECK(strstr(salida_volcado, "# hash adler32\n# region ram main 104000 4000\n# region spr main 180000 4000\n# region pal main 140000 1000\n"), "regiones declaradas");
        CHECK(strstr(salida_volcado, "W 0 main 1c0201 06\nW 0 main 1c0300 0102\nW 0 main 5c0601 5a\nW 0 main 5c0604 1111\n"), "escrituras anotadas, byte y palabra");
        CHECK(strstr(salida_volcado, "# region pal main 140000 1000\n# region zram audio f000 800\n"), "la RAM del Z80 es una región (G5)");
        CHECK(strstr(salida_volcado, "# observa W audio f800 f801\n# observa W audio fa00 fa2f\n# observa W audio fc00 fc00\n"), "y las escrituras del Z80 se observan");
        CHECK(strstr(salida_volcado, "W 0 audio f801 2a\nW 0 audio fa05 07\nW 0 audio fc00 00\n"), "escrituras del Z80 anotadas");
        CHECK(!strstr(salida_volcado, "W 0 audio f000") && !strstr(salida_volcado, "W 0 audio 0000"), "la RAM y la ROM del Z80 no se anotan como eventos");
        CHECK(!strstr(salida_volcado, "W 0 main 140000"), "la paleta no se anota como evento");
        CHECK(strstr(salida_volcado, "R 0 main 1c0103 f3\nR 0 main 1c0102 00f3\n"), "lecturas anotadas con su ancho");
        CHECK(!strstr(salida_volcado, "1c0000"), "lo no declarado no se anota");
        CHECK(strstr(salida_volcado, "# fin cuadros 0 fotogramas 0\n"), "el pie cuenta los cuadros tomados");
    }
    remove(ruta);
}

/* --- G7: el guardado de estado --- */

static size_t leer_archivo(const char *ruta, u8 *buf, size_t max)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) return 0;
    size_t n = fread(buf, 1, max, f);
    fclose(f);
    return n;
}

static void escribir_archivo(const char *ruta, const u8 *buf, size_t n)
{
    FILE *f = fopen(ruta, "wb");
    if (!f) return;
    fwrite(buf, 1, n, f);
    fclose(f);
}

static void le32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }

/* Cargar `n` bytes de `buf` como archivo de estado tiene que fallar con ese texto en el mensaje y dejar la placa como estaba */
static void estado_rechazado(const u8 *buf, size_t n, const char *texto, const char *caso)
{
    static Tmnt2 antes;
    char ruta[600], err[256] = "";
    snprintf(ruta, sizeof ruta, "%s/tmnt2_test_estado_malo.sav", carpeta_tmp);
    escribir_archivo(ruta, buf, n);
    memcpy(&antes, &g, sizeof g);
    CHECK(tmnt2_estado_cargar(&g, ruta, err, sizeof err) == 1 && strstr(err, texto), "%s: se rechaza (%s)", caso, err);
    CHECK(memcmp(&antes, &g, sizeof g) == 0, "%s: la placa queda como estaba", caso);
    remove(ruta);
}

static void t_estado(void)
{
    static Tmnt2 guardado, seguido;
    static u8 archivo[1u << 20], malo[1u << 20];
    char ruta[600], err[256] = "";
    snprintf(ruta, sizeof ruta, "%s/tmnt2_test_estado.sav", carpeta_tmp);

    /* El 68000 suma en la RAM en un bucle (ADDQ.W #1,$104000 / BRA.S) y el Z80 suma en la suya (LD HL,$F000 / INC (HL) / JR) */
    memset(&g, 0, sizeof g);
    w32(0, 0x00104B00u);
    w32(4, 0x00001000u);
    w16(0x1000, 0x5279); w32(0x1002, 0x00104000u); w16(0x1006, 0x60F8);
    static const u8 z80[] = { 0x21, 0x00, 0xF0, 0x34, 0x18, 0xFD };
    memcpy(g.zrom, z80, sizeof z80);
    g.kmuestras[5] = 0x5A;
    tmnt2_encender(&g, NULL);
    for (int i = 0; i < 3; i++) tmnt2_cuadro(&g);

    CHECK(tmnt2_estado_guardar(&g, ruta, err, sizeof err) == 0, "guarda el estado: %s", err);
    memcpy(&guardado, &g, sizeof g);
    for (int i = 0; i < 4; i++) tmnt2_cuadro(&g);
    memcpy(&seguido, &g, sizeof g);
    CHECK(seguido.cuadros == 7 && memcmp(seguido.ram, guardado.ram, sizeof g.ram) != 0, "entre los 3 y los 7 cuadros la RAM cambia");

    size_t n = leer_archivo(ruta, archivo, sizeof archivo);
    CHECK(n > 24 && n < 100000, "el estado comprimido es chico (%lu bytes de %lu)", (unsigned long)n, (unsigned long)sizeof g);

    /* Cargar sobre una placa que cambió: vuelve lo guardado; las ROM y los punteros son los que tenía */
    u32 marca = 0;
    memset(g.ram, 0xAA, sizeof g.ram);
    g.cyc = 5;
    g.trace = &marca;
    g.video = (struct Tmnt2Video *)&marca;
    CHECK(tmnt2_estado_cargar(&g, ruta, err, sizeof err) == 0, "carga el estado: %s", err);
    CHECK(g.trace == &marca && (void *)g.video == (void *)&marca, "los punteros de la placa no se cargan");
    CHECK(g.rom[0x1006] == 0x60 && g.zrom[3] == 0x34 && g.kmuestras[5] == 0x5A, "ni las ROM");
    g.trace = NULL;
    g.video = NULL;
    CHECK(memcmp(&g, &guardado, sizeof g) == 0, "lo cargado es lo que se guardó");
    for (int i = 0; i < 4; i++) tmnt2_cuadro(&g);
    CHECK(memcmp(&g, &seguido, sizeof g) == 0, "seguir después de cargar da lo mismo que no haber cortado");

    /* Los rechazos */
    g.rom[0x2000] ^= 1;
    estado_rechazado(archivo, n, "otro set", "otro programa");
    g.rom[0x2000] ^= 1;
    memcpy(malo, archivo, n); malo[0] ^= 1;
    estado_rechazado(malo, n, "no es un estado", "magia cambiada");
    memcpy(malo, archivo, n); malo[4] += 1;
    estado_rechazado(malo, n, "otra versión", "otra versión del formato");
    memcpy(malo, archivo, n); malo[8] += 1;
    estado_rechazado(malo, n, "otra versión", "otro tamaño de la estructura");
    memcpy(malo, archivo, n); malo[n - 1] ^= 1;
    estado_rechazado(malo, n, "dañado", "un byte cambiado");
    size_t p = 24;                                 /* el primer tramo con bytes: ahí un cambio no descuadra las tandas */
    while (p + 8 < n && !(archivo[p] | archivo[p + 1] | archivo[p + 2] | archivo[p + 3])) p += 8;
    memcpy(malo, archivo, n); malo[p + 4] ^= 1;
    estado_rechazado(malo, n, "dañado", "un byte cambiado dentro de un tramo");
    estado_rechazado(archivo, n - 1, "truncado", "un byte menos");
    estado_rechazado(archivo, 23, "no es un estado", "más corto que la cabecera");

    /* Con la comprobación del contenido bien pero las tandas mal: ni se sale de la estructura ni se da por bueno */
    static const u32 tandas[][3] = { { 0xFFFFFFFFu, 0, 0 }, { 0, 0xFFFFFFFFu, 0 }, { 0, 16, 0 }, { 4, 0, 0 } };
    for (int i = 0; i < 4; i++) {
        memcpy(malo, archivo, 24);
        for (int j = 0; j < 3; j++) le32(malo + 24 + 4 * j, tandas[i][j]);
        le32(malo + 16, tmnt2_crc32(malo + 24, 12));
        le32(malo + 20, 12);
        estado_rechazado(malo, 36, "dañado", "tandas que no cuadran");
    }
    memcpy(malo, archivo, n);
    le32(malo + n, 0);                             /* sobran 4 bytes después de la última tanda */
    le32(malo + 16, tmnt2_crc32(malo + 24, n + 4 - 24));
    le32(malo + 20, (u32)(n + 4 - 24));
    estado_rechazado(malo, n + 4, "dañado", "bytes de más");

    CHECK(tmnt2_estado_cargar(&g, "no/existe.sav", err, sizeof err) == 1 && strstr(err, "no se pudo abrir"), "un archivo que no está: %s", err);
    CHECK(tmnt2_estado_guardar(&g, "no/existe/x.sav", err, sizeof err) == 1 && strstr(err, "no se pudo crear"), "no se puede crear: %s", err);
    remove(ruta);
}

/* --- G7: el teclado y el remuestreo del programa de juego --- */

static int pulsada_de_prueba(void *ctx, int vk) { return ((const u8 *)ctx)[vk]; }

static void t_teclado(void)
{
    /* Ninguna tecla hace dos cosas; cada jugador tiene sus siete controles y hay cuatro monedas */
    int veces[256] = { 0 }, repetidas = 0;
    u8 puertos[4] = { 0, 0, 0, 0 }, monedas = 0;
    for (const Tmnt2Tecla *t = tmnt2_teclas; t->vk; t++) {
        veces[t->vk]++;
        if (t->jugador < 0) monedas |= t->bit; else puertos[t->jugador] |= t->bit;
    }
    for (int i = 0; i < T2_ORDENES; i++) veces[tmnt2_orden_tecla[i]]++;
    for (int i = 0; i < 256; i++) repetidas += veces[i] > 1;
    CHECK(repetidas == 0, "%d teclas hacen más de una cosa", repetidas);
    CHECK(monedas == 0x0F && puertos[0] == 0xBF && puertos[1] == 0xBF && puertos[2] == 0xBF && puertos[3] == 0xBF, "faltan controles");

    u8 k[256];
    memset(k, 0, sizeof k);
    memset(&g, 0, sizeof g);
    k[T2_VK_IZQ] = k['Z'] = k['1'] = 1;           /* jugador 1 */
    k['M'] = 1;                                   /* jugador 2 */
    k[T2_VK_NUM0] = 1;                            /* jugador 3 */
    k['B'] = 1;                                   /* jugador 4 */
    k['5'] = k['8'] = 1;                          /* monedas 1 y 4 */
    g.monedas = 0x20;                             /* un botón de servicio pulsado por otro lado: no es del teclado */
    tmnt2_teclado_aplicar(&g, 4, 1, pulsada_de_prueba, k);
    CHECK(g.pulsado[0] == 0x91 && g.pulsado[1] == 0x20 && g.pulsado[2] == 0x10 && g.pulsado[3] == 0x20, "cuatro jugadores: %02x %02x %02x %02x",
          g.pulsado[0], g.pulsado[1], g.pulsado[2], g.pulsado[3]);
    CHECK(g.monedas == 0x29, "monedas 1 y 4 sin tocar el servicio: %02x", g.monedas);
    tmnt2_teclado_aplicar(&g, 2, 0, pulsada_de_prueba, k);
    CHECK(g.pulsado[0] == 0x11 && g.pulsado[1] == 0x20 && g.pulsado[2] == 0 && g.pulsado[3] == 0, "dos jugadores sin Start: %02x %02x %02x %02x",
          g.pulsado[0], g.pulsado[1], g.pulsado[2], g.pulsado[3]);
    CHECK(g.monedas == 0x21, "sin la moneda 4: %02x", g.monedas);
    memset(k, 0, sizeof k);
    tmnt2_teclado_aplicar(&g, 4, 1, pulsada_de_prueba, k);
    CHECK(g.pulsado[0] == 0 && g.pulsado[1] == 0 && g.monedas == 0x20, "al soltar las teclas se sueltan los botones");

    /* Las órdenes solo cuando la tecla pasa de suelta a pulsada */
    u8 antes[T2_ORDENES] = { 0 };
    k[T2_VK_F5] = 1;
    CHECK(tmnt2_teclado_ordenes(antes, pulsada_de_prueba, k) == 1u << T2_GUARDAR, "F5 guarda");
    CHECK(tmnt2_teclado_ordenes(antes, pulsada_de_prueba, k) == 0, "sostenida no repite");
    k[T2_VK_F5] = 0;
    CHECK(tmnt2_teclado_ordenes(antes, pulsada_de_prueba, k) == 0, "soltar no es orden");
    k[T2_VK_F5] = k[T2_VK_F7] = k[T2_VK_ESC] = 1;
    CHECK(tmnt2_teclado_ordenes(antes, pulsada_de_prueba, k) == ((1u << T2_GUARDAR) | (1u << T2_CARGAR) | (1u << T2_SALIR)), "varias a la vez");
}

static void t_remuestreo(void)
{
    enum { N = 55930, TROZO = 945 };
    static int16_t entrada[2 * N], de_una[2 * 50000], a_trozos[2 * 50000];
    static Tmnt2Remuestreo r;
    for (int i = 0; i < N; i++) {                 /* izquierda: un diente de sierra; derecha: constante */
        entrada[2 * i] = (int16_t)(i % 200 * 100 - 10000);
        entrada[2 * i + 1] = 1234;
    }

    /* Un segundo de la placa son un segundo de la tarjeta */
    tmnt2_remuestreo_iniciar(&r, TMNT2_AUD_FRECUENCIA, 48000);
    size_t total_sal = 0;
    for (int i = 0; i < N; i += 16000) {
        tmnt2_remuestreo_meter(&r, entrada + 2 * i, (size_t)(N - i < 16000 ? N - i : 16000));
        total_sal += tmnt2_remuestreo_sacar(&r, de_una + 2 * total_sal, 50000 - total_sal);
    }
    CHECK(total_sal >= 47998 && total_sal <= 48000, "un segundo: %lu muestras", (unsigned long)total_sal);
    CHECK(de_una[1] == 1234 && de_una[2 * 30000 + 1] == 1234 && de_una[2 * (total_sal - 1) + 1] == 1234, "una constante sale igual");

    /* En trozos de un cuadro, y sacando de a poco, sale lo mismo que antes */
    tmnt2_remuestreo_iniciar(&r, TMNT2_AUD_FRECUENCIA, 48000);
    size_t t = 0;
    for (int i = 0; i < N; i += TROZO) {
        tmnt2_remuestreo_meter(&r, entrada + 2 * i, (size_t)(N - i < TROZO ? N - i : TROZO));
        size_t k;
        while ((k = tmnt2_remuestreo_sacar(&r, a_trozos + 2 * t, 100)) > 0) t += k;
    }
    CHECK(t == total_sal, "a trozos salen %lu muestras y de una %lu", (unsigned long)t, (unsigned long)total_sal);
    int lejos = 0;
    for (size_t i = 0; i < t && i < total_sal; i++) {
        int d = a_trozos[2 * i] - de_una[2 * i];
        if (d < -1 || d > 1) lejos++;             /* 1 de margen: el redondeo de la posición */
    }
    CHECK(lejos == 0, "%d muestras distintas según cómo se trocee", lejos);

    /* La interpolación: con la razón 2 salen las muestras pares; con 1/2, también las medias */
    static const int16_t rampa[] = { 0, 0, 100, 0, 200, 0, 300, 0, 400, 0 };
    int16_t sal[40];
    tmnt2_remuestreo_iniciar(&r, 96000, 48000);
    tmnt2_remuestreo_meter(&r, rampa, 5);
    CHECK(tmnt2_remuestreo_sacar(&r, sal, 20) == 2 && sal[0] == 0 && sal[2] == 200, "a la mitad de frecuencia");
    tmnt2_remuestreo_iniciar(&r, 24000, 48000);
    tmnt2_remuestreo_meter(&r, rampa, 5);
    CHECK(tmnt2_remuestreo_sacar(&r, sal, 20) == 8 && sal[0] == 0 && sal[2] == 50 && sal[14] == 350, "al doble de frecuencia");

    /* Meter más de lo que cabe no se sale: se queda con lo último */
    static int16_t mucho[2 * (T2_REM_CAP + 100)];
    mucho[2 * (T2_REM_CAP + 99)] = 777;
    tmnt2_remuestreo_iniciar(&r, 48000, 48000);
    tmnt2_remuestreo_meter(&r, mucho, T2_REM_CAP + 100);
    CHECK(r.n == T2_REM_CAP && r.cola[2 * (T2_REM_CAP - 1)] == 777, "se queda con las últimas %u", T2_REM_CAP);
}

int main(int argc, char **argv)
{
    if (argc > 1) carpeta_tmp = argv[1];
    t_crc32();
    t_entrelazar();
    t_sets_y_errores();
    t_bus();
    t_cpu();
    t_io();
    t_eeprom();
    t_irq_y_watchdog();
    t_prot();
    t_k53245();
    t_sonido();
    t_oraculo();
    t_estado();
    t_teclado();
    t_remuestreo();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
