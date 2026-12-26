/*
 * Pruebas de nucleos/bus_z80, sin ROM de ningún juego: un mapa con una fila de cada clase, y qué hace el bus en las 65 536
 * direcciones y en los puertos. También los mapas mal escritos que bus_z80_error tiene que rechazar.
 */
#include <stdio.h>
#include <string.h>

#include "bus_z80.h"
#include Z80_HOST_HEADER

static int pruebas, fallos;
#define CHECK(c, ...) do { pruebas++; if (!(c)) { fallos++; printf("FALLO (%d): ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static Placa g;

/* Lo que se llamó, en orden */
typedef struct { char quien; u16 a; u8 v; } Llamada;
static Llamada ll[8];
static int n_ll;

static void anotar(char quien, u16 a, u8 v)
{
    if (n_ll < 8) ll[n_ll] = (Llamada){ quien, a, v };
    n_ll++;
}
static int fue(int i, char quien, u16 a, u8 v) { return i < n_ll && ll[i].quien == quien && ll[i].a == a && ll[i].v == v; }

static u8 chip_leer(Placa *p, u16 a) { (void)p; anotar('l', a, 0); return (u8)(a ^ 0x5A); }
static void chip_escribir(Placa *p, u16 a, u8 v) { (void)p; anotar('e', a, v); }
static u8 color_visto;
static void color_escrito(Placa *p, u16 a, u8 v) { anotar('c', a, v); color_visto = p->color[a - 0x4800]; }
static void rom_escribir(Placa *p, u16 a, u8 v) { (void)p; anotar('r', a, v); }
static void al_leer(Placa *p, u16 a, u8 v) { (void)p; anotar('L', a, v); }
static void al_escribir(Placa *p, u16 a, u8 v) { (void)p; anotar('E', a, v); }

static const BusZ80Rango RANGOS[] = {
    BUS_Z80_ROM(0x0000, 0x0FFF, 0x0000, rom, NULL),
    BUS_Z80_RAM(0x4000, 0x47FF, 0x2000, ram, NULL),             /* se repite en 6000 */
    BUS_Z80_RAM(0x4800, 0x48FF, 0x0000, color, color_escrito),
    BUS_Z80_RAM(0x4C00, 0x4C47, 0x0000, chica, NULL),           /* no llena una página */
    BUS_Z80_ES (0x5000, 0x5007, 0x2F38, chip_leer, chip_escribir),     /* 5000-5007 en 5000-503F, y otra vez cada 100h */
    BUS_Z80_ES (0x5040, 0x504F, 0x0000, chip_leer, NULL),
    BUS_Z80_ES (0x5050, 0x505F, 0x0000, NULL, chip_escribir),
    BUS_Z80_ES (0x5070, 0x507F, 0x0000, NULL, bus_z80_nada),
    BUS_Z80_ROM(0x8000, 0x8FFF, 0x0000, rom[0x8000], rom_escribir),
};
static const BusZ80Rango PUERTOS[] = { BUS_Z80_ES(0x00, 0x03, 0x10, chip_leer, chip_escribir) };

const BusZ80Mapa z80_mapa = {
    .rangos = RANGOS, .n = BUS_Z80_FILAS(RANGOS), .mascara = 0xFFFF, .vacio = 0xEE, .al_leer = al_leer, .al_escribir = al_escribir,
};
const BusZ80Mapa z80_puertos = { .rangos = PUERTOS, .n = BUS_Z80_FILAS(PUERTOS), .mascara = 0xFF, .vacio = 0x77 };

static void vaciar(void)
{
    memset(&g, 0, sizeof g);
    n_ll = 0;
}

/* Dónde debe estar cada dirección, escrito aparte del mapa: el byte de la placa, o NULL */
static u8 *lugar(u32 a)
{
    if (a < 0x1000 || (a >= 0x8000 && a < 0x9000)) return &g.rom[a];
    if ((a >= 0x4000 && a < 0x4800) || (a >= 0x6000 && a < 0x6800)) return &g.ram[a & 0x7FF];
    if (a >= 0x4800 && a < 0x4900) return &g.color[a & 0xFF];
    if (a >= 0x4C00 && a < 0x4C48) return &g.chica[a & 0x7F];
    return NULL;
}
static int es_rom(u32 a) { return a < 0x1000 || (a >= 0x8000 && a < 0x9000); }

/* 5000-5007 y sus repeticiones: los bits 3, 4, 5, 8-11 y 13 no cuentan */
static int es_chip(u32 a) { return (a & 0xD0C0) == 0x5000; }

static void t_todas_las_direcciones(void)
{
    vaciar();
    int mal_leer = 0, mal_ver = 0, mal_escribir = 0, mal_cuenta = 0;
    for (int vuelta = 0; vuelta < 2; vuelta++)          /* la primera arma las páginas */
        for (u32 a = 0; a < 0x10000; a++) {
            u8 *m = lugar(a);
            if (m) *m = (u8)(a * 7 + (a >> 8) + 1);
            const u8 antes = m ? *m : 0;
            const u32 sin = g.unmapped;
            const int leible = m || es_chip(a) || (a & 0xFFF0) == 0x5040;
            const u8 debe = m ? antes : es_chip(a) ? (u8)((0x5000 | (a & 7)) ^ 0x5A) : (a & 0xFFF0) == 0x5040 ? (u8)(a ^ 0x5A) : 0xEE;
            mal_ver += bus_z80_ver(&g, (u16)a) != (m ? antes : 0xEE);
            mal_leer += z80_read(&g, (u16)a) != debe;
            mal_cuenta += g.unmapped != sin + !leible || (!leible && g.ult_sin_dispositivo != a);
            const u32 sin2 = g.unmapped;
            z80_write(&g, (u16)a, (u8)~antes);
            if (m) mal_escribir += *m != (es_rom(a) ? antes : (u8)~antes);
            const int escribible = (m && !es_rom(a)) || (a >= 0x8000 && a < 0x9000) || es_chip(a) || (a >= 0x5050 && a <= 0x505F) ||
                                   (a >= 0x5070 && a <= 0x507F);
            mal_cuenta += g.unmapped != sin2 + !escribible;
        }
    CHECK(!mal_leer, "%d direcciones se leen mal", mal_leer);
    CHECK(!mal_ver, "%d direcciones se ven mal", mal_ver);
    CHECK(!mal_escribir, "%d direcciones se escriben mal", mal_escribir);
    CHECK(!mal_cuenta, "%d accesos sin dispositivo se cuentan mal", mal_cuenta);
}

static void t_funciones(void)
{
    vaciar();
    g.color[0x12] = 0x21;
    z80_write(&g, 0x4812, 0x34);
    CHECK(n_ll == 1 && fue(0, 'c', 0x4812, 0x34) && color_visto == 0x21 && g.color[0x12] == 0x34,
          "se avisa y después se escribe la RAM: %02X, %02X", color_visto, g.color[0x12]);
    n_ll = 0;
    z80_write(&g, 0x8001, 0x56);
    CHECK(n_ll == 1 && fue(0, 'r', 0x8001, 0x56) && g.rom[0x8001] == 0, "una escritura en la ROM avisa y no la cambia");
    n_ll = 0;
    CHECK(z80_read(&g, 0x7F3D) == 0x5F && n_ll == 2 && fue(0, 'l', 0x5005, 0) && fue(1, 'L', 0x7F3D, 0x5F),
          "la función recibe la dirección sin el espejo, y al_leer, la que sale de la CPU");
    n_ll = 0;
    z80_write(&g, 0x5138, 1);
    CHECK(n_ll == 2 && fue(0, 'E', 0x5138, 1) && fue(1, 'e', 0x5000, 1), "al escribir, primero al_escribir");
    n_ll = 0;
    z80_write(&g, 0x5040, 1);
    z80_read(&g, 0x5050);
    CHECK(n_ll == 0 && g.unmapped == 2, "el sentido que falta no tiene dispositivo");
    z80_write(&g, 0x5070, 1);
    CHECK(g.unmapped == 2 && n_ll == 1 && fue(0, 'E', 0x5070, 1), "escribir donde no pasa nada no cuenta como hueco");
}

static void t_puertos(void)
{
    vaciar();
    CHECK(z80_in(&g, 0xAB12) == (0x02 ^ 0x5A) && n_ll == 1 && fue(0, 'l', 0x02, 0), "el puerto son 8 bits, con su espejo");
    z80_out(&g, 0xFF01, 0x99);
    CHECK(n_ll == 2 && fue(1, 'e', 0x01, 0x99) && g.unmapped == 0, "y se escribe igual");
    CHECK(z80_in(&g, 0x04) == 0x77 && g.unmapped == 1 && g.ult_sin_dispositivo == 0x04, "un puerto sin nadie");
}

static void t_mapas(void)
{
    CHECK(!bus_z80_error(&z80_mapa) && !bus_z80_error(&z80_puertos), "los mapas de la prueba valen: %s", bus_z80_error(&z80_mapa));
    static const BusZ80Mapa vacio = { .mascara = 0xFF };
    CHECK(!bus_z80_error(&vacio), "un mapa sin filas vale: %s", bus_z80_error(&vacio));
    static const struct { const char *dice; u16 mascara; BusZ80Rango f[2]; } malos[] = {
        { "cuántos bits",       0,      { BUS_Z80_RAM(0x0000, 0x00FF, 0, ram, NULL), BUS_Z80_RAM(0x0100, 0x01FF, 0, ram, NULL) } },
        { "antes de empezar",   0xFFFF, { BUS_Z80_RAM(0x0002, 0x0001, 0, ram, NULL), BUS_Z80_RAM(0x0100, 0x01FF, 0, ram, NULL) } },
        { "bits de la direcc",  0x00FF, { BUS_Z80_RAM(0x0000, 0x00FF, 0, ram, NULL), BUS_Z80_RAM(0x0100, 0x01FF, 0, ram, NULL) } },
        { "en orden",           0xFFFF, { BUS_Z80_RAM(0x0100, 0x01FF, 0, ram, NULL), BUS_Z80_RAM(0x0000, 0x00FF, 0, ram, NULL) } },
        { "en orden",           0xFFFF, { BUS_Z80_RAM(0x0000, 0x00FF, 0, ram, NULL), BUS_Z80_RAM(0x00FF, 0x01FF, 0, ram, NULL) } },
        { "se sale",            0xFFFF, { BUS_Z80_RAM(0x0000, 0x00FF, 0, ram, NULL), BUS_Z80_RAM(0x1000, 0xEFFF, 0, ram, NULL) } },
        { "ninguna función",    0xFFFF, { BUS_Z80_RAM(0x0000, 0x00FF, 0, ram, NULL), BUS_Z80_ES(0x0100, 0x01FF, 0, NULL, NULL) } },
        { "cambian dentro",     0xFFFF, { BUS_Z80_RAM(0x0000, 0x00FF, 0x80, ram, NULL), BUS_Z80_RAM(0x0100, 0x01FF, 0, ram, NULL) } },
        { "en dos filas",       0xFFFF, { BUS_Z80_RAM(0x0000, 0x00FF, 0x2000, ram, NULL), BUS_Z80_RAM(0x2000, 0x20FF, 0, ram, NULL) } },
    };
    for (size_t i = 0; i < sizeof malos / sizeof *malos; i++) {
        const BusZ80Mapa m = { .rangos = malos[i].f, .n = 2, .mascara = malos[i].mascara };
        const char *e = bus_z80_error(&m);
        CHECK(e && strstr(e, malos[i].dice), "el mapa malo %d da «%s» y no «%s»", (int)i, e ? e : "bien", malos[i].dice);
    }
}

int main(void)
{
    t_mapas();
    t_todas_las_direcciones();
    t_funciones();
    t_puertos();
    printf("%d comprobaciones, %d fallos\n", pruebas, fallos);
    return fallos != 0;
}
