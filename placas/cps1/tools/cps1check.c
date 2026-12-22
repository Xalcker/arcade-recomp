/*
 * Comprobador de la placa CPS1: cada juego lo compila con su tabla de sets (sf2check, sf2cecheck...).
 *
 *   <juego>check --listar                              los sets que se pueden cargar
 *   <juego>check CARPETA [--set S]                     carga y comprueba un set
 *   <juego>check CARPETA --todos                       carga y comprueba todos
 *
 * Opciones tras cargar (con un set):
 *   --volcar DIR     escribe maincpu.bin (tal como lo lee el 68000), gfx.bin, audiocpu.bin y oki.bin
 *   --leer a,b,c     lee esas direcciones (hexadecimales) por el bus, como volcar_regiones.lua
 *   --ram            sondea qué direcciones se comportan como RAM, como volcar_regiones.lua
 *   --correr N       reinicia el 68000 y corre N instrucciones con el intérprete (todavía sin E/S ni IRQ)
 *   --imagen ARCHIVO en vez de una ROM, una imagen cruda del programa (no pide CARPETA)
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cps1_load.h"

static Cps1 placa;

static int volcar(const char *dir, const char *nombre, const u8 *d, size_t n)
{
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/%s", dir, nombre);
    FILE *f = fopen(ruta, "wb");
    if (!f) { fprintf(stderr, "no se pudo escribir %s\n", ruta); return 1; }
    int malo = fwrite(d, 1, n, f) != n;
    malo |= fclose(f) != 0;
    return malo;
}

static long ejecutadas, tope;

static int contar(Cps1 *g) { return ++ejecutadas >= tope || g->cpu.halted; }

static void correr(long n)
{
    ejecutadas = 0;
    tope = n;
    m68k_reset(&placa);
    m68k_run(&placa, contar);
    uint32_t excepciones = 0;
    for (int i = 0; i < VEC_COUNT; i++) excepciones += placa.exc_count[i];
    printf("correr instrucciones=%ld ciclos=%" PRIu64 " pc=%06x detenido=%d excepciones=%u sin_dispositivo=%u ultima=%06x vectores=",
           ejecutadas, placa.cyc, (unsigned)placa.cpu.pc, placa.cpu.halted, (unsigned)excepciones, (unsigned)placa.unmapped,
           (unsigned)placa.ult_sin_dispositivo);
    for (int i = 0; i < VEC_COUNT; i++)
        if (placa.exc_count[i]) printf("%d:%u,", i, (unsigned)placa.exc_count[i]);
    printf("\n");
}

static void leer(const char *lista)
{
    char *copia = malloc(strlen(lista) + 1);
    if (!copia) return;
    strcpy(copia, lista);
    for (char *p = strtok(copia, ","); p; p = strtok(NULL, ",")) {
        uint32_t a = (uint32_t)strtoul(p, NULL, 16);
        unsigned v16 = m68k_rd16(&placa, a), v8 = m68k_rd8(&placa, a);
        printf("leer %06x 16=%04x 8=%02x\n", (unsigned)a, v16, v8);
    }
    free(copia);
}

static int es_ram(uint32_t a)
{
    uint16_t antes = m68k_rd16(&placa, a);
    m68k_wr16(&placa, a, 0x55AA);
    uint16_t uno = m68k_rd16(&placa, a);
    m68k_wr16(&placa, a, 0xAA55);
    uint16_t dos = m68k_rd16(&placa, a);
    m68k_wr16(&placa, a, antes);
    return uno == 0x55AA && dos == 0xAA55;
}

/* Por bloques de 256 bytes, en su primera y en su última palabra */
static void sondear_ram(void)
{
    uint32_t ini = 0;
    int dentro = 0;
    printf("ram");
    for (uint32_t a = 0; a <= 0x1000000u; a += 0x100u) {
        int ram = a < 0x1000000u && es_ram(a) && es_ram(a + 0xFEu);
        if (ram && !dentro) ini = a;
        else if (!ram && dentro) printf(" %06x-%06x", (unsigned)ini, (unsigned)(a - 1));
        dentro = ram;
    }
    printf("\n");
}

static int usar(const char *dir_volcado, const char *lecturas, int ram, long instrucciones)
{
    int malo = 0;
    if (dir_volcado) {
        malo |= volcar(dir_volcado, "maincpu.bin", placa.rom, sizeof placa.rom);
        if (placa.gfx) {
            malo |= volcar(dir_volcado, "gfx.bin", placa.gfx, placa.gfx_tam);
            malo |= volcar(dir_volcado, "audiocpu.bin", placa.zrom, sizeof placa.zrom);
            malo |= volcar(dir_volcado, "oki.bin", placa.oki, sizeof placa.oki);
        }
    }
    if (lecturas) leer(lecturas);
    if (ram) sondear_ram();
    if (instrucciones > 0) correr(instrucciones);
    return malo;
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *set = cps1_juego.id, *dir_volcado = NULL, *lecturas = NULL, *imagen = NULL;
    long instrucciones = 0;
    int todos = 0, ram = 0;
    char err[1200];

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "--listar") == 0) {
            for (int k = 0; k < cps1_juego.n; k++) puts(cps1_juego.sets[k].set);
            return 0;
        }
        if (strcmp(a, "--todos") == 0) todos = 1;
        else if (strcmp(a, "--set") == 0 && i + 1 < argc) set = argv[++i];
        else if (strcmp(a, "--volcar") == 0 && i + 1 < argc) dir_volcado = argv[++i];
        else if (strcmp(a, "--leer") == 0 && i + 1 < argc) lecturas = argv[++i];
        else if (strcmp(a, "--ram") == 0) ram = 1;
        else if (strcmp(a, "--correr") == 0 && i + 1 < argc) instrucciones = strtol(argv[++i], NULL, 10);
        else if (strcmp(a, "--imagen") == 0 && i + 1 < argc) imagen = argv[++i];
        else if (a[0] != '-' && !carpeta) carpeta = a;
        else { fprintf(stderr, "opción que no entiendo: %s\n", a); return 2; }
    }

    if (imagen) {
        if (cps1_cargar_imagen(&placa, imagen, err, sizeof err)) { fprintf(stderr, "%s\n", err); return 1; }
        return usar(dir_volcado, lecturas, ram, instrucciones);
    }
    if (!carpeta) { fprintf(stderr, "uso: %scheck CARPETA [--set S | --todos] | --listar | --imagen ARCHIVO\n", cps1_juego.id); return 2; }

    int malos = 0;
    int n = todos ? cps1_juego.n : 1;
    for (int k = 0; k < n; k++) {
        const char *s = todos ? cps1_juego.sets[k].set : set;
        if (cps1_cargar_set(&placa, &cps1_juego, carpeta, s, err, sizeof err)) {
            fprintf(stderr, "%s\n", err);
            malos++;
            continue;
        }
        const Cps1Set *info = cps1_buscar_set(&cps1_juego, s);
        printf("%s: %d archivos correctos\n", s, cps1_archivos(info));
        if (info->sin_volcado)
            printf("%s: aviso: faltan %d ROM que MAME no tiene volcadas; el juego está incompleto\n", s, info->sin_volcado);
        if (!todos) malos += usar(dir_volcado, lecturas, ram, instrucciones);
    }
    cps1_liberar(&placa);
    return malos ? 1 : 0;
}
