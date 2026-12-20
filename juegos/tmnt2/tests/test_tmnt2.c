/*
 * Pruebas de G1 de TMNT2 sin ROM de ningún juego: el CRC-32, el entrelazado del programa del 68000, la lista de sets, los
 * errores del cargador, el bus de la placa (ROM, RAM y lo que no tiene dispositivo) y el 68000 corriendo sobre ese bus.
 * Las pruebas con tus ROM (los 7 sets, y la ROM del 68000 contra MAME) están en test_tmnt2.py.
 *
 *   clang -std=c99 -Wall -Wextra -I ../src -I ../../../nucleos/m68k -I ../../../nucleos/sha1 -o test_tmnt2 test_tmnt2.c \
 *         ../src/tmnt2_load.c ../src/tmnt2_bus.c ../../../nucleos/m68k/m68k.c ../../../nucleos/sha1/sha1.c && ./test_tmnt2
 */
#include <stdio.h>
#include <string.h>

#include "tmnt2_load.h"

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

    tmnt2_encender(&g);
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

    /* Sin dispositivo: una lectura de 0x1C0102 (la entrada de la EEPROM, de G2) cuenta y da 0 */
    w16(0x1000, 0x3039); w16(0x1002, 0x001C); w16(0x1004, 0x0102);    /* MOVE.W $1C0102.L,D0 (antes del reset: la cola de prefetch sale de aquí) */
    g.ram[0] = 0x55; g.exc_count[VEC_TRAP0] = 3; g.unmapped = 9;
    tmnt2_encender(&g);
    CHECK(g.ram[0] == 0 && g.exc_count[VEC_TRAP0] == 0 && g.unmapped == 0, "el encendido limpia la RAM y los contadores");
    g.cpu.d[0] = 0xFFFFFFFFu;
    m68k_step(&g);
    CHECK((g.cpu.d[0] & 0xFFFF) == 0 && g.unmapped == 1 && g.ult_sin_dispositivo == 0x1C0102,
          "MOVE.W $1C0102,D0: lee 0 y se cuenta como sin dispositivo (D0 %08X)", (unsigned)g.cpu.d[0]);
}

int main(void)
{
    t_crc32();
    t_entrelazar();
    t_sets_y_errores();
    t_bus();
    t_cpu();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
