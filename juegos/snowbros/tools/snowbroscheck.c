/*
 * snowbroscheck: comprueba tus ROM de Snow Bros y corre unas instrucciones del 68000 (G1). Mismo papel que tmnt2check en TMNT2.
 *
 *   snowbroscheck CARPETA [--set NOMBRE | --todos] [--instrucciones N] [--volcar-rom ARCHIVO] [--leer DIR,DIR...]
 *
 * CARPETA es la del set padre (snowbros); los clones están en CARPETA/<clon>/ (los archivos que un clon comparte con el padre
 * se buscan en CARPETA). Por cada set comprueba tamaño, CRC-32 y SHA-1 de sus 4 archivos (dos del 68000, el del Z80 y el de
 * gráficos), entrelaza el programa del 68000 y dice dónde arranca. Con --instrucciones N corre N instrucciones desde el reset
 * con el bus de G1 (solo ROM y RAM; lo demás se lee como 0). Con --volcar-rom escribe la ventana de ROM del 68000
 * (0x000000-0x03FFFF) tal como la ve la CPU, para compararla con la de MAME (juegos/snowbros/mame/volcar_programa.lua). Con
 * --leer lee esas direcciones (hexadecimales) con el bus, en palabra y en byte, y las imprime como `leer DIR 16=VVVV 8=VV`,
 * igual que el script de MAME. Sale con 0 si todo coincide, 1 si algún set falla y 2 si el uso es incorrecto.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sha1.h"
#include "snowbros_load.h"

static Snowbros g;     /* 600 KB: no cabe en la pila */

static int uso(void)
{
    fprintf(stderr, "uso: snowbroscheck CARPETA [--set NOMBRE | --todos] [--instrucciones N] [--volcar-rom ARCHIVO] [--leer DIR,DIR...]\n");
    return 2;
}

/* Lee cada dirección de la lista (hexadecimal, separada por comas) con el bus: una palabra y un byte. La dirección tiene que
 * ser par (la palabra); el byte es el de esa misma dirección. */
static void leer_direcciones(const char *lista)
{
    char copia[512];
    snprintf(copia, sizeof copia, "%s", lista);
    for (char *t = strtok(copia, ","); t; t = strtok(NULL, ",")) {
        unsigned long a = strtoul(t, NULL, 16) & 0xFFFFFFul;
        uint16_t w = m68k_rd16(&g, (uint32_t)a);
        uint8_t b = m68k_rd8(&g, (uint32_t)a);
        printf("leer %06lx 16=%04x 8=%02x\n", a, (unsigned)w, (unsigned)b);
    }
}

static int volcar(const char *ruta)
{
    FILE *f = fopen(ruta, "wb");
    if (!f) { fprintf(stderr, "no se pudo escribir %s\n", ruta); return 1; }
    size_t n = fwrite(g.rom, 1, sizeof g.rom, f);
    fclose(f);
    return n == sizeof g.rom ? 0 : 1;
}

/* El reset del 68000: el vector 0 (SSP) y el 1 (PC) de la ROM */
static void encender(void)
{
    memset(g.ram, 0, sizeof g.ram);
    g.cyc = 0;
    g.unmapped = 0;
    memset(g.exc_count, 0, sizeof g.exc_count);
    m68k_reset(&g);
}

/* Un set: 0 si todo coincide */
static int comprobar(const char *carpeta, const char *set, long instrucciones, const char *volcar_rom, const char *leer)
{
    char err[512] = "";
    memset(&g, 0, sizeof g);
    if (snowbros_cargar_set(&g, carpeta, set, err, sizeof err)) {
        printf("%s: FALLA: %s\n", set, err);
        return 1;
    }
    char hex[41];
    sha1_hex(g.rom, sizeof g.rom, hex);
    printf("%s: 4 archivos verificados (tamaño, CRC-32 y SHA-1)\n", set);
    printf("%s: rom68k sha1 %s\n", set, hex);

    encender();
    printf("%s: reset SSP=%06X PC=%06X ciclos=%llu\n", set, g.cpu.a[7] & 0xFFFFFFu, g.cpu.pc & 0xFFFFFFu, (unsigned long long)g.cyc);

    if (instrucciones > 0) {
        long hechas = 0;
        while (hechas < instrucciones && !g.cpu.halted) { m68k_step(&g); hechas++; }
        printf("%s: %ld instrucciones: PC=%06X ciclos=%llu detenido=%d sin_dispositivo=%lu ultima_sin_dispositivo=%06X\n", set, hechas,
               g.cpu.pc & 0xFFFFFFu, (unsigned long long)g.cyc, g.cpu.halted, (unsigned long)g.unmapped,
               (unsigned)g.ult_sin_dispositivo);
        for (int v = 0; v < VEC_COUNT; v++)
            if (g.exc_count[v]) printf("%s: excepciones vector %d: %lu\n", set, v, (unsigned long)g.exc_count[v]);
    }
    if (volcar_rom && volcar(volcar_rom)) return 1;
    if (leer) leer_direcciones(leer);
    return 0;
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *set = NULL, *volcar_rom = NULL, *leer = NULL;
    int todos = 0;
    long instrucciones = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--todos")) todos = 1;
        else if (!strcmp(argv[i], "--set") && i + 1 < argc) set = argv[++i];
        else if (!strcmp(argv[i], "--instrucciones") && i + 1 < argc) instrucciones = strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--volcar-rom") && i + 1 < argc) volcar_rom = argv[++i];
        else if (!strcmp(argv[i], "--leer") && i + 1 < argc) leer = argv[++i];
        else if (argv[i][0] != '-' && !carpeta) carpeta = argv[i];
        else return uso();
    }
    if (!carpeta || (todos && set) || (todos && volcar_rom)) return uso();
    if (!todos && !set) set = snowbros_nombre_de_set(0);

    int malos = 0;
    if (todos) {
        for (int i = 0; i < snowbros_num_sets(); i++) malos += comprobar(carpeta, snowbros_nombre_de_set(i), instrucciones, NULL, leer);
        printf("%d de %d sets coinciden\n", snowbros_num_sets() - malos, snowbros_num_sets());
    } else {
        malos = comprobar(carpeta, set, instrucciones, volcar_rom, leer);
    }
    return malos ? 1 : 0;
}
