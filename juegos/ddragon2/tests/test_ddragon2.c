/*
 * Pruebas de Double Dragon II sin ROM de ningún juego: los sets, lo que su mapa tiene distinto del de Double Dragon (la RAM, la paleta y la RAM
 * común), las tres CPU con programas inventados, el sonido (el pestillo, los temporizadores del YM2151 y el MSM6295) y el estado guardado. Lo que es
 * igual en toda la placa se prueba en juegos/ddragon/tests/test_ddragon.c. Las pruebas con tus ROM, contra MAME, están en test_ddragon2.py, que
 * también compila y corre este programa (recibe una carpeta donde escribir).
 */
#include <stdio.h>
#include <string.h>

#include "dd_estado.h"
#include "dd_load.h"
#include "dd_placa.h"
#include "ddragon2_z80.h"
#include "m6809_correr.h"

static Dd g, otra;      /* más de 1 MB: no caben en la pila */

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

/* Cada acceso es un ciclo */
static u8 lee(u16 a) { g.cyc++; return m6809_leer(&g, a); }
static void escribe(u16 a, u8 v) { g.cyc++; m6809_escribir(&g, a, v); }

static void t_sets(void)
{
    static const u32 TAM[DD_REGIONES] = {
        [DD_REG_PROG] = DD_ROM_TAM, [DD_REG_SEGUNDA] = 0x10000, [DD_REG_SONIDO] = 0x8000, [DD_REG_CHARS] = DD_CHARS_TAM,
        [DD_REG_SPRITES] = DD_SPRITES_TAM, [DD_REG_TILES] = DD_TILES_TAM, [DD_REG_MUESTRAS_1] = OKIM_ROM_TAM,
    };
    CHECK(dd_roms.n == 4, "son 4 sets, no %d", dd_roms.n);
    for (int i = 0; i < dd_roms.n; i++) {
        const ArcadeSet *s = &dd_roms.sets[i];
        for (int r = 0; r < DD_REGIONES; r++) CHECK(roms_fin(&dd_roms, s, r) == TAM[r], "%s: los archivos llenan la región %d", s->set, r);
    }
    char err[512] = "";
    CHECK(dd_cargar_set(&g, ".", "ddragon", err, sizeof err) == 1 && strstr(err, "set desconocido"), "el primero no es de aquí: «%s»", err);
}

/* --- Los programas inventados --- */

static void codigo(u8 *rom, u32 base, u16 donde, const char *hex)
{
    for (unsigned v; sscanf(hex, "%2x", &v) == 1; hex += 2) {
        rom[donde++ - base] = (u8)v;
        while (hex[2] == ' ') hex++;
    }
}

/* Las tres CPU en un bucle */
static void apagada(void)
{
    memset(&g, 0, sizeof g);
    memset(g.rom, 0x12, sizeof g.rom);                                  /* 12: NOP */
    codigo(g.rom + DD_FIJA, 0x8000, 0x8000, "10CE 0F00 20FE");
    codigo(g.rom + DD_FIJA, 0x8000, 0xFFFE, "8000");
    codigo(g.segunda_rom, 0, 0x0000, "3100C4 18FE");                    /* ld sp,C400 / jr $ */
    codigo(g.sonido_rom, 0, 0x0000, "310088 18FE");
    g.dsw[0] = DD_DSW0;
    g.dsw[1] = DD_DSW1;
}

/* La NMI de la principal cuenta en 0x10 y avisa a la segunda, que suma uno a un byte de la RAM común y pide la IRQ; esta cuenta en 0x12 */
static void con_interrupciones(void)
{
    apagada();
    codigo(g.rom + DD_FIJA, 0x8000, 0x8000, "10CE 0F00 8608 B73808 B7380B 1CAF 20FE");
    codigo(g.rom + DD_FIJA, 0x8000, 0x9000, "0C10 B7380F B7380B 3B");
    codigo(g.rom + DD_FIJA, 0x8000, 0x9100, "B7380C 3B");
    codigo(g.rom + DD_FIJA, 0x8000, 0x9200, "0C12 B7380D 3B");
    codigo(g.rom + DD_FIJA, 0x8000, 0xFFF6, "9100 9200");
    codigo(g.rom + DD_FIJA, 0x8000, 0xFFFC, "9000");
    codigo(g.segunda_rom, 0, 0x0066, "3A05C2 3C 3205C2 3200E0 3200D0 ED45");
}

/* La CPU del sonido: el temporizador A del YM2151 a su periodo más largo, que cuenta en 0x8002 con la INT, y con cada orden, que guarda en 0x8001,
 * la primera voz del MSM6295 toca los 0x200 bytes de la frase 1 */
static void con_sonido(void)
{
    apagada();
    codigo(g.sonido_rom, 0, 0x0000, "310088 ED56 3E14 320088 3E15 320188 FB 18FE");
    codigo(g.sonido_rom, 0, 0x0038, "210280 34 320188 FB ED4D");        /* A sigue en 15: borra el aviso */
    codigo(g.sonido_rom, 0, 0x0066, "08 3A00A0 320180 3E81 320098 3E10 320098 08 ED45");
    codigo(g.muestras, 0, 0x0008, "000400 0005FF");
    memset(g.muestras + 0x400, 0x70, 0x200);
}

/* --- El bus --- */

static void t_bus(void)
{
    apagada();
    dd_encender(&g);
    static const struct { u16 dir; const u8 *donde; } RAM[] = {
        { 0x0000, g.ram }, { 0x1000, g.ram + 0x1000 }, { 0x17FF, g.ram + 0x17FF }, { 0x1800, g.texto }, { 0x3C00, g.pal }, { 0x3FFF, g.pal + 0x3FF },
    };
    for (size_t i = 0; i < sizeof RAM / sizeof RAM[0]; i++) {
        escribe(RAM[i].dir, (u8)(0x31 + i));
        CHECK(*RAM[i].donde == 0x31 + i && lee(RAM[i].dir) == 0x31 + i, "la RAM de %04X", RAM[i].dir);
    }
    CHECK(!g.unmapped, "todo eso tiene dispositivo");
    CHECK(lee(0x3810) == 0 && lee(0x3BFF) == 0 && g.unmapped == 2, "entre los puertos y la paleta no hay nada");
}

/* La segunda CPU tiene 1 KB de RAM, y la principal ve la primera mitad, y solo con ella detenida */
static void t_ram_comun(void)
{
    apagada();
    dd_encender(&g);
    escribe(0x3808, 0x18);
    escribe(0x2001, 0x66);
    CHECK(g.comun[1] == 0x66 && lee(0x2601) == 0x66 && ddragon2_segunda_leer(&g, 0xC001) == 0x66, "la ve, cuatro veces");
    ddragon2_segunda_escribir(&g, 0xC201, 0x77);
    CHECK(g.comun[0x201] == 0x77 && lee(0x2201) == 0x66, "la otra mitad, no");
    escribe(0x3808, 0x08);
    CHECK(lee(0x2001) == 0xFF, "ni nada con la segunda en marcha");
    CHECK(ddragon2_segunda_leer(&g, 0xC400) == 0 && g.sub.z.ajenos == 1 && g.sub.z.ult_ajeno == 0xC400, "detrás no hay nada, y se cuenta");
}

/* --- Las tres CPU --- */

static void t_interrupciones(void)
{
    con_interrupciones();
    dd_encender(&g);
    for (int i = 0; i < 11; i++) plan_cuadro(&g);
    CHECK(g.ram[0x10] >= 10 && g.ram[0x10] <= 11, "una NMI por cuadro: %d", g.ram[0x10]);
    CHECK(g.ram[0x12] >= 10 && g.ram[0x12] <= g.ram[0x10], "una IRQ de la segunda por cada aviso: %d", g.ram[0x12]);
    CHECK(g.comun[0x205] == g.ram[0x12] && !g.sub.z.ajenos && !g.sub.z.t.nmi, "que trabaja en su RAM y suelta el aviso");
}

static void t_sonido(void)
{
    static int16_t m[4096];
    con_sonido();
    dd_encender(&g);
    for (int i = 0; i < 10; i++) plan_cuadro(&g);
    /* 65536 ciclos del chip son 18,3 ms, y 10 cuadros, 174 */
    CHECK(g.son.ram[2] == 9, "el temporizador A pide la INT: %d", g.son.ram[2]);
    size_t n = dd_audio_leer(&g, m, 2048);
    CHECK(!g.son.oki.voz[0].sonando && n > 0 && !m[2 * n - 2], "sin órdenes hay silencio");
    while (dd_audio_leer(&g, m, 2048)) { }

    escribe(0x380E, 0x5A);
    for (int i = 0; i < 2; i++) plan_cuadro(&g);
    CHECK(g.son.ram[1] == 0x5A && !g.audio.pendiente && !g.son.z.t.nmi, "la orden llega con la NMI, y leerla la suelta");
    const OkimVoz *v = &g.son.oki.voz[0];
    CHECK(v->sonando && v->muestra > 200 && v->muestra < 290, "dos cuadros son 278 muestras a 8000 Hz: %u", (unsigned)v->muestra);
    n = dd_audio_leer(&g, m, 2048);
    int suena = 0;
    for (size_t i = 0; i < n; i++) suena |= m[2 * i] != 0 && m[2 * i] == m[2 * i + 1];
    CHECK(suena, "por los dos lados igual");
    for (int i = 0; i < 8; i++) plan_cuadro(&g);
    CHECK(!v->sonando, "1024 muestras son 128 ms, y al terminar se para sola");
    CHECK(!g.son.z.ajenos, "sin nada raro");
}

/* --- El estado guardado --- */

static void t_estado(const char *carpeta)
{
    char ruta[1024], err[512] = "";
    snprintf(ruta, sizeof ruta, "%s/estado.bin", carpeta);
    con_sonido();
    codigo(g.segunda_rom, 0, 0x0000, "3100C4 210EC1 34 E5 E1 23 2B 18F9");          /* sin parar, para que quede a media instrucción */
    dd_encender(&g);
    escribe(0x3808, 0x08);
    escribe(0x380E, 0x5A);
    for (int i = 0; i < 7; i++) plan_cuadro(&g);
    EstadoPlaca e;
    dd_estado(&g, &e);
    CHECK(estado_placa_guardar(&e, ruta, err, sizeof err) == 0, "guardar: %s", err);
    for (int i = 0; i < 5; i++) plan_cuadro(&g);
    memcpy(&otra, &g, sizeof g);
    dd_estado(&g, &e);
    CHECK(estado_placa_cargar(&e, ruta, err, sizeof err) == 0 && g.cuadros == 7, "cargar: %s", err);
    for (int i = 0; i < 5; i++) plan_cuadro(&g);
    /* Del audio solo se guarda lo que falta por tocar: lo demás de sus colas no tiene que ser igual, pero lo que suena, sí */
    CHECK(!memcmp(&otra, &g, offsetof(Dd, audio) + offsetof(DdAudio, ym_flujo)), "y de ahí, los mismos cinco cuadros");
    static int16_t a[2 * DD_AUD_ANILLO], b[2 * DD_AUD_ANILLO];
    const size_t n = dd_audio_leer(&otra, a, DD_AUD_ANILLO);
    CHECK(n > 5 * 800 && dd_audio_leer(&g, b, DD_AUD_ANILLO) == n && !memcmp(a, b, 4 * n), "con el mismo audio: %u", (unsigned)n);
    remove(ruta);
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "uso: test_ddragon2 CARPETA_TEMPORAL\n"); return 2; }
    t_sets();
    t_bus();
    t_ram_comun();
    t_interrupciones();
    t_sonido();
    t_estado(argv[1]);
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
