/*
 * Pruebas de The Simpsons sin ROM de ningún juego: los sets, los errores del cargador, el bus de la placa (bancos, ventanas, mandos, K052109
 * y lo que no se escribe), la EEPROM con sus ajustes, y la IRQ, la FIRQ y el perro guardián con un programa inventado. Las pruebas con tus
 * ROM, contra MAME, están en test_simpsons.py, que también compila y corre este programa (recibe una carpeta donde escribir).
 */
#include <stdio.h>
#include <string.h>

#include "konami_correr.h"
#include "simpsons_ajustes.h"
#include "simpsons_estado.h"
#include "simpsons_load.h"
#include "simpsons_placa.h"
#include "simpsons_video.h"

static Simpsons g;     /* 7 MB: no cabe en la pila */

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

/* Cada acceso es un ciclo */
static u8 lee(u16 a) { g.cyc++; return konami_leer(&g, a); }
static void escribe(u16 a, u8 v) { g.cyc++; konami_escribir(&g, a, v); }

/* La tabla se compara con la ficha en test_simpsons.py y el cargador se prueba en placas/comun/tests: aquí, lo de la placa */
static void t_sets(const char *carpeta)
{
    CHECK(simpsons_roms.n == 9, "son 9 sets, no %d", simpsons_roms.n);
    for (int i = 0; i < simpsons_roms.n; i++) {
        const ArcadeSet *s = &simpsons_roms.sets[i];
        CHECK(roms_fin(&simpsons_roms, s, SI_REG_PROG) == SI_ROM_TAM && roms_fin(&simpsons_roms, s, SI_REG_Z80) == SI_ZROM_TAM &&
                  roms_fin(&simpsons_roms, s, SI_REG_TILES) == SI_TILES_TAM && roms_fin(&simpsons_roms, s, SI_REG_SPRITES) == SI_SPRITES_TAM &&
                  roms_fin(&simpsons_roms, s, SI_REG_PCM) == SI_PCM_TAM && roms_fin(&simpsons_roms, s, SI_REG_EEPROM) == SI_NV_TAM,
              "%s: los archivos llenan las regiones", s->set);
        const int dos = !strncmp(s->set, "simpsons2p", 10);
        CHECK(s->jugadores == (dos ? 2 : 4), "%s: %d jugadores", s->set, s->jugadores);
    }
    char err[512] = "";
    CHECK(simpsons_cargar_set(&g, carpeta, "simpsons6p", err, sizeof err) == 1 && strstr(err, "set desconocido"), "un set que no hay: «%s»", err);
    memset(g.rom, 0x55, sizeof g.rom);
    CHECK(simpsons_cargar_set(&g, "no_existe", "simpsons", err, sizeof err) == 1 && strstr(err, "no se pudo abrir"), "sin carpeta: «%s»", err);
    CHECK(g.rom[0] == 0x55 && g.rom[SI_ROM_TAM - 1] == 0x55, "y no se toca la ROM que hubiera");
}

/* Una placa encendida, con cada banco lleno de su número */
static void encender(void)
{
    memset(&g, 0, sizeof g);
    for (u32 i = 0; i < SI_ROM_TAM; i++) g.rom[i] = (u8)(i / SI_BANCO_TAM);
    g.fijo.jugadores = 4;
    simpsons_encender(&g, NULL);
}

static void t_bus(void)
{
    encender();
    CHECK(lee(0x8000) == 0x3C && lee(0xFFFF) == 0x3F, "la parte fija son los cuatro últimos bancos");
    konami_lineas(&g, 0x45);
    CHECK(lee(0x6000) == 0x05 && lee(0x7FFF) == 0x05, "SETLN elige el banco con sus 6 bits bajos");
    CHECK(konami_en_rom(&g, 0x6001) == 0x0A001 && konami_en_rom(&g, 0x8001) == 0x78001 && konami_en_rom(&g, 0x5FFF) == KON_SIN_ROM,
          "y el código recompilado encuentra su lugar");
    escribe(0x6000, 0xAA);
    escribe(0x8000, 0xAA);
    CHECK(lee(0x6000) == 0x05 && lee(0x8000) == 0x3C, "la ROM no se escribe");
    escribe(0x4000, 0x12);
    escribe(0x5FFF, 0x34);
    CHECK(lee(0x4000) == 0x12 && lee(0x5FFF) == 0x34 && g.ram[0] == 0x12 && g.ram[SI_RAM_TAM - 1] == 0x34, "la RAM de trabajo");

    /* Las dos ventanas de 0x1FC2: con cada bit se ve la RAM; sin él, el K052109 */
    escribe(0x0010, 0x01);
    escribe(0x2010, 0x02);
    escribe(0x3010, 0x03);
    escribe(0x1FC2, 0x01);
    escribe(0x0010, 0x11);
    CHECK(g.pal[0x10] == 0x11 && lee(0x0010) == 0x11 && lee(0x2010) == 0x02, "la paleta, con el bit 0");
    escribe(0x1FC2, 0x02);
    escribe(0x2010, 0x22);
    escribe(0x3010, 0x33);
    CHECK(g.spr[0x10] == 0x22 && g.ram3000[0x10] == 0x33 && lee(0x2010) == 0x22 && lee(0x3010) == 0x33 && lee(0x0010) == 0x01,
          "los sprites y la RAM de al lado, con el bit 1");
    escribe(0x1FC2, 0xFF);
    CHECK(g.ventana == 2, "0xFF no cambia nada");
    escribe(0x1FC2, 0x00);
    CHECK(lee(0x0010) == 0x01 && lee(0x2010) == 0x02 && lee(0x3010) == 0x03 && g.k052109.ram[0x2010] == 0x02, "sin ellos, el K052109");
}

static void t_mandos(void)
{
    encender();
    CHECK(lee(0x1F80) == 0xFF && lee(0x1F90) == 0xFF && lee(0x1F93) == 0xFF && (lee(0x1F81) & 1), "en reposo, todo a 1");
    for (int j = 0; j < 4; j++) g.mando[j] = (u8)(1u << j);
    g.monedas = 0x0F;
    g.prueba = 1;
    CHECK(lee(0x1F80) == 0xF0 && !(lee(0x1F81) & 1), "las cuatro monedas y el interruptor de prueba");
    for (int j = 0; j < 4; j++) CHECK(lee((u16)(0x1F90 + j)) == (u8)~(1u << j), "el mando %d", j + 1);
    g.fijo.jugadores = 2;
    CHECK(lee(0x1F80) == 0xFC && lee(0x1F91) == 0xFD && lee(0x1F92) == 0xFF && lee(0x1F93) == 0xFF, "al gabinete de dos le faltan los otros");
}

/* --- La EEPROM, por sus líneas: DI en el bit 7 de 0x1FC2, CLK en el 4 y CS en el 3; DO en el bit 4 de 0x1F81 y listo en el 5 --- */

static void ee_mandar(unsigned v, int n)
{
    while (n-- > 0) {
        const u8 di = (u8)((v >> n & 1u) << 7 | 0x08u);
        escribe(0x1FC2, di);
        escribe(0x1FC2, di | 0x10);
    }
}

static void ee_terminar(void) { escribe(0x1FC2, 0x00); }

static u8 ee_leer(unsigned a)
{
    unsigned v = 0;
    ee_mandar(6u << 9 | a, 12);                 /* 1, 10 y los 9 bits de la dirección */
    CHECK(!(lee(0x1F81) & 0x10), "antes de los datos va un 0");
    for (int i = 0; i < 8; i++) {
        escribe(0x1FC2, 0x08);
        escribe(0x1FC2, 0x18);
        v = v << 1 | (lee(0x1F81) >> 4 & 1u);
    }
    ee_terminar();
    return (u8)v;
}

static void t_eeprom(void)
{
    encender();
    for (unsigned i = 0; i < SI_NV_TAM; i++) g.nv_fabrica[i] = (u8)(i * 7u);
    simpsons_encender(&g, NULL);
    CHECK(ee_leer(5) == 35 && ee_leer(127) == (u8)(127 * 7), "la de fábrica se lee por sus líneas");
    ee_mandar(4u << 9 | 0x180, 12);             /* EWEN: ya se puede escribir */
    ee_terminar();
    ee_mandar(5u << 9 | 5u, 12);
    ee_mandar(0xA6, 8);
    CHECK(!(lee(0x1F81) & 0x20), "mientras escribe no está lista");
    ee_terminar();
    g.cyc += SI_EE_ESCRITURA;
    CHECK((lee(0x1F81) & 0x20) && ee_leer(5) == 0xA6 && g.ee.datos[5] == 0xA6, "y 1750 us después, sí");
}

static void t_ajustes(void)
{
    u8 nv[SI_NV_TAM];
    memset(nv, 0xFF, sizeof nv);
    CHECK(!simpsons_nv_vale(nv), "una EEPROM borrada no vale");
    for (unsigned i = 0; i < SI_NV_TAM; i++) nv[i] = (u8)i;
    CHECK(simpsons_nv_vale(nv), "otra, sí");
    for (int i = 0; i < SI_AJUSTES; i++) {
        for (int v = simpsons_ajuste[i].n - 1; v >= 0; v--) {
            simpsons_ajuste_poner(nv, i, v);
            CHECK(simpsons_ajuste_leer(nv, i) == v, "%s: %d", simpsons_ajuste[i].clave, v);
        }
        simpsons_ajuste_poner(nv, i, 99);
        CHECK(simpsons_ajuste_leer(nv, i) == simpsons_ajuste[i].n - 1, "%s: no pasa del último", simpsons_ajuste[i].clave);
        unsigned suma = 0;
        for (int b = 0; b < 0x7E; b++) suma += nv[b];
        CHECK((nv[0x7E] << 8 | nv[0x7F]) == (int)(suma & 0xFFFF), "%s: la suma cuadra", simpsons_ajuste[i].clave);
    }
}

/* --- La IRQ, la FIRQ y el perro guardián --- */

static u16 donde;
static void codigo(const char *hex)
{
    for (unsigned v; sscanf(hex, "%2x", &v) == 1; hex += 2) {
        g.rom[SI_FIJA + (donde++ - SI_FIJA_DIR)] = (u8)v;
        while (hex[2] == ' ') hex++;
    }
}

static unsigned cuenta(u16 a) { return (unsigned)(g.ram[a - 0x4000] << 8 | g.ram[a - 0x4000 + 1]); }

/* Cuenta las IRQ en 0x4000 y las FIRQ en 0x4002. `con_firq`: 0x1FC2 y el K053246 las dejan salir. `toca`: lee el perro guardián una vez */
static void programa(int con_firq, int toca)
{
    memset(&g, 0, sizeof g);
    g.fijo.jugadores = 4;
    donde = 0x8000;
    codigo("48 5F00");                                          /* lds #5F00 */
    codigo("10 04 3A07 1D00");                                  /* el K052109 deja pasar la IRQ */
    if (con_firq) codigo("10 10 3A07 1FA5 10 04 3A07 1FC2");    /* y el K053246, copiar los sprites y la FIRQ */
    if (toca) codigo("12 07 1FCA");                             /* lda 1FCA */
    codigo("3C AF AE 60 FD");                                   /* andcc #AF / nop / bra al nop */
    donde = 0x9000;
    codigo("C707 4000 10 00 3A07 1D00 10 04 3A07 1D00 9F");     /* incw 4000, suelta la IRQ / rti */
    donde = 0x9100;
    codigo("C707 4002 0C02 10 00 3A07 1FC2 10 04 3A07 1FC2 0E02 9F");
    donde = 0xFFF6;
    codigo("9100 9000");
    donde = 0xFFFE;
    codigo("8000");
    simpsons_encender(&g, NULL);
}

static void t_interrupciones(void)
{
    programa(0, 0);
    for (int i = 0; i < 100; i++) plan_cuadro(&g);
    CHECK(cuenta(0x4000) == 100 && cuenta(0x4002) == 0, "una IRQ por cuadro y ninguna FIRQ: %u y %u", cuenta(0x4000), cuenta(0x4002));
    CHECK(!g.plan.reinicios, "sin tocarlo, el perro guardián no corre");
    programa(1, 0);
    g.spr[0] = 0x80;                            /* un sprite que se ve, con prioridad 5: el K053246 copia los que son así */
    g.spr[1] = 0x05;
    for (int i = 0; i < 100; i++) plan_cuadro(&g);
    CHECK(cuenta(0x4000) == 100 && cuenta(0x4002) == 100, "una y una: %u y %u", cuenta(0x4000), cuenta(0x4002));
    CHECK(g.k053247.objram[0] == 0x8005, "y los sprites, copiados");
    programa(0, 1);
    for (int i = 0; i < 100; i++) plan_cuadro(&g);
    CHECK(!g.plan.reinicios, "tres segundos no han pasado");
    for (int i = 0; i < 100; i++) plan_cuadro(&g);
    CHECK(g.plan.reinicios == 1, "y tras ellos reinicia: %u", (unsigned)g.plan.reinicios);
}

/* La imagen se dibuja al terminar el vblank, y el estado guardado se carga sin perder los chips ni el renderizador */
static void t_video_y_estado(const char *carpeta)
{
    static SimpsonsVideo video;
    static u8 antes[SI_ANCHO * SI_ALTO * 3], despues[SI_ANCHO * SI_ALTO * 3];
    char ruta[1024], err[512] = "";
    snprintf(ruta, sizeof ruta, "%s/estado.bin", carpeta);
    programa(1, 0);
    g.fijo.video = &video;
    for (int i = 0; i < 3; i++) plan_cuadro(&g);
    simpsons_video_imagen(&video, antes);
    CHECK(!antes[0] && !antes[1] && !antes[2], "el color 0 sin escribir es negro");
    escribe(0x1FC2, 0x05);
    escribe(0x0000, 0x12);
    escribe(0x0001, 0x34);
    for (int i = 0; i < 3; i++) plan_cuadro(&g);
    simpsons_video_imagen(&video, antes);
    CHECK(antes[0] || antes[1] || antes[2], "la imagen toma sus colores de la paleta");
    EstadoPlaca e;
    simpsons_estado(&g, &e);
    CHECK(estado_placa_guardar(&e, ruta, err, sizeof err) == 0, "guardar: %s", err);
    const u64 cyc = g.cyc;
    memset(g.pal, 0, sizeof g.pal);
    for (int i = 0; i < 3; i++) plan_cuadro(&g);
    simpsons_video_imagen(&video, despues);
    CHECK(memcmp(antes, despues, sizeof antes) != 0, "sin paleta, otra");
    simpsons_estado(&g, &e);
    CHECK(estado_placa_cargar(&e, ruta, err, sizeof err) == 0 && g.cyc == cyc && g.fijo.video == &video && g.k052109.rom == g.tiles,
          "cargar: %s", err);
    simpsons_video_dibujar(&g);
    simpsons_video_imagen(&video, despues);
    CHECK(!memcmp(antes, despues, sizeof antes), "y vuelve la imagen");
    remove(ruta);
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "uso: test_simpsons CARPETA_TEMPORAL\n"); return 2; }
    t_sets(argv[1]);
    t_bus();
    t_mandos();
    t_eeprom();
    t_ajustes();
    t_interrupciones();
    t_video_y_estado(argv[1]);
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
