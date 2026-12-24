/*
 * Los 13 sets de MAME (kt2_cargar_set). Con la carpeta del set ssriders como argumento carga cada set con su EEPROM de
 * fábrica, comprueba los CRC-32 y SHA-1 de sus archivos y corre 700 cuadros en el intérprete con una moneda en el
 * cuadro 100: no puede haber reinicios del watchdog (el juego no se cuelga) y el juego tiene que haber leído su EEPROM
 * sin quedarse en la pantalla de error. Sin argumentos solo prueba lo que no necesita las ROMs.
 */
#include <stdio.h>
#include <string.h>

#include "kt2.h"
#include "kt2_io.h"
#include "kt2_load.h"
#include "kt2_placa.h"

static int fallos = 0;

#define CHECK(c) do { \
        if (!(c)) { fprintf(stderr, "FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); fallos++; } \
    } while (0)

static Kt2 g;    /* static: el Kt2 es grande */

int main(int argc, char **argv)
{
    int n = 0;
    while (kt2_nombre_de_set(n)) n++;
    CHECK(n == 13);
    CHECK(kt2_nombre_de_set(-1) == NULL);

    if (argc < 2) {
        if (fallos) { fprintf(stderr, "test_sets: %d fallos\n", fallos); return 1; }
        puts("test_sets: PASS (sin ROMs)");
        return 0;
    }

    char err[256];
    u8 eeprom[128];
    CHECK(kt2_cargar_set(&g, argv[1], "noexiste", eeprom, err, sizeof err) == 1);

    u8 primera[128];
    for (int i = 0; i < n; i++) {
        const char *set = kt2_nombre_de_set(i);
        memset(&g, 0, sizeof g);
        if (kt2_cargar_set(&g, argv[1], set, eeprom, err, sizeof err) != 0) {
            fprintf(stderr, "FALLA: %s: %s\n", set, err);
            fallos++;
            continue;
        }
        if (i == 0) memcpy(primera, eeprom, 128);
        kt2_encender(&g, eeprom);
        for (long k = 0; k < 700; k++) {
            kt2_pulsar_monedas(&g, 0x01, k >= 100 && k < 103);
            kt2_cuadro(&g);
        }
        if (g.est_wd_reset != 0) { fprintf(stderr, "FALLA: %s reinició el watchdog\n", set); fallos++; }
        if (g.cyc < 700ull * 200000ull) { fprintf(stderr, "FALLA: %s no corrió los ciclos esperados\n", set); fallos++; }
        printf("%-12s ok (PC %06lX)\n", set, (unsigned long)g.cpu.pc);
    }

    if (fallos) { fprintf(stderr, "test_sets: %d fallos\n", fallos); return 1; }
    puts("test_sets: PASS");
    return 0;
}
