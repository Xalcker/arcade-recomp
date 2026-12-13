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

#define CRC_ESPERADO 0x2e748761u   /* medido con 750 cuadros; si cambia el dibujo a propósito, se vuelve a fijar */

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
}

/* La entrada de prueba de ssrun: una moneda en los cuadros 100 y 600 */
static void entrada(Ss *s, long cuadro)
{
    ss_pulsar_monedas(s, 0x01, cuadro % 500 >= 100 && cuadro % 500 < 103);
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
