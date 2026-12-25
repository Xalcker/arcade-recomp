/*
 * Pruebas de nucleos/bus, sin ROM de ningún juego: un mapa con una fila de cada clase, y qué hace el bus en cada una (por
 * páginas y por la tabla), en sus bordes y donde no hay nada. También los mapas mal escritos que bus_error tiene que rechazar.
 */
#include <stdio.h>
#include <string.h>

#include "bus.h"
#include M68K_HOST_HEADER

static int pruebas, fallos;
#define CHECK(c, ...) do { pruebas++; if (!(c)) { fallos++; printf("FALLO (%d): ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static Placa g;

/* Lo que se llamó, en orden */
typedef struct { char quien; u32 a; u16 v, mascara; } Llamada;
static Llamada ll[16];
static int n_ll;

static void anotar(char quien, u32 a, u16 v, u16 mascara)
{
    if (n_ll < 16) ll[n_ll] = (Llamada){ quien, a, v, mascara };
    n_ll++;
}

static int fue(int i, char quien, u32 a, u16 v, u16 mascara)
{
    return i < n_ll && ll[i].quien == quien && ll[i].a == a && ll[i].v == v && ll[i].mascara == mascara;
}

static u16 vector_leer(Placa *p, u32 a, u16 mascara)
{
    anotar('v', a, 0, mascara);
    return (u16)(p->rom[a & ~1u] << 8 | p->rom[a | 1]);
}

static void rom_escribir(Placa *p, u32 a, u16 v, u16 mascara) { (void)p; anotar('r', a, v, mascara); }

/* Lo que ve la función de una RAM ya está escrito */
static u16 pal_vista;
static void pal_escrita(Placa *p, u32 a, u16 v, u16 mascara)
{
    anotar('p', a, v, mascara);
    a = (a - 0x104000) & ~1u;
    pal_vista = (u16)(p->pal[a] << 8 | p->pal[a + 1]);
}

static u16 tapada_leer(Placa *p, u32 a, u16 mascara) { (void)p; anotar('t', a, 0, mascara); return 0x7654; }

static u16 chip_leer(Placa *p, u32 a, u16 mascara) { (void)p; anotar('l', a, 0, mascara); return 0xA1B2; }
static void chip_escribir(Placa *p, u32 a, u16 v, u16 mascara) { (void)p; anotar('e', a, v, mascara); }

static u16 a_medias_leer(Placa *p, u32 a, u16 mascara)
{
    (void)mascara;
    if ((a & ~1u) == 0x400010) return 0x0102;
    bus_sin_dispositivo(p, a);
    return 0;
}

static const BusRango RANGOS[] = {
    BUS_ROM    (0x000000, 0x0000BF, rom,        vector_leer,   NULL),
    BUS_ROM    (0x0000C0, 0x002FFF, rom[0xC0],  NULL,          NULL),
    BUS_ROM    (0x010000, 0x010FFF, rom2,       NULL,          rom_escribir),
    BUS_RAM    (0x100000, 0x101FFF, ram,        NULL,          NULL),
    BUS_RAM    (0x102000, 0x10217F, chica,      NULL,          NULL),
    BUS_RAM    (0x104000, 0x104FFF, pal,        NULL,          pal_escrita),
    BUS_RAM    (0x106000, 0x106FFF, tapada,     tapada_leer,   NULL),
    BUS_RAM_PTR(0x200000, 0x201FFF, banco,      0),
    BUS_RAM_PTR(0x300000, 0x3000FF, banco,      0x2000),
    BUS_ES     (0x400000, 0x400001,             chip_leer,     chip_escribir),
    BUS_ES     (0x400002, 0x400003,             chip_leer,     NULL),
    BUS_ES     (0x400004, 0x400005,             NULL,          chip_escribir),
    BUS_ES     (0x400010, 0x40001F,             a_medias_leer, NULL),
    BUS_RAM    (0xFFE000, 0xFFFFFF, alta,       NULL,          NULL),
};

static void al_leer(Placa *p, u32 a, u16 v, int bytes) { (void)p; anotar('L', a, v, (u16)bytes); }
static void al_escribir(Placa *p, u32 a, u16 v, u16 mascara) { (void)p; anotar('E', a, v, mascara); }

const BusMapa m68k_mapa = {
    .rangos = RANGOS, .n = BUS_FILAS(RANGOS), .vacio = 0xFF7E, .al_leer = al_leer, .al_escribir = al_escribir,
};

static void vaciar(void)
{
    memset(&g, 0, sizeof g);
    n_ll = 0;
}

/* Memoria directa: `m` son los bytes que hay en [ini, ini + tam) */
static void t_memoria(const char *nombre, u32 ini, u8 *m, u32 tam, int se_escribe)
{
    vaciar();
    static u8 extra[0x3000];
    g.banco = extra;
    memset(extra, 0, sizeof extra);
    for (u32 i = 0; i < tam; i++) m[i] = (u8)(i * 7 + (i >> 8) + 1);
    int mal = 0;
    for (u32 i = 0; i < tam; i += 2) {
        const u16 v = (u16)(m[i] << 8 | m[i + 1]);
        const u32 a = ini + i;
        mal += m68k_rd16(&g, a) != v || m68k_fetch(&g, a) != v || m68k_peek16(&g, a) != v || m68k_rd8(&g, a) != m[i] ||
               m68k_rd8(&g, a + 1) != m[i + 1];
    }
    CHECK(!mal, "%s: %d palabras se leen mal", nombre, mal);
    CHECK(g.cyc == (u64)tam / 2 * 16, "%s: 4 ciclos por acceso y ninguno por mirar", nombre);
    const u16 v = (u16)(m[0] << 8 | m[1]);
    const u32 larga = 0xAB000000u | ini;
    CHECK(m68k_rd16(&g, larga) == v && m68k_fetch(&g, larga) == v && m68k_rd8(&g, larga) == m[0] && m68k_peek16(&g, larga) == v,
          "%s: el bus es de 24 bits", nombre);

    u8 antes = m[1];
    m68k_wr8(&g, larga, 0x5A);
    CHECK((m[0] == 0x5A) == se_escribe && m[1] == antes, "%s: el byte par y solo él", nombre);
    antes = m[tam - 2];
    m68k_wr8(&g, ini + tam - 1, 0xA5);
    CHECK((m[tam - 1] == 0xA5) == se_escribe && m[tam - 2] == antes, "%s: el byte impar y solo él", nombre);
    antes = m[tam - 1];
    m68k_wr8(&g, ini + tam - 2, 0x3C);
    CHECK((m[tam - 2] == 0x3C) == se_escribe && m[tam - 1] == antes, "%s: también al final", nombre);
    antes = m[tam - 3];
    m68k_wr16(&g, ini + tam - 2, 0x1234);
    CHECK((m[tam - 2] == 0x12 && m[tam - 1] == 0x34) == se_escribe && m[tam - 3] == antes, "%s: la última palabra", nombre);
    CHECK(g.unmapped == 0, "%s: nada queda sin dispositivo", nombre);
}

static void t_memorias(void)
{
    static u8 b[0x3000];
    t_memoria("ROM", 0xC0, g.rom + 0xC0, 0x2F40, 0);
    CHECK(n_ll == 0, "la ROM sin funciones no llama a nadie");
    t_memoria("RAM", 0x100000, g.ram, 0x2000, 1);
    t_memoria("RAM que acaba a media página", 0x102000, g.chica, 0x180, 1);
    t_memoria("RAM al final del mapa", 0xFFE000, g.alta, 0x2000, 1);
    CHECK(n_ll == 0, "ni la RAM");

    /* Un banco: la placa cambia el puntero y el bus ve lo nuevo */
    vaciar();
    g.banco = b;
    b[0] = 0x11; b[0x2000] = 0x22; b[0x20FF] = 0x33;
    CHECK(m68k_rd8(&g, 0x200000) == 0x11 && m68k_rd8(&g, 0x300000) == 0x22 && m68k_rd8(&g, 0x3000FF) == 0x33, "RAM por puntero");
    m68k_wr16(&g, 0x201FFE, 0x4455);
    m68k_wr8(&g, 0x300001, 0x66);
    CHECK(b[0x1FFE] == 0x44 && b[0x1FFF] == 0x55 && b[0x2001] == 0x66 && m68k_peek16(&g, 0x300000) == 0x2266, "y se escribe");
    g.banco = b + 0x800;
    b[0x800] = 0x77;
    CHECK(m68k_fetch(&g, 0x200000) == 0x7700 && g.unmapped == 0, "cambiar el puntero cambia lo que se ve");
    g.banco = NULL;
    CHECK(m68k_peek16(&g, 0x200000) == 0xFF7E && g.unmapped == 0, "sin puntero no hay nada que mirar");
    CHECK(m68k_rd16(&g, 0x200000) == 0xFF7E && m68k_rd8(&g, 0x300001) == 0x7E && g.unmapped == 2, "ni que leer");
    m68k_wr16(&g, 0x200002, 0x1234);
    CHECK(g.unmapped == 3 && g.ult_sin_dispositivo == 0x200002 && n_ll == 0, "ni donde escribir");
}

static void t_memoria_con_funciones(void)
{
    vaciar();
    for (int i = 0; i < 0x100; i++) g.rom[i] = (u8)(i + 1);
    CHECK(m68k_rd16(&g, 0x6C) == 0x6D6E && m68k_rd8(&g, 0x6D) == 0x6E && m68k_rd8(&g, 0x6C) == 0x6D, "`leer` manda en una ROM");
    CHECK(n_ll == 3 && fue(0, 'v', 0x6C, 0, BUS_PALABRA) && fue(1, 'v', 0x6D, 0, BUS_IMPAR) && fue(2, 'v', 0x6C, 0, BUS_PAR),
          "y recibe la dirección tal cual y qué bytes se leen");
    CHECK(m68k_peek16(&g, 0x6C) == 0x6D6E && n_ll == 3, "mirar no llama a la función");
    m68k_wr16(&g, 0x6C, 0);
    CHECK(g.rom[0x6C] == 0x6D && n_ll == 3 && g.unmapped == 0, "una ROM sin `escribir` no cambia ni cuenta");

    g.rom2[2] = 0x99;
    m68k_wr8(&g, 0x010002, 0x12);
    CHECK(g.rom2[2] == 0x99 && n_ll == 4 && fue(3, 'r', 0x010002, 0x1200, BUS_PAR), "la ROM con `escribir` lo llama y no cambia");
    CHECK(m68k_rd8(&g, 0x010002) == 0x99 && n_ll == 4, "y se lee directo");

    vaciar();
    m68k_wr16(&g, 0x104FFE, 0xCAFE);
    CHECK(n_ll == 1 && fue(0, 'p', 0x104FFE, 0xCAFE, BUS_PALABRA) && pal_vista == 0xCAFE, "la RAM se escribe y después `escribir`");
    m68k_wr8(&g, 0x104FFF, 0x11);
    CHECK(n_ll == 2 && fue(1, 'p', 0x104FFF, 0x0011, BUS_IMPAR) && pal_vista == 0xCA11, "un byte llega en su lado");
    CHECK(m68k_rd16(&g, 0x104FFE) == 0xCA11 && n_ll == 2, "y se lee directo");

    g.tapada[0] = 0x55;
    CHECK(m68k_rd16(&g, 0x106000) == 0x7654 && m68k_rd8(&g, 0x106FFF) == 0x54 && n_ll == 4 && ll[2].quien == 't', "`leer` manda en una RAM");
    CHECK(m68k_peek16(&g, 0x106000) == 0x5500, "pero mirar da lo que hay en ella");
    m68k_wr8(&g, 0x106001, 0x66);
    CHECK(g.tapada[1] == 0x66 && n_ll == 4, "y se escribe directo");
}

static void t_es(void)
{
    vaciar();
    CHECK(m68k_rd16(&g, 0x400000) == 0xA1B2 && n_ll == 2 && fue(0, 'l', 0x400000, 0, BUS_PALABRA) && fue(1, 'L', 0x400000, 0xA1B2, 2),
          "leer una palabra: la función y después al_leer con el valor");
    n_ll = 0;
    CHECK(m68k_rd8(&g, 0x400000) == 0xA1 && fue(0, 'l', 0x400000, 0, BUS_PAR) && fue(1, 'L', 0x400000, 0xA1, 1), "el byte par");
    n_ll = 0;
    CHECK(m68k_rd8(&g, 0x400003) == 0xB2 && fue(0, 'l', 0x400003, 0, BUS_IMPAR) && fue(1, 'L', 0x400003, 0xB2, 1), "el impar");
    n_ll = 0;
    CHECK(m68k_fetch(&g, 0x400000) == 0xA1B2 && n_ll == 1, "una lectura de programa no se anota");
    CHECK(m68k_peek16(&g, 0x400000) == 0xFF7E && n_ll == 1, "mirar no toca la E/S");

    n_ll = 0;
    m68k_wr16(&g, 0x400004, 0xBEEF);
    CHECK(n_ll == 2 && fue(0, 'E', 0x400004, 0xBEEF, BUS_PALABRA) && fue(1, 'e', 0x400004, 0xBEEF, BUS_PALABRA),
          "escribir: al_escribir y después la función");
    n_ll = 0;
    m68k_wr8(&g, 0x400000, 0x12);
    m68k_wr8(&g, 0x400001, 0x34);
    CHECK(n_ll == 4 && fue(1, 'e', 0x400000, 0x1200, BUS_PAR) && fue(3, 'e', 0x400001, 0x0034, BUS_IMPAR), "un byte llega en su lado");
    CHECK(g.unmapped == 0, "todo tiene dispositivo");

    /* El sentido que falta no tiene dispositivo, ni se anota */
    n_ll = 0;
    CHECK(m68k_rd16(&g, 0x400004) == 0xFF7E && g.unmapped == 1 && g.ult_sin_dispositivo == 0x400004, "sin `leer`");
    m68k_wr8(&g, 0x400003, 0x56);
    CHECK(g.unmapped == 2 && g.ult_sin_dispositivo == 0x400003 && n_ll == 0, "sin `escribir`");

    CHECK(m68k_rd16(&g, 0x400010) == 0x0102 && g.unmapped == 2, "una fila con huecos");
    CHECK(m68k_rd8(&g, 0x400013) == 0 && g.unmapped == 3 && g.ult_sin_dispositivo == 0x400013, "los cuenta su función");
}

static void t_huecos(void)
{
    static const u32 huecos[] = { 0x003000, 0x00FFFE, 0x011000, 0x0FFFFE, 0x102180, 0x102200, 0x105000, 0x202000, 0x300100,
                                  0x3FFFFE, 0x400006, 0x400020, 0xFFDFFE };
    vaciar();
    for (size_t i = 0; i < sizeof huecos / sizeof *huecos; i++) {
        const u32 a = huecos[i], antes = g.unmapped;
        const u64 c = g.cyc;
        CHECK(m68k_rd16(&g, a) == 0xFF7E && m68k_fetch(&g, a) == 0xFF7E && m68k_rd8(&g, a) == 0xFF && m68k_rd8(&g, a + 1) == 0x7E,
              "%06x: lo que se lee donde no hay nada", (unsigned)a);
        CHECK(g.unmapped == antes + 4 && g.ult_sin_dispositivo == a + 1, "%06x: y se cuenta", (unsigned)a);
        m68k_wr16(&g, 0xAB000000u | a, 0x1234);
        CHECK(g.unmapped == antes + 5 && g.ult_sin_dispositivo == a, "%06x: escribir también, con la dirección de 24 bits", (unsigned)a);
        m68k_wr8(&g, a + 1, 0x12);
        CHECK(g.unmapped == antes + 6 && g.cyc == c + 24, "%06x: y cuesta 4 ciclos", (unsigned)a);
        CHECK(m68k_peek16(&g, a) == 0xFF7E && g.unmapped == antes + 6 && g.cyc == c + 24, "%06x: mirar no", (unsigned)a);
    }
    CHECK(n_ll == 0, "sin llamar a nadie");
}

static void t_mapas(void)
{
    CHECK(bus_error(&m68k_mapa) == NULL, "el mapa de la prueba vale: %s", bus_error(&m68k_mapa));
    CHECK(bus_rango(&m68k_mapa, 0x0000BF) == &RANGOS[0] && bus_rango(&m68k_mapa, 0x0000C0) == &RANGOS[1] &&
          bus_rango(&m68k_mapa, 0xFFFFFF) == &RANGOS[BUS_FILAS(RANGOS) - 1], "bus_rango da la fila");
    CHECK(!bus_rango(&m68k_mapa, 0x003000) && !bus_rango(&m68k_mapa, 0x400006), "o NULL");

    static const struct { const char *que; BusRango f[2]; } malos[] = {
        { "al revés",           { BUS_RAM(0x1002, 0x1001, ram, NULL, NULL), BUS_RAM(0x2000, 0x2001, ram, NULL, NULL) } },
        { "empieza en impar",   { BUS_RAM(0x1001, 0x1003, ram, NULL, NULL), BUS_RAM(0x2000, 0x2001, ram, NULL, NULL) } },
        { "acaba en par",       { BUS_RAM(0x1000, 0x1002, ram, NULL, NULL), BUS_RAM(0x2000, 0x2001, ram, NULL, NULL) } },
        { "se solapan",         { BUS_RAM(0x1000, 0x1FFF, ram, NULL, NULL), BUS_RAM(0x1FFE, 0x2001, ram, NULL, NULL) } },
        { "desordenadas",       { BUS_RAM(0x2000, 0x2001, ram, NULL, NULL), BUS_RAM(0x1000, 0x1001, ram, NULL, NULL) } },
        { "pasa de 24 bits",    { BUS_RAM(0x1000, 0x1001, ram, NULL, NULL), BUS_RAM(0xFFFFFE, 0x1000001, ram, NULL, NULL) } },
        { "no cabe",            { BUS_RAM(0x1000, 0x1001, ram, NULL, NULL), BUS_RAM(0x2000, 0x4001, alta, NULL, NULL) } },
        { "la ROM no cabe",     { BUS_RAM(0x1000, 0x1001, ram, NULL, NULL), BUS_ROM(0x100000, 0x1FFFFF, rom, NULL, NULL) } },
        { "E/S sin funciones",  { BUS_RAM(0x1000, 0x1001, ram, NULL, NULL), BUS_ES(0x2000, 0x2001, NULL, NULL) } },
    };
    for (size_t i = 0; i < sizeof malos / sizeof *malos; i++) {
        const BusMapa m = { .rangos = malos[i].f, .n = 2 };
        CHECK(bus_error(&m) != NULL, "un mapa con una fila mal (%s) pasa por bueno", malos[i].que);
    }
}

int main(void)
{
    t_mapas();
    t_huecos();
    t_es();
    t_memoria_con_funciones();
    t_memorias();
    printf("%d comprobaciones, %d fallos\n", pruebas, fallos);
    return fallos != 0;
}
