/*
 * Comprobador de la placa CPS1: cada juego lo compila con su tabla de sets (sf2check, sf2cecheck...).
 *
 *   <juego>check --listar                              los sets que se pueden cargar
 *   <juego>check CARPETA [--set S]                     carga y comprueba un set
 *   <juego>check CARPETA --todos                       carga y comprueba todos
 *
 * Opciones tras cargar (con un set):
 *   --volcar DIR     escribe maincpu.bin (tal como lo lee el 68000), gfx.bin, audiocpu.bin y oki.bin; con la placa QSound, en vez de este,
 *                    qsound.bin, dsp.bin y codigo.bin (los códigos de instrucción que lee el Z80)
 *   --leer a,b,c     lee esas direcciones (hexadecimales) por el bus, como volcar_regiones.lua
 *   --ram            sondea qué direcciones se comportan como RAM, como volcar_regiones.lua
 *   --correr N       reinicia el 68000 y corre N instrucciones con el intérprete (sin IRQ)
 *   --perfil ARCHIVO escribe lo que contesta la E/S y dónde aparece cada botón, como mame/perfil_es.lua
 *   --imagen ARCHIVO en vez de una ROM, una imagen cruda del programa (no pide CARPETA)
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cps1_es.h"
#include "cps1_load.h"
#include "cps1_placa.h"
#include "cps1_qsound.h"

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

/* --- --perfil: lo mismo que mame/perfil_es.lua, en el mismo orden y con el mismo formato --- */

static void palabras(FILE *f, const char *nombre, u32 desde, int n)
{
    fprintf(f, "%s", nombre);
    for (int i = 0; i < n; i++) {
        const u32 a = desde + 2u * (u32)i;
        /* sin IN2, ese registro no se mira en MAME (perfil_es.lua dice por qué); el CPS Changer sí tiene el puerto, sin botones */
        const int sin_in2 = placa.placa->in2_forma == CPS1_IN2_NADA && !placa.placa->extra[0] && !placa.placa->changer && !placa.qs;
        if (sin_in2 && (a == 0x800176 || a == 0x8001F6)) fprintf(f, " ----");
        else fprintf(f, " %04x", m68k_rd16(&placa, a));
    }
    fputc('\n', f);
}

static void primos(u32 base, unsigned factor)
{
    static const u8 P[32] = { 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97,
                              101, 103, 107, 109, 113, 127, 131, 137 };
    for (int i = 0; i < 32; i++) m68k_wr16(&placa, base + 2u * (u32)i, (u16)(P[i] * factor));
}

static void cpsb(FILE *f, const char *nombre)
{
    char clave[24];
    snprintf(clave, sizeof clave, "cpsb140_%s", nombre);
    palabras(f, clave, 0x800140, 32);
    snprintf(clave, sizeof clave, "cpsb1c0_%s", nombre);
    palabras(f, clave, 0x8001C0, 32);
}

/* Pone o quita un botón por el nombre propio que usa el perfil */
static void boton(const char *nombre, int pulsado)
{
    static const struct { const char *nombre; u16 bit; } B[] = {
        { "der", CPS1_DER }, { "izq", CPS1_IZQ }, { "aba", CPS1_ABA }, { "arr", CPS1_ARR }, { "b1", CPS1_B1 },
        { "b2", CPS1_B2 }, { "b3", CPS1_B3 }, { "b4", CPS1_B4 }, { "b5", CPS1_B5 }, { "b6", CPS1_B6 }, { "start", CPS1_START },
    };
    if (strcmp(nombre, "servicio") == 0) { placa.servicio = (u8)pulsado; return; }
    if (strcmp(nombre, "prueba") == 0) { placa.prueba = (u8)pulsado; return; }
    int j = nombre[1] - '1';
    if (strcmp(nombre + 3, "moneda") == 0) { cps1_pulsar_monedas(&placa, (u8)(1u << j), pulsado); return; }
    for (size_t i = 0; i < sizeof B / sizeof B[0]; i++)
        if (strcmp(nombre + 3, B[i].nombre) == 0) cps1_pulsar(&placa, j, B[i].bit, pulsado);
}

/* Las palabras donde puede aparecer un botón y los registros que pueden cerrar las monedas 3 y 4: los 32 del CPS-B y el de la placa QSound */
static int n_botones(void) { return placa.qs ? 258 : 256; }
static u32 de_botones(int k) { return k < 256 ? 0x800000u + 2u * (u32)k : CPS1_QS_J3 + 2u * (u32)(k - 256); }
static int n_cierres(void) { return placa.qs ? 33 : 32; }
static u32 de_cierre(int r) { return r < 32 ? 0x800140u + 2u * (u32)r : CPS1_QS_MONEDAS; }

/* ¿Se ve la moneda j (desde 0) con ese valor en un registro y FFFF en los demás? */
static int moneda_extra(int j, int reg, unsigned valor)
{
    for (int r = 0; r < n_cierres(); r++) m68k_wr16(&placa, de_cierre(r), r == reg ? (u16)valor : 0xFFFFu);
    cps1_es_vblank(&placa);
    cps1_pulsar_monedas(&placa, (u8)(1u << j), 1);
    const int se_ve = !(m68k_rd16(&placa, 0x800000u + placa.placa->extra[j - 2]) & 0x40);
    cps1_pulsar_monedas(&placa, (u8)(1u << j), 0);
    return se_ve;
}

static int perfil(const char *ruta)
{
    FILE *f = fopen(ruta, "wb");
    if (!f) { fprintf(stderr, "no se pudo escribir %s\n", ruta); return 1; }
    cps1_encender(&placa);

    primos(0x800140, 1);
    cpsb(f, "a");
    primos(0x800140, 257);
    cpsb(f, "b");
    primos(0x8001C0, 3);
    cpsb(f, "c");
    palabras(f, "es0", 0x800000, 160);
    palabras(f, "es180", 0x800180, 32);
    if (placa.qs) {
        palabras(f, "esqs", CPS1_QS_J3, 2);
        palabras(f, "zrom", CPS1_QS_BASE, 8);
    }

    static const u32 PROT[] = { 0x180000, 0x180001, 0x1F7040, 0x1F7041, 0x201201, 0x281201 };
    fprintf(f, "prot");
    for (size_t i = 0; i < sizeof PROT / sizeof PROT[0]; i++)
        fprintf(f, " %06x=%02x", (unsigned)PROT[i], m68k_rd8(&placa, PROT[i]));
    fputc('\n', f);

    /* En orden alfabético, como el script de MAME. Los que el set no tiene no aparecen */
    static const char *const NORMAL[] = {
        "p1.aba", "p1.arr", "p1.b1", "p1.b2", "p1.b3", "p1.b4", "p1.b5", "p1.b6", "p1.der", "p1.izq", "p1.moneda", "p1.start",
        "p2.aba", "p2.arr", "p2.b1", "p2.b2", "p2.b3", "p2.b4", "p2.b5", "p2.b6", "p2.der", "p2.izq", "p2.moneda", "p2.start",
        "p3.aba", "p3.arr", "p3.b1", "p3.b2", "p3.b3", "p3.der", "p3.izq", "p3.moneda", "p3.start",
        "p4.aba", "p4.arr", "p4.b1", "p4.b2", "p4.b3", "p4.der", "p4.izq", "p4.moneda", "p4.start",
        "prueba", "servicio",
    };
    for (size_t i = 0; i < sizeof NORMAL / sizeof NORMAL[0]; i++) {
        const char *n = NORMAL[i];
        if (placa.placa->changer && n[0] != 'p') continue;
        if ((placa.placa->changer || placa.placa->sin_prueba) && n[1] == 'r') continue;     /* «prueba» */
        if ((n[1] == '3' && !placa.placa->extra[0]) || (n[1] == '4' && !placa.placa->extra[1])) continue;
        if ((n[1] == '3' || n[1] == '4') && strcmp(n + 3, "b3") == 0 && !placa.placa->extra_b3) continue;
        /* Sin IN2, el set tiene tres botones: los juegos como ffight no tienen B4 a B6 */
        if (!placa.placa->changer && placa.placa->in2_forma == CPS1_IN2_NADA && n[0] == 'p' && n[3] == 'b' && n[4] >= '4')
            continue;
        if (placa.placa->botones && n[0] == 'p' && n[3] == 'b' && n[4] > '0' + placa.placa->botones) continue;
        int es_moneda = strstr(n, "moneda") != NULL;
        for (int paso = es_moneda ? 0 : 1; paso < 2; paso++) {
            unsigned bloqueo = paso ? 0x0C00u : 0u;
            u16 reposo[258];
            m68k_wr16(&placa, 0x800030, (u16)bloqueo);
            cps1_es_vblank(&placa);                             /* como en MAME, el bloqueo cuenta desde el vblank */
            for (int k = 0; k < n_botones(); k++) reposo[k] = m68k_rd16(&placa, de_botones(k));
            boton(n, 1);
            fprintf(f, "boton %s %04x ", n, bloqueo);
            const char *sep = "";
            for (int k = 0; k < n_botones(); k++) {
                u16 ahora = m68k_rd16(&placa, de_botones(k));
                if (ahora != reposo[k]) {
                    fprintf(f, "%s%06x:%04x>%04x", sep, (unsigned)de_botones(k), reposo[k], ahora);
                    sep = " ";
                }
            }
            fputc('\n', f);
            boton(n, 0);
        }
    }
    /* qué registro cierra las monedas 3 y 4, y con qué bits */
    for (int j = 2; j < 4; j++) {
        if (!placa.placa->extra[j - 2]) continue;
        fprintf(f, "cierra p%d.moneda ", j + 1);
        const char *sep = "";
        for (int r = 0; r < n_cierres(); r++) {
            if (moneda_extra(j, r, 0)) continue;
            unsigned bits = 0;
            for (int b = 0; b < 16; b++) if (!moneda_extra(j, r, 0xFFFFu ^ (1u << b))) bits |= 1u << b;
            fprintf(f, "%s%06x:%04x", sep, (unsigned)de_cierre(r), bits);
            sep = " ";
        }
        fputc('\n', f);
    }
    fprintf(f, "fin\n");
    return fclose(f) != 0;
}

static int usar(const char *dir_volcado, const char *lecturas, int ram, long instrucciones)
{
    int malo = 0;
    if (dir_volcado) {
        malo |= volcar(dir_volcado, "maincpu.bin", placa.rom, sizeof placa.rom);
        if (placa.gfx) {
            malo |= volcar(dir_volcado, "gfx.bin", placa.gfx, placa.gfx_tam);
            malo |= volcar(dir_volcado, "audiocpu.bin", placa.zrom, sizeof placa.zrom);
            if (!placa.qs) malo |= volcar(dir_volcado, "oki.bin", placa.oki, sizeof placa.oki);
        }
        if (placa.qs) {
            malo |= volcar(dir_volcado, "qsound.bin", placa.qs->voces, placa.qs->voces_tam);
            malo |= volcar(dir_volcado, "dsp.bin", placa.qs->dsp, sizeof placa.qs->dsp);
            malo |= volcar(dir_volcado, "codigo.bin", placa.qs->codigo, sizeof placa.qs->codigo);
        }
    }
    if (lecturas) leer(lecturas);
    if (ram) sondear_ram();
    if (instrucciones > 0) correr(instrucciones);
    return malo;
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *set = cps1_juego.roms->id, *dir_volcado = NULL, *lecturas = NULL, *imagen = NULL;
    const char *ruta_perfil = NULL;
    long instrucciones = 0;
    int todos = 0, ram = 0;
    char err[1200];

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "--listar") == 0) {
            for (int k = 0; k < cps1_juego.roms->n; k++) puts(roms_nombre(cps1_juego.roms, k));
            return 0;
        }
        if (strcmp(a, "--todos") == 0) todos = 1;
        else if (strcmp(a, "--set") == 0 && i + 1 < argc) set = argv[++i];
        else if (strcmp(a, "--volcar") == 0 && i + 1 < argc) dir_volcado = argv[++i];
        else if (strcmp(a, "--leer") == 0 && i + 1 < argc) lecturas = argv[++i];
        else if (strcmp(a, "--ram") == 0) ram = 1;
        else if (strcmp(a, "--perfil") == 0 && i + 1 < argc) ruta_perfil = argv[++i];
        else if (strcmp(a, "--correr") == 0 && i + 1 < argc) instrucciones = strtol(argv[++i], NULL, 10);
        else if (strcmp(a, "--imagen") == 0 && i + 1 < argc) imagen = argv[++i];
        else if (a[0] != '-' && !carpeta) carpeta = a;
        else { fprintf(stderr, "opción que no entiendo: %s\n", a); return 2; }
    }

    if (imagen) {
        if (cps1_cargar_imagen(&placa, imagen, err, sizeof err)) { fprintf(stderr, "%s\n", err); return 1; }
        return usar(dir_volcado, lecturas, ram, instrucciones);
    }
    if (!carpeta) { fprintf(stderr, "uso: %scheck CARPETA [--set S | --todos] | --listar | --imagen ARCHIVO\n", cps1_juego.roms->id); return 2; }

    int malos = 0;
    int n = todos ? cps1_juego.roms->n : 1;
    for (int k = 0; k < n; k++) {
        const char *s = todos ? roms_nombre(cps1_juego.roms, k) : set;
        if (cps1_cargar_set(&placa, &cps1_juego, carpeta, s, err, sizeof err)) {
            fprintf(stderr, "%s\n", err);
            malos++;
            continue;
        }
        const ArcadeSet *info = arcade_set(cps1_juego.roms, s, NULL, 0);
        printf("%s: %d archivos correctos\n", s, roms_archivos(cps1_juego.roms, info));
        if (info->sin_volcado)
            printf("%s: aviso: faltan %d ROM que MAME no tiene volcadas; el juego está incompleto\n", s, info->sin_volcado);
        if (!todos) {
            malos += usar(dir_volcado, lecturas, ram, instrucciones);
            if (ruta_perfil) malos += perfil(ruta_perfil);
        }
    }
    cps1_liberar(&placa);
    return malos ? 1 : 0;
}
