/*
 * Pruebas de G1 y G2 de TMNT2 sin ROM de ningún juego: el CRC-32, el entrelazado del programa del 68000, la lista de sets, los
 * errores del cargador, el bus de la placa (ROM, RAM y lo que no tiene dispositivo), el 68000 corriendo sobre ese bus, y la E/S
 * (entradas, monedas, EEPROM, watchdog, IRQ de nivel 4, el control de cuadro y el volcado del oráculo). Las pruebas con tus
 * ROM (los 7 sets, la ROM del 68000 contra MAME y los volcados) están en test_tmnt2.py.
 *
 *   clang -std=c99 -Wall -Wextra -I ../src -I ../../../nucleos/m68k -I ../../../nucleos/sha1 -I ../../../nucleos/er5911 \
 *         -o test_tmnt2 test_tmnt2.c ../src/tmnt2_load.c ../src/tmnt2_bus.c ../src/tmnt2_io.c ../src/tmnt2_placa.c \
 *         ../src/tmnt2_oraculo.c ../../../nucleos/m68k/m68k.c ../../../nucleos/sha1/sha1.c \
 *         ../../../nucleos/er5911/eeprom_er5911.c && ./test_tmnt2
 */
#include <stdio.h>
#include <string.h>

#include "tmnt2_io.h"
#include "tmnt2_load.h"
#include "tmnt2_oraculo.h"
#include "tmnt2_placa.h"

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
static const char *carpeta_tmp = ".";           /* donde escribe el volcado de la prueba (argv[1]) */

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
        CHECK(strstr(salida_volcado, "# hash adler32\n# region ram main 104000 4000\n# region pal main 140000 1000\n"), "regiones declaradas");
        CHECK(strstr(salida_volcado, "W 0 main 1c0201 06\nW 0 main 1c0300 0102\nW 0 main 5c0601 5a\nW 0 main 5c0604 1111\n"), "escrituras anotadas, byte y palabra");
        CHECK(!strstr(salida_volcado, "W 0 main 140000"), "la paleta no se anota como evento");
        CHECK(strstr(salida_volcado, "R 0 main 1c0103 f3\nR 0 main 1c0102 00f3\n"), "lecturas anotadas con su ancho");
        CHECK(!strstr(salida_volcado, "1c0000"), "lo no declarado no se anota");
        CHECK(strstr(salida_volcado, "# fin cuadros 0 fotogramas 0\n"), "el pie cuenta los cuadros tomados");
    }
    remove(ruta);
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
    t_oraculo();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
