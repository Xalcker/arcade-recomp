/*
 * xmencheck: comprueba tus ROM de X-Men y corre unas instrucciones del 68000 (G1). Mismo papel que snowbroscheck en Snow Bros.
 *
 *   xmencheck CARPETA [--set NOMBRE | --todos] [--instrucciones N] [--volcar-rom ARCHIVO] [--volcar-regiones PREFIJO]
 *             [--leer DIR,DIR...]
 *
 * CARPETA es la del set padre (xmen); los clones están en CARPETA/<clon>/ (los archivos que un clon comparte con el padre se
 * buscan en CARPETA). Por cada set comprueba tamaño, CRC-32 y SHA-1 de sus 13 archivos, arma las regiones y dice dónde
 * arranca. Con --instrucciones N corre N instrucciones desde el reset con el bus de G1. Con --volcar-rom escribe la ventana
 * de ROM del 68000 (0x000000-0x0FFFFF) tal como la ve la CPU, y con --volcar-regiones las regiones del Z80 (.zrom), los
 * gráficos (.tiles y .sprites) y las muestras (.pcm), para compararlas con las de MAME
 * (juegos/xmen/mame/volcar_programa.lua). Con --leer lee esas direcciones (hexadecimales) con el bus, en palabra y en byte, y
 * las imprime como `leer DIR 16=VVVV 8=VV`, igual que el script de MAME. Sale con 0 si todo coincide, 1 si algún set falla y
 * 2 si el uso es incorrecto.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sha1.h"
#include "xmen_load.h"

static Xmen g;     /* 9 MB: no cabe en la pila */

static int uso(void)
{
    fprintf(stderr, "uso: xmencheck CARPETA [--set NOMBRE | --todos] [--instrucciones N] [--volcar-rom ARCHIVO] "
                    "[--volcar-regiones PREFIJO] [--leer DIR,DIR...]\n");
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

static int volcar(const char *ruta, const void *datos, size_t tam)
{
    FILE *f = fopen(ruta, "wb");
    if (!f) { fprintf(stderr, "no se pudo escribir %s\n", ruta); return 1; }
    size_t n = fwrite(datos, 1, tam, f);
    fclose(f);
    return n == tam ? 0 : 1;
}

static int volcar_regiones(const char *prefijo)
{
    static const struct { const char *ext; const u8 *datos; size_t tam; } r[] = {
        { ".zrom", g.zrom, sizeof g.zrom }, { ".tiles", g.tiles, sizeof g.tiles },
        { ".sprites", g.sprites, sizeof g.sprites }, { ".pcm", g.pcm, sizeof g.pcm },
    };
    for (size_t i = 0; i < sizeof r / sizeof r[0]; i++) {
        char ruta[1024];
        snprintf(ruta, sizeof ruta, "%s%s", prefijo, r[i].ext);
        if (volcar(ruta, r[i].datos, r[i].tam)) return 1;
    }
    return 0;
}

/* El reset del 68000: el vector 0 (SSP) y el 1 (PC) de la ROM */
static void encender(void)
{
    g.cyc = 0;
    g.unmapped = 0;
    memset(g.exc_count, 0, sizeof g.exc_count);
    xmen_puertos_en_reposo(&g);
    m68k_reset(&g);
}

typedef struct {
    long instrucciones;
    const char *volcar_rom, *regiones, *leer;
} Pedido;

/* Un set: 0 si todo coincide */
static int comprobar(const char *carpeta, const char *set, const Pedido *p)
{
    char err[512] = "";
    memset(&g, 0, sizeof g);
    if (xmen_cargar_set(&g, carpeta, set, err, sizeof err)) {
        printf("%s: FALLA: %s\n", set, err);
        return 1;
    }
    char hex[41];
    sha1_hex(g.rom, sizeof g.rom, hex);
    printf("%s: 13 archivos verificados (tamaño, CRC-32 y SHA-1)\n", set);
    printf("%s: rom68k sha1 %s\n", set, hex);

    encender();
    printf("%s: reset SSP=%06X PC=%06X ciclos=%llu\n", set, g.cpu.a[7] & 0xFFFFFFu, g.cpu.pc & 0xFFFFFFu,
           (unsigned long long)g.cyc);

    if (p->instrucciones > 0) {
        long hechas = 0;
        while (hechas < p->instrucciones && !g.cpu.halted) { m68k_step(&g); hechas++; }
        printf("%s: %ld instrucciones: PC=%06X ciclos=%llu detenido=%d sin_dispositivo=%lu ultima_sin_dispositivo=%06X\n", set,
               hechas, g.cpu.pc & 0xFFFFFFu, (unsigned long long)g.cyc, g.cpu.halted, (unsigned long)g.unmapped,
               (unsigned)g.ult_sin_dispositivo);
        for (int v = 0; v < VEC_COUNT; v++)
            if (g.exc_count[v]) printf("%s: excepciones vector %d: %lu\n", set, v, (unsigned long)g.exc_count[v]);
    }
    if (p->volcar_rom && volcar(p->volcar_rom, g.rom, sizeof g.rom)) return 1;
    if (p->regiones && volcar_regiones(p->regiones)) return 1;
    if (p->leer) leer_direcciones(p->leer);
    return 0;
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *set = NULL;
    int todos = 0;
    Pedido p = { 0, NULL, NULL, NULL };
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--todos")) todos = 1;
        else if (!strcmp(argv[i], "--set") && i + 1 < argc) set = argv[++i];
        else if (!strcmp(argv[i], "--instrucciones") && i + 1 < argc) p.instrucciones = strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--volcar-rom") && i + 1 < argc) p.volcar_rom = argv[++i];
        else if (!strcmp(argv[i], "--volcar-regiones") && i + 1 < argc) p.regiones = argv[++i];
        else if (!strcmp(argv[i], "--leer") && i + 1 < argc) p.leer = argv[++i];
        else if (argv[i][0] != '-' && !carpeta) carpeta = argv[i];
        else return uso();
    }
    if (!carpeta || (todos && set) || (todos && (p.volcar_rom || p.regiones))) return uso();
    if (!todos && !set) set = xmen_nombre_de_set(0);

    int malos = 0;
    if (todos) {
        for (int i = 0; i < xmen_num_sets(); i++) malos += comprobar(carpeta, xmen_nombre_de_set(i), &p);
        printf("%d de %d sets coinciden\n", xmen_num_sets() - malos, xmen_num_sets());
    } else {
        malos = comprobar(carpeta, set, &p);
    }
    return malos ? 1 : 0;
}
