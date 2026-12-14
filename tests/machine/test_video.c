/*
 * Pruebas del vídeo. Sin argumentos: el búfer de sprites del K053245 y los registros del K053244 (sin ROMs).
 * Con la carpeta del set como argumento: corre 750 cuadros con una entrada fija (una moneda en el cuadro 100,
 * otra en el 600), dibuja la pantalla de Konami con «PRESS START» y comprueba que la imagen tiene contenido y que
 * su CRC-32 es el esperado (regresión del dibujo; el CRC es de la imagen de salida, no contiene datos del juego).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ss.h"
#include "ss_io.h"
#include "ss_load.h"
#include "ss_placa.h"
#include "ss_video.h"

static int fallos = 0;

#define CHECK(c) do { \
        if (!(c)) { fprintf(stderr, "FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); fallos++; } \
    } while (0)

#define CRC_ESPERADO 0x2e748761u   /* cuadro 750; igual que la captura de MAME 0.289; si cambia el dibujo a propósito, se vuelve a fijar */

#define CRC2_ESPERADO 0x95502f7au  /* cuadro 1750: Steve en el nivel 1; igual que la captura de MAME 0.289 (CRC-32 de los píxeles RGB) */

static Ss g;    /* static: el Ss es grande */

static void sin_roms(void)
{
    /* La palabra i del chip es la palabra ((i & 7) << 1) | ((i >> 3) << 6) de la RAM de sprites */
    for (u32 w = 0; w < 0x2000u; w++) {
        u32 a = 0x180000u + 2 * w;
        ss_io_wr(&g, a, (u16)(0x1000u + w), SS_LANE_PALABRA);
    }
    /* Escribir el registro 6 (byte par de 0x5A000C) copia la RAM al búfer */
    ss_io_wr(&g, 0x5A000Cu, 0x0000, SS_LANE_PAR);
    CHECK(g.k53245_buf[0] == 0x1000u + 0u);                       /* i = 0: palabra 0 */
    CHECK(g.k53245_buf[1] == 0x1000u + 2u);                       /* i = 1: palabra 2 */
    CHECK(g.k53245_buf[7] == 0x1000u + 14u);                      /* i = 7: palabra 14 */
    CHECK(g.k53245_buf[8] == 0x1000u + 64u);                      /* i = 8: palabra 64 */
    CHECK(g.k53245_buf[0x3FF] == 0x1000u + (14u | (127u << 6)));  /* la última */

    /* El registro 7 (byte impar de 0x5A000C) limpia la primera palabra de cada sprite */
    ss_io_wr(&g, 0x5A000Cu, 0x0000, SS_LANE_IMPAR);
    CHECK(g.k53245_buf[0] == 0 && g.k53245_buf[8] == 0 && g.k53245_buf[0x3F8] == 0);
    CHECK(g.k53245_buf[1] == 0x1000u + 2u);

    /* A1 no está conectado: 0x5A000E es un espejo de 0x5A000C, y los registros se guardan en su dirección canónica */
    ss_io_wr(&g, 0x5A0000u, 0xAB00, SS_LANE_PAR);
    ss_io_wr(&g, 0x5A0002u, 0xCD00, SS_LANE_PAR);                 /* mismo registro 0 */
    CHECK(g.k53244[0] == 0xCD);
    CHECK((ss_io_rd(&g, 0x5A0002u, SS_LANE_PALABRA) >> 8) == 0xCD);

    /* Escribir en 0x1C0802 reparte prioridades de hardware (1, 2, 3...) según la prioridad lógica, que es el
     * byte alto de la palabra 3 de cada sprite: primero las de 1, luego las de 2, y así hasta 0x80 */
    memset(g.spr, 0, sizeof g.spr);
    g.spr[128 * 5 + 6] = 0x02;
    g.spr[128 * 9 + 6] = 0x01;
    g.spr[128 * 3 + 6] = 0x02;
    g.spr[128 * 7 + 6] = 0x80;
    g.spr[128 * 4 + 6] = 0x03;                                    /* no es potencia de 2: no recibe prioridad */
    ss_io_wr(&g, 0x1C0802u, 0, SS_LANE_PALABRA);
    CHECK(g.spr[128 * 9 + 1] == 1);
    CHECK(g.spr[128 * 3 + 1] == 2);
    CHECK(g.spr[128 * 5 + 1] == 3);
    CHECK(g.spr[128 * 7 + 1] == 4);
    CHECK(g.spr[128 * 4 + 1] == 0);
    ss_io_wr(&g, 0x1C0800u, 0, SS_LANE_PALABRA);                  /* el otro registro no reparte nada */
    CHECK(g.spr[128 * 9 + 1] == 1);
}

/* La entrada de prueba de ssrun y de tools/mame/captura.lua: monedas en los cuadros 100 y 600, Start en el 800 y
 * un botón o dirección del jugador 1 (cambia cada 40 cuadros) pulsado 8 de cada 40. Solo los seis bits que tiene el puerto
 * P1 de MAME y todo suelto al empezar cada cuadro, igual que ssrun y los scripts de tools/mame */
static void entrada(Ss *s, long cuadro)
{
    ss_pulsar_monedas(s, 0x01, cuadro % 500 >= 100 && cuadro % 500 < 103);
    u8 m = (u8)((1u << (((cuadro / 40) * 7u + 1u) % 8u)) & 0x3Fu);
    if (cuadro >= 800 && cuadro < 810) m = 0x10;
    ss_pulsar(s, 0, 0xFF, 0);
    ss_pulsar(s, 0, m, cuadro % 40 < 8 || (cuadro >= 800 && cuadro < 810));
}

static void con_roms(const char *carpeta)
{
    char err[256];
    u8 eeprom[128];
    CHECK(ss_cargar_programa(&g, carpeta, err, sizeof err) == 0);
    CHECK(ss_cargar_sonido(&g, carpeta, err, sizeof err) == 0);
    CHECK(ss_eeprom_de_fabrica(&g, eeprom) == 0);
    SsVideo *v = ss_video_nuevo();
    CHECK(v != NULL);
    if (!v) return;
    if (ss_video_cargar(v, carpeta, err, sizeof err) != 0) { fprintf(stderr, "FALLA: %s\n", err); fallos++; ss_video_libre(v); return; }
    ss_encender(&g, eeprom);
    g.video = v;

    static u8 rgb[SS_ANCHO * SS_ALTO * 3];
    CHECK(ss_video_dibujar(v, rgb, NULL) == 0);                   /* sin foto todavía */
    for (long k = 0; k < 750; k++) { entrada(&g, k); ss_cuadro(&g); }
    unsigned nimp = 0;
    CHECK(ss_video_dibujar(v, rgb, &nimp) == 1);
    CHECK(nimp == 0);

    /* Contenido: más de 8 colores distintos y píxeles claros y oscuros */
    static unsigned char visto[1 << 12];
    unsigned colores = 0, claros = 0, oscuros = 0;
    for (size_t i = 0; i < (size_t)SS_ANCHO * SS_ALTO; i++) {
        unsigned c = (unsigned)(rgb[3 * i] >> 4) << 8 | (unsigned)(rgb[3 * i + 1] >> 4) << 4 | (rgb[3 * i + 2] >> 4);
        if (!visto[c]) { visto[c] = 1; colores++; }
        unsigned l = (unsigned)rgb[3 * i] + rgb[3 * i + 1] + rgb[3 * i + 2];
        if (l > 600) claros++;
        if (l < 90) oscuros++;
    }
    CHECK(colores > 8);
    CHECK(claros > 200 && oscuros > 1000);
    uint32_t crc = ss_crc32(rgb, sizeof rgb);
    printf("imagen del cuadro 750: %u colores, CRC-32 %08lx\n", colores, (unsigned long)crc);
    if (CRC_ESPERADO) CHECK(crc == CRC_ESPERADO);
    /* Con la partida en marcha (Start en el cuadro 800) tiene que salir el jugador en el nivel 1: antes de aplicar
     * las prioridades de sprites de la protección el 68000 se quedaba esperando y la escena no cambiaba */
    static u8 rgb2[SS_ANCHO * SS_ALTO * 3];
    /* Escenas de atenuado y sombra: el juego no las produce en esta partida, así que se fuerzan los registros al
     * fotografiar el vblank (ss_video_forzar) en cuatro cuadros. Las combinaciones son las 36 de `ssrun --variantes` y
     * tools/mame/variantes.lua; los CRC son los de las capturas de MAME 0.289 con esos mismos registros forzados. */
    static const struct { long cuadro; int dv, dc, en, sombra; uint32_t crc; const char *que; } var[4] = {
        { 1549, 3, 0x00, 0x2E, 0, 0x017ce23c, "atenuado (factor 11/8, capas y sprites)" },
        { 1689, 0, 0x00, 0x3E, 1, 0x2ebae834, "resaltado de sprites (1/0,6)" },
        { 1809, 0, 0x10, 0x3E, 1, 0x0043548c, "sombra de sprites (0,6)" },
        { 1849, 7, 0x10, 0x2E, 1, 0xb6c20d09, "atenuado y sombra a la vez" },
    };
    for (long k = 750; k < 1850; k++) {
        entrada(&g, k);
        int forzar = -1;
        for (int j = 0; j < 4; j++) if (var[j].cuadro == k) forzar = j;
        if (forzar >= 0) ss_video_forzar(v, 1, var[forzar].dv, var[forzar].dc, var[forzar].en, var[forzar].sombra);
        ss_cuadro(&g);
        if (forzar >= 0) {
            unsigned sombra, resalte, atenuado;
            CHECK(ss_video_dibujar(v, rgb2, &nimp) == 1);
            ss_video_estadistica(v, &sombra, &resalte, &atenuado);
            uint32_t c = ss_crc32(rgb2, sizeof rgb2);
            printf("%s (cuadro %ld): CRC-32 %08lx, sombra %u, resalte %u, atenuado %u\n", var[forzar].que, k + 1, (unsigned long)c,
                   sombra, resalte, atenuado);
            CHECK(c == var[forzar].crc);
            ss_video_forzar(v, 0, 0, 0, 0, 0);
        }
        if (k == 1749) {
            /* Con la partida en marcha (Start en el cuadro 800) tiene que salir el jugador en el nivel 1: antes de aplicar
             * las prioridades de sprites de la protección el 68000 se quedaba esperando y la escena no cambiaba */
            CHECK(ss_video_dibujar(v, rgb2, &nimp) == 1);
            uint32_t crc2 = ss_crc32(rgb2, sizeof rgb2);
            printf("imagen del cuadro 1750: CRC-32 %08lx\n", (unsigned long)crc2);
            if (CRC2_ESPERADO) CHECK(crc2 == CRC2_ESPERADO);
        }
    }
    ss_video_libre(v);
}

int main(int argc, char **argv)
{
    sin_roms();
    if (argc > 1) con_roms(argv[1]);
    if (fallos) { fprintf(stderr, "%d fallos\n", fallos); return 1; }
    printf("video: ok%s\n", argc > 1 ? " (con ROMs)" : "");
    return 0;
}
