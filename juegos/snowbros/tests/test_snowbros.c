/*
 * Pruebas de G1 de Snow Bros sin ROM de ningún juego: el entrelazado del programa del 68000, la lista de sets, los errores del
 * cargador, el bus de la placa (ROM, RAM y lo que no tiene dispositivo) y el 68000 corriendo sobre ese bus. Las pruebas con tus
 * ROM (los 6 sets y la ROM del 68000 contra MAME) están en test_snowbros.py.
 *
 *   clang -std=c99 -Wall -Wextra -I ../src -I ../../../nucleos/m68k -I ../../../nucleos/sha1 -I ../../../nucleos/crc32 \
 *         -o test_snowbros test_snowbros.c ../src/snowbros_load.c ../src/snowbros_bus.c ../../../nucleos/m68k/m68k.c \
 *         ../../../nucleos/sha1/sha1.c ../../../nucleos/crc32/crc32.c && ./test_snowbros
 */
#include <stdio.h>
#include <string.h>

#include "snowbros_load.h"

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
    CHECK(g.unmapped == 0, "sin contarlo");

    static const u32 huecos[] = { 0x040000, 0x080000, 0x104000, 0x200000, 0x400000, 0x500006, 0xC00000, 0xFFFFFE };
    for (size_t i = 0; i < sizeof huecos / sizeof huecos[0]; i++) {
        u32 antes = g.unmapped;
        CHECK(m68k_rd16(&g, huecos[i]) == 0 && m68k_rd8(&g, huecos[i]) == 0 && m68k_fetch(&g, huecos[i]) == 0,
              "%06x sin dispositivo se lee como 0", (unsigned)huecos[i]);
        CHECK(g.unmapped == antes + 3 && g.ult_sin_dispositivo == huecos[i], "y se cuenta (%06x)", (unsigned)huecos[i]);
        m68k_wr16(&g, huecos[i], 0x1234);
        m68k_wr8(&g, huecos[i], 0x56);
        CHECK(g.unmapped == antes + 5, "las escrituras también (%06x)", (unsigned)huecos[i]);
    }

    g.cyc = 0;
    g.unmapped = 0;
    CHECK(m68k_peek16(&g, SB_RAM_BASE) == 0xA55A && m68k_peek16(&g, 0x600000) == 0 && g.cyc == 0 && g.unmapped == 0,
          "mirar la memoria no cuesta ciclos ni cuenta");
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
    w16(0x20A, 0x3239);                     /* move.w $600000.l,d1 (la paleta: sin dispositivo en G1) */
    w32(0x20C, 0x600000);
    w16(0x210, 0x60F0);                     /* bra.s $202 */
    m68k_reset(&g);
    CHECK(g.cpu.pc == 0x200 && (g.cpu.a[7] & 0xFFFFFF) == SB_RAM_BASE + SB_RAM_TAM - 2 && g.cyc == 40,
          "reset: PC=%06X SSP=%06X ciclos=%llu", (unsigned)g.cpu.pc, (unsigned)g.cpu.a[7], (unsigned long long)g.cyc);
    for (int i = 0; i < 1 + 3 * 4; i++) m68k_step(&g);    /* moveq y tres vueltas del bucle */
    CHECK(ram16(SB_RAM_BASE) == 3, "el contador llega a 3: %u", (unsigned)ram16(SB_RAM_BASE));
    CHECK(g.unmapped == 3 && g.ult_sin_dispositivo == 0x600000, "tres lecturas sin dispositivo: %u en %06x",
          (unsigned)g.unmapped, (unsigned)g.ult_sin_dispositivo);
    CHECK(!g.cpu.halted, "no se detiene");
}

int main(int argc, char **argv)
{
    const char *carpeta = argc > 1 ? argv[1] : ".";
    t_entrelazar();
    t_sets_y_errores(carpeta);
    t_imagen(carpeta);
    t_bus();
    t_cpu();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
