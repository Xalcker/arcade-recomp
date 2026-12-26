/*
 * Pruebas de Double Dragon sin ROM de ningún juego: los sets, los errores del cargador, el bus de la principal (banco, puertos y RAM común), las
 * tres CPU con programas inventados (la NMI, la FIRQ y la IRQ que pide la segunda), el sonido (el pestillo, los temporizadores del YM2151 y un
 * MSM5205) y el estado guardado. Las pruebas con tus ROM, contra MAME, están en test_ddragon.py, que también compila y corre este programa
 * (recibe una carpeta donde escribir).
 */
#include <stdio.h>
#include <string.h>

#include "dd_estado.h"
#include "dd_load.h"
#include "dd_placa.h"
#include "ddragon_sonido.h"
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

/* La tabla se compara con la ficha en test_ddragon.py y el cargador se prueba en placas/comun/tests: aquí, lo de la placa */
static void t_sets(void)
{
    static const u32 TAM[DD_REGIONES] = {
        [DD_REG_PROG] = DD_ROM_TAM, [DD_REG_SEGUNDA] = 0x4000, [DD_REG_SONIDO] = 0x8000, [DD_REG_CHARS] = DD_CHARS_TAM,
        [DD_REG_SPRITES] = DD_SPRITES_TAM, [DD_REG_TILES] = DD_TILES_TAM, [DD_REG_MUESTRAS_1] = 0x10000, [DD_REG_MUESTRAS_2] = 0x10000,
    };
    CHECK(dd_roms.n == 8, "son 8 sets, no %d", dd_roms.n);
    for (int i = 0; i < dd_roms.n; i++) {
        const ArcadeSet *s = &dd_roms.sets[i];
        for (int r = 0; r < DD_REGIONES; r++) {
            const u32 fin = r == DD_REG_SONIDO ? 0x10000u : TAM[r];     /* la del sonido está en la mitad alta */
            CHECK(roms_fin(&dd_roms, s, r) == fin, "%s: los archivos llenan la región %d", s->set, r);
        }
    }
    char err[512] = "";
    CHECK(dd_cargar_set(&g, ".", "ddragon2", err, sizeof err) == 1 && strstr(err, "set desconocido"), "un set que no hay: «%s»", err);
    memset(g.rom, 0x55, sizeof g.rom);
    CHECK(dd_cargar_set(&g, "no_existe", "ddragon", err, sizeof err) == 1 && strstr(err, "no se pudo abrir"), "sin carpeta: «%s»", err);
    CHECK(g.rom[0] == 0x55 && g.rom[DD_ROM_TAM - 1] == 0x55, "y no se toca la ROM que hubiera");
}

/* --- Los programas inventados --- */

static void codigo(u8 *rom, u32 base, u16 donde, const char *hex)
{
    for (unsigned v; sscanf(hex, "%2x", &v) == 1; hex += 2) {
        rom[donde++ - base] = (u8)v;
        while (hex[2] == ' ') hex++;
    }
}

/* Cada banco lleno de su número, y las tres CPU en un bucle */
static void apagada(void)
{
    memset(&g, 0, sizeof g);
    for (u32 i = 0; i < DD_ROM_TAM; i++) g.rom[i] = (u8)(i < DD_FIJA ? i / DD_BANCO_TAM : 0x12);        /* 12: NOP */
    codigo(g.rom + DD_FIJA, 0x8000, 0x8000, "10CE 0F00 20FE");
    codigo(g.rom + DD_FIJA, 0x8000, 0xFFFE, "8000");
    codigo(g.segunda_rom, 0xC000, 0xC000, "8E 013F 86FF 9716 20FE");    /* lds #013F / el puerto 6, todo de salida */
    codigo(g.segunda_rom, 0xC000, 0xFFFE, "C000");
    codigo(g.sonido_rom, 0, 0x8000, "10CE 0F00 20FE");
    codigo(g.sonido_rom, 0, 0xFFFE, "8000");
    g.dsw[0] = 0xAB;
    g.dsw[1] = 0xCD;
}

/* La NMI cuenta en 0x10 y avisa a la segunda, que suma uno a un byte de la RAM común y pide la IRQ; la FIRQ cuenta en 0x11 y la IRQ, en 0x12 */
static void con_interrupciones(void)
{
    apagada();
    codigo(g.rom + DD_FIJA, 0x8000, 0x8000, "10CE 0F00 8608 B73808 B7380B 1CAF 20FE");
    codigo(g.rom + DD_FIJA, 0x8000, 0x9000, "0C10 B7380F B7380B 3B");
    codigo(g.rom + DD_FIJA, 0x8000, 0x9100, "0C11 B7380C 3B");
    codigo(g.rom + DD_FIJA, 0x8000, 0x9200, "0C12 B7380D 3B");
    codigo(g.rom + DD_FIJA, 0x8000, 0xFFF6, "9100 9200");
    codigo(g.rom + DD_FIJA, 0x8000, 0xFFFC, "9000");
    codigo(g.segunda_rom, 0xC000, 0xC100, "B68005 4C B78005 8600 9717 8603 9717 3B");
    codigo(g.segunda_rom, 0xC000, 0xFFFC, "C100");
}

/* La CPU del sonido: el temporizador A del YM2151 a su periodo más largo, que cuenta en 0x02 con la FIRQ, y con cada orden, que guarda en 0x01,
 * el primer MSM5205 toca 0x200 bytes */
static void con_sonido(void)
{
    apagada();
    codigo(g.sonido_rom, 0, 0x8000, "10CE 0F00 8614 B72800 8615 B72801 1CAF 20FE");
    codigo(g.sonido_rom, 0, 0x8100, "B61000 9701 4F B73804 8601 B73802 B73800 3B");
    codigo(g.sonido_rom, 0, 0x8200, "0C02 B72801 3B");                  /* A sigue en 15: borra el aviso */
    codigo(g.sonido_rom, 0, 0xFFF6, "8200 8100");
    memset(g.adpcm1, 0x70, sizeof g.adpcm1);
}

/* --- El bus --- */

static void t_bus(void)
{
    apagada();
    dd_encender(&g);
    CHECK(lee(0x8000) == 0x10 && lee(0xFFFE) == 0x80, "la parte fija va detrás de los bancos");
    for (int b = 0; b < 8; b++) {
        escribe(0x3808, (u8)(b << 5));
        CHECK(lee(0x4000) == b && lee(0x7FFF) == b, "0x3808 elige el banco %d", b);
    }
    CHECK(m6809_en_rom(&g, 0x4001) == 7 * DD_BANCO_TAM + 1 && m6809_en_rom(&g, 0x8001) == DD_FIJA + 1 && m6809_en_rom(&g, 0x3FFF) == M9_SIN_ROM,
          "y el código recompilado encuentra su lugar");
    escribe(0x4000, 0xAA);
    CHECK(lee(0x4000) == 7, "la ROM no se escribe");
    static const struct { u16 dir; const u8 *donde; } RAM[] = {
        { 0x0000, g.ram }, { 0x0FFF, g.ram + 0xFFF }, { 0x1000, g.pal }, { 0x13FF, g.pal + 0x3FF }, { 0x1800, g.texto }, { 0x1FFF, g.texto + 0x7FF },
        { 0x2800, g.spr }, { 0x2FFF, g.spr + 0x7FF }, { 0x3000, g.fondo }, { 0x37FF, g.fondo + 0x7FF },
    };
    for (size_t i = 0; i < sizeof RAM / sizeof RAM[0]; i++) {
        escribe(RAM[i].dir, (u8)(0x31 + i));
        CHECK(*RAM[i].donde == 0x31 + i && lee(RAM[i].dir) == 0x31 + i, "la RAM de %04X", RAM[i].dir);
    }
    escribe(0x3808, 0x03);
    escribe(0x3809, 0x44);
    escribe(0x380A, 0x55);
    CHECK(g.scroll_x == 0x44 && g.scroll_x9 && g.scroll_y == 0x55 && g.scroll_y9 && g.volteada, "los scrolls, con su noveno bit, y la pantalla");
    CHECK(!g.unmapped, "todo eso tiene dispositivo");
    CHECK(lee(0x1400) == 0 && lee(0x3805) == 0 && g.unmapped == 2 && g.ult_sin_dispositivo == 0x3805, "y lo que no, se cuenta");
}

/* La RAM común solo se ve con la segunda CPU detenida, por su reset o por su parada, y se repite cuatro veces */
static void t_ram_comun(void)
{
    apagada();
    dd_encender(&g);
    escribe(0x3808, 0x08);
    escribe(0x2000, 0x77);
    CHECK(lee(0x2000) == 0xFF && !g.comun[0] && (lee(0x3802) & 0x10), "en marcha, la principal no la ve");
    escribe(0x3808, 0x18);
    CHECK(!(lee(0x3802) & 0x10), "la parada se nota en 0x3802");
    escribe(0x2001, 0x66);
    CHECK(g.comun[1] == 0x66 && lee(0x2601) == 0x66 && lee(0x2001) == 0x66, "y entonces la ve, cuatro veces");
    escribe(0x3808, 0x00);
    CHECK(lee(0x2001) == 0x66, "en reset también");
    g.sub.cpu.pc = 0x1234;
    escribe(0x3808, 0x08);
    lee(0x0000);
    CHECK(g.sub.cpu.pc >= 0xC000 && lee(0x2001) == 0xFF, "al soltar el reset empieza de nuevo: %04X", g.sub.cpu.pc);
}

static void t_puertos(void)
{
    apagada();
    dd_encender(&g);
    escribe(0x3808, 0x08);
    CHECK(lee(0x3800) == 0xFF && lee(0x3801) == 0xFF && lee(0x3803) == 0xAB && lee(0x3804) == 0xCD, "en reposo, todo a 1");
    CHECK(lee(0x3802) == 0x1F, "0x3802, en el vblank en que se enciende: %02X", lee(0x3802));
    g.mando[0] = DD_DER | DD_B2 | DD_START;
    g.mando[1] = DD_IZQ | DD_B1 | DD_START;
    g.monedas = 2;
    CHECK(lee(0x3800) == (u8)~(0x01 | 0x20 | 0xC0) && lee(0x3801) == (u8)~(0x02 | 0x10 | 0x80), "los mandos, los dos Start y las monedas");
    g.mando[0] = DD_B3;
    g.servicio = 1;
    CHECK((lee(0x3802) & 7) == 4, "el tercer botón y el de servicio");
    g.mando[1] = DD_B3;
    CHECK((lee(0x3802) & 7) == 0, "los dos");
}

/* --- Las tres CPU --- */

static void t_interrupciones(void)
{
    con_interrupciones();
    dd_encender(&g);
    for (int i = 0; i < 11; i++) plan_cuadro(&g);
    /* En el primer cuadro no hay NMI: se enciende ya en el vblank. La última cae justo al terminar */
    CHECK(g.ram[0x10] >= 10 && g.ram[0x10] <= 11, "una NMI por cuadro: %d", g.ram[0x10]);
    CHECK(g.ram[0x11] == 11 * 16 - 2, "y 16 FIRQ, sin la de la línea 264 al encender y la que cae con la última NMI: %d", g.ram[0x11]);
    CHECK(g.ram[0x12] >= 10 && g.ram[0x12] <= g.ram[0x10], "una IRQ de la segunda por cada aviso: %d", g.ram[0x12]);
    CHECK(g.comun[5] == g.ram[0x12] && !g.sub.ajenos && !g.sub.cpu.nmi, "que trabaja en la RAM común");
    CHECK(g.plan.atendidas[M9_LA_NMI] == g.ram[0x10], "el planificador las cuenta");
    dd_reiniciar(&g);
    CHECK(g.cpu.pc == 0x8000 && g.ram[0x10], "el reset no toca la RAM");
    const int antes = g.ram[0x10];
    for (int i = 0; i < 10; i++) plan_cuadro(&g);
    CHECK(g.ram[0x10] >= antes + 9, "y todo sigue: %d", g.ram[0x10]);
}

static void t_sonido(void)
{
    static int16_t m[4096];
    con_sonido();
    dd_encender(&g);
    for (int i = 0; i < 10; i++) plan_cuadro(&g);
    /* 65536 ciclos del chip son 18,3 ms, y 10 cuadros, 174 */
    CHECK(g.son.ram[2] == 9, "el temporizador A pide la FIRQ: %d", g.son.ram[2]);
    CHECK(g.son.voz[0].parada && g.son.voz[1].parada, "sin órdenes, los MSM5205 callan");
    size_t n = dd_audio_leer(&g, m, 2048);
    CHECK(n > 0 && !m[2 * n - 2], "y hay silencio");
    while (dd_audio_leer(&g, m, 2048)) { }

    escribe(0x380E, 0x5A);
    for (int i = 0; i < 2; i++) plan_cuadro(&g);
    CHECK(g.son.ram[1] == 0x5A && !g.audio.pendiente && !g.son.irq, "la orden llega con la IRQ, y leerla la suelta");
    CHECK(!g.son.voz[0].parada && g.son.voz[1].parada && g.son.voz[0].pos > 0x80 && g.son.voz[0].pos < 0x200, "suena el primero: %u", g.son.voz[0].pos);
    n = dd_audio_leer(&g, m, 2048);
    int suena = 0;
    for (size_t i = 0; i < n; i++) suena |= m[2 * i] != 0 && m[2 * i] == m[2 * i + 1];
    CHECK(suena, "por los dos lados igual");
    for (int i = 0; i < 8; i++) plan_cuadro(&g);
    CHECK(g.son.voz[0].parada && g.son.voz[0].pos == 0x200, "1024 muestras a 7812,5 Hz son 131 ms, y al terminar se para solo");
    CHECK(!g.son.ajenos && !g.son.cpu.ilegal, "sin nada raro");

    /* Una escritura a los 485,061523332848271810 s, 6 millonésimas después de que empieza la muestra 27129491 del YM2151: ya cuenta en ella. Salió
     * de una partida de casi 9 minutos contra MAME; sin los últimos dígitos de la hora caía en la anterior */
    g.audio.mezclas = 485 * 50 + 3;
    g.audio.ym_n = 27129480;
    g.rep.ahora = g.audio.origen + 1523332848271810u;
    ddragon_sonido_escribir(&g, 0x2800, 0x08);
    CHECK(g.audio.ym_n == 27129492, "la muestra de una hora se cuenta con todos sus dígitos: %llu", (unsigned long long)g.audio.ym_n);

    /* Un ciclo del sonido puede caer un pelo antes de la mezcla y hacerse después. Salió en el segundo 48 de Double Dragon II, en la primera mezcla de
     * un segundo: sin mirarlo, la resta daba la vuelta y el chip sacaba un millón de muestras de más */
    g.audio.mezclas = 48 * 50;
    g.audio.ym_n = 48 * 55930 + 1;
    g.rep.ahora = g.audio.origen - 2505600u;
    ddragon_sonido_escribir(&g, 0x2801, 0x00);
    CHECK(g.audio.ym_n == 48 * 55930 + 1, "antes de la última mezcla no falta ninguna: %llu", (unsigned long long)g.audio.ym_n);
    CHECK(ddragon_sonido_leer(&g, 0x2801) & 0x80, "y el chip queda ocupado tras la escritura");
}

/* --- El estado guardado --- */

static void t_estado(const char *carpeta)
{
    char ruta[1024], err[512] = "";
    snprintf(ruta, sizeof ruta, "%s/estado.bin", carpeta);
    con_sonido();
    con_interrupciones();
    dd_encender(&g);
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

    dd_estado(&g, &e);
    g.dsw[0] = 0x3F;
    CHECK(estado_placa_guardar(&e, ruta, err, sizeof err) == 0, "guardar otra vez: %s", err);
    g.dsw[0] = 0x55;
    CHECK(estado_placa_cargar(&e, ruta, err, sizeof err) == 0 && g.dsw[0] == 0x55, "cargar no mueve los interruptores");
    g.rom[0x100] ^= 1;
    dd_estado(&g, &e);
    CHECK(estado_placa_cargar(&e, ruta, err, sizeof err) != 0, "y con otro programa se rechaza");
    remove(ruta);
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "uso: test_ddragon CARPETA_TEMPORAL\n"); return 2; }
    t_sets();
    t_bus();
    t_ram_comun();
    t_puertos();
    t_interrupciones();
    t_sonido();
    t_estado(argv[1]);
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
