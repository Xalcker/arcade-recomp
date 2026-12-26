/*
 * Pruebas de Pac-Man sin las ROM de ningún juego: el cargador, el mapa del Z80 con sus espejos y las entradas. Las pruebas con tus
 * ROM están en test_puckman.py, que también compila y corre este programa (recibe una carpeta donde escribir).
 */
#include <stdio.h>
#include <string.h>

#include "bus_z80.h"
#include "puckman_load.h"
#include "puckman_placa.h"

static Puckman g;

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

/* Los archivos de cada set, con su CRC-32 y su SHA-1, se comparan con la ficha y con tus ROM en test_puckman.py */
static void t_sets(const char *carpeta)
{
    int piratas = 0;
    CHECK(puckman_roms.n == 41, "son 41 sets, no %d", puckman_roms.n);
    for (int i = 0; i < puckman_roms.n; i++) {
        const ArcadeSet *s = &puckman_roms.sets[i];
        const int pirata = !!(s->opciones & PM_PLACA_PIRATA);
        piratas += pirata;
        CHECK(roms_fin(&puckman_roms, s, PM_REG_PROG) <= (pirata ? PM_ROM_TAM : PM_ROM_BLOQUE), "%s: el programa no cabe", s->set);
        CHECK(roms_fin(&puckman_roms, s, PM_REG_GFX) == PM_GFX_TAM, "%s: gráficos", s->set);
        CHECK(roms_fin(&puckman_roms, s, PM_REG_PROMS) == PM_PROMS_TAM, "%s: colores", s->set);
        CHECK(roms_fin(&puckman_roms, s, PM_REG_ONDAS) == PM_ONDAS_TAM, "%s: ondas", s->set);
    }
    CHECK(piratas == 6, "son 6 sets de la placa pirata, no %d", piratas);

    char err[512] = "";
    memset(g.rom, 0x55, sizeof g.rom);
    CHECK(puckman_cargar_set(&g, carpeta, "mspacman", err, sizeof err) == 1 && strstr(err, "set desconocido: mspacman"),
          "Ms. Pac-Man no es un set de aquí: «%s»", err);
    CHECK(puckman_cargar_set(&g, "no_existe", "puckman", err, sizeof err) == 1 && strstr(err, "no se pudo abrir"),
          "sin carpeta: «%s»", err);
    CHECK(g.rom[0] == 0x55 && g.rom[PM_ROM_TAM - 1] == 0x55, "y no se toca la ROM que hubiera");
}

static void t_imagen(const char *carpeta)
{
    static const u8 bytes[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    char ruta[1024], err[512] = "";
    snprintf(ruta, sizeof ruta, "%s/imagen.bin", carpeta);
    FILE *f = fopen(ruta, "wb");
    CHECK(f != NULL, "no se pudo escribir %s", ruta);
    if (!f) return;
    fwrite(bytes, 1, sizeof bytes, f);
    fclose(f);
    memset(&g, 0xAA, sizeof g);
    CHECK(puckman_cargar_imagen(&g, ruta, err, sizeof err) == 0, "imagen de 8 bytes: «%s»", err);
    CHECK(g.rom[7] == 8 && g.rom[8] == 0 && g.rom[0x4000] == 0 && g.gfx[0] == 0, "la imagen va al principio y lo demás queda en 0");
    CHECK(g.rom[0x8000] == 1 && g.rom[0x8007] == 8, "en 0x8000 se repite");
    CHECK(g.dsw1 == 0xC9, "con los interruptores de fábrica: %02x", g.dsw1);
}

static u8 lee(u16 a) { return z80_read(&g, a); }

/* Cada dirección, contra una cuenta aparte de lo que decodifica la placa: qué hay y a dónde va a parar lo que se escribe */
static void t_mapa(void)
{
    CHECK(!bus_z80_error(&z80_mapa), "%s", bus_z80_error(&z80_mapa));
    CHECK(!bus_z80_error(&z80_puertos), "%s", bus_z80_error(&z80_puertos));

    for (u32 i = 0; i < PM_ROM_TAM; i++) g.rom[i] = (u8)(i * 7 + (i >> 8));
    puckman_encender(&g);
    g.dsw1 = 0xC9;
    int malas = 0;
    for (u32 a = 0; a < 0x10000; a++) {
        const u32 b = a & 0x5FFF;               /* con el bit 14 en 1 no se miran el 13 ni el 15 */
        u8 debe;
        if (!(a & 0x4000)) debe = g.rom[a];
        else if (b < 0x4800 || (b >= 0x4C00 && b < 0x5000)) {
            debe = (u8)(a ^ a >> 8);
            z80_write(&g, (u16)a, debe);
            if (g.ram[b - PM_RAM_BASE] != debe) malas++;
        }
        else if (b < 0x5000) debe = 0xBF;
        else debe = (u8[]){ 0xFF, 0xFF, 0xC9, 0x00 }[b >> 6 & 3];
        if (lee((u16)a) != debe) {
            if (!malas++) printf("0x%04X: se lee %02X y debe ser %02X\n", (unsigned)a, lee((u16)a), debe);
        }
    }
    CHECK(malas == 0, "%d direcciones no son lo que dice el mapa", malas);
    CHECK(g.unmapped == 0, "%u lecturas sin dispositivo: el mapa llena los 64 KB", (unsigned)g.unmapped);
    z80_write(&g, 0x1234, (u8)~g.rom[0x1234]);
    CHECK(g.unmapped == 1 && lee(0x1234) == g.rom[0x1234], "escribir en la ROM no hace nada, y se cuenta");
}

/* Los registros que solo se escriben, en su dirección y en un espejo */
static void t_registros(void)
{
    puckman_encender(&g);
    for (u16 i = 0; i < 8; i++) {
        z80_write(&g, (u16)(0x5000 + i), 0xFF);
        CHECK(g.latch == 1u << i, "salida %d del latch: %02X", i, g.latch);
        z80_write(&g, (u16)(0xFF38 + i), 0xFE);
        CHECK(g.latch == 0, "se apaga con el bit 0, en el espejo: %02X", g.latch);
    }
    for (u16 i = 0; i < 0x20; i++) z80_write(&g, (u16)(0x5040 + i), (u8)(0x50 + i));
    for (u16 i = 0; i < 0x10; i++) z80_write(&g, (u16)(0x7160 + i), (u8)(0xA0 + i));
    int mal = 0;
    for (u8 i = 0; i < 0x20; i++) mal += g.wsg[i] != (i & 0x0F);
    for (u8 i = 0; i < 0x10; i++) mal += g.sprites_xy[i] != 0xA0 + i;
    CHECK(mal == 0, "%d registros del sonido (de 4 bits) o de los sprites", mal);
    z80_out(&g, 0x1200, 0xFC);
    CHECK(g.vector == 0xFC && puckman_vector(&g) == 0xFC, "el puerto 0 es el vector: %02X", g.vector);
    const u32 antes = g.unmapped;
    z80_out(&g, 1, 0x55);
    CHECK(g.vector == 0xFC && g.unmapped == antes + 1, "los demás puertos no son nada");
}

static void t_entradas(void)
{
    /* Los bits que MAME pone en 0 con cada control: palancas arriba, abajo, izquierda y derecha */
    static const u8 PALANCA[4] = { 0x01, 0x08, 0x02, 0x04 };
    puckman_encender(&g);
    for (int i = 0; i < 4; i++) {
        puckman_entradas(&g, (u8)(1u << i), 0, 0, 0);
        CHECK(lee(0x5000) == (u8)~PALANCA[i] && lee(0x5040) == 0xFF, "palanca 1, control %d: %02X", i, lee(0x5000));
        puckman_entradas(&g, 0, (u8)(1u << i), 0, 0);
        CHECK(lee(0x5040) == (u8)~PALANCA[i] && lee(0x5000) == 0xFF, "palanca 2, control %d: %02X", i, lee(0x5040));
    }
    for (int i = 0; i < 3; i++) {
        puckman_entradas(&g, 0, 0, (u8)(1u << i), 0);
        CHECK(lee(0x5000) == (u8)~(0x20u << i), "moneda %d: %02X", i, lee(0x5000));
    }
    for (int i = 0; i < 2; i++) {
        puckman_entradas(&g, 0, 0, 0, (u8)(1u << i));
        CHECK(lee(0x5040) == (u8)~(0x20u << i), "Start %d: %02X", i, lee(0x5040));
    }
    puckman_entradas(&g, 0, 0, 0, 0);
    g.servicio = 1;
    CHECK(lee(0x5040) == 0xEF, "el interruptor de prueba: %02X", lee(0x5040));
}

int main(int argc, char **argv)
{
    const char *carpeta = argc > 1 ? argv[1] : ".";
    t_sets(carpeta);
    t_imagen(carpeta);
    t_mapa();
    t_registros();
    t_entradas();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
