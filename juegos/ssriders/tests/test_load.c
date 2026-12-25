/*
 * Pruebas del bus y de la carga, sin ROMs: datos sintéticos y el valor de comprobación del CRC-32.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crc32.h"
#include "kt2.h"
#include "kt2_load.h"

static int fallos = 0;

#define CHECK(c) do { \
        if (!(c)) { fprintf(stderr, "FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); fallos++; } \
    } while (0)

int main(void)
{
    /* CRC-32 estándar: "123456789" da 0xCBF43926 */
    CHECK(crc32_calcular("123456789", 9) == 0xCBF43926u);
    /* contra la definición bit a bit, con todos los restos de la división entre ocho */
    static unsigned char datos[4096];
    for (size_t i = 0; i < sizeof datos; i++) datos[i] = (unsigned char)(i * 31 + (i >> 7));
    for (size_t n = 4080; n <= sizeof datos; n++) {
        uint32_t c = 0xFFFFFFFFu;
        for (size_t i = 0; i < n; i++) {
            c ^= datos[i];
            for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
        }
        CHECK(crc32_calcular(datos, n) == (uint32_t)~c);
    }

    Kt2 *g = calloc(1, sizeof *g);
    if (!g) { fprintf(stderr, "sin memoria\n"); return 1; }

    /* Los cuatro archivos del 68000 de cada set llenan la ROM: dos en 0x000000-0x07FFFF y dos en 0x080000-0x0BFFFF. El
     * cargador, que es común, se prueba en placas/comun/tests */
    for (int i = 0; i < kt2_roms.n; i++) CHECK(roms_fin(&kt2_roms, &kt2_roms.sets[i], KT2_REG_PROG) == KT2_ROM_TAM);

    /* Bus: lectura big-endian, ROM de solo lectura, RAM escribible, lo demás no mapeado */
    g->rom[0] = 0xAC; g->rom[1] = 0x02;
    CHECK(m68k_rd16(g, 0) == 0xAC02);
    m68k_wr16(g, 0, 0x1234);
    CHECK(m68k_rd16(g, 0) == 0xAC02);
    m68k_wr16(g, KT2_RAM_BASE, 0xBEEF);
    CHECK(m68k_rd16(g, KT2_RAM_BASE) == 0xBEEF);
    CHECK(m68k_rd8(g, KT2_RAM_BASE) == 0xBE);
    CHECK(m68k_rd8(g, KT2_RAM_BASE + 1) == 0xEF);
    unsigned antes = g->unmapped;
    CHECK(m68k_rd8(g, 0x200000) == 0xFF);
    CHECK(g->unmapped == antes + 1);
    CHECK(m68k_peek16(g, 0x200000) == 0xFFFF);
    CHECK(g->unmapped == antes + 1);   /* peek no cuenta */

    /* Imagen de fábrica de la EEPROM: tabla de 0x019A52, firma de 0x001DC6 y checksum que pide el juego.
     * Datos sintéticos en la ROM (no son los del juego): la regla es la que se comprueba. */
    for (unsigned i = 0; i < 0x76; i++) g->rom[0x019A52 + i] = (u8)(i * 3 + 1);
    static const u8 firma[6] = { 0x90, 0x64, 0x45, 0x41, 0x43, 0x00 };
    memcpy(&g->rom[0x001DC6], firma, sizeof firma);
    u8 img[128];
    CHECK(ss_eeprom_de_fabrica(g, img) == 0);
    CHECK(memcmp(img, &g->rom[0x019A52], 0x76) == 0);
    CHECK(memcmp(&img[0x78], firma, sizeof firma) == 0);
    unsigned total = 0;
    for (unsigned i = 0; i < 0x80; i++) total += img[i];
    CHECK(total == (unsigned)(img[0x7E] << 8 | img[0x7F]));   /* suma de los 128 bytes = checksum BE */
    CHECK(img[0x7F] == 0);
    /* Sin la firma de la ROM no se inventa la imagen (otra revisión del programa) */
    g->rom[0x001DC6] = 0;
    CHECK(ss_eeprom_de_fabrica(g, img) == 1);

    free(g);
    if (fallos) { fprintf(stderr, "%d fallos\n", fallos); return 1; }
    puts("test_load: OK");
    return 0;
}
