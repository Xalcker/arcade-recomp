/*
 * El estado guardado (placas/comun/src/estado_placa.h) con una placa inventada: los tramos, los apartes, los interruptores, los
 * anillos y que un estado que no sirve no toca nada. Recibe una carpeta donde puede escribir.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crc32.h"
#include "estado.h"
#include "estado_placa.h"

static int fallos, hechas;
#define OK(c) do { hechas++; if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

#define MAGIA 0x45425250u

typedef struct {
    uint8_t rom[64];
    uint32_t ciclos;
    uint8_t ram[256];
    void *puntero;
    uint8_t interruptores;
    int16_t salida[8][2];
    uint64_t producidas, leidas;
} Prueba;
typedef struct { uint8_t zram[32]; uint32_t reloj; void *puntero; } Sonido;

static Prueba p;
static Sonido s;

static void describir(EstadoPlaca *e)
{
    memset(e, 0, sizeof *e);
    e->magia = MAGIA;
    e->version = 3;
    e->rom = p.rom;
    e->rom_tam = sizeof p.rom;
    estado_tramo(e, &p, sizeof p);
    estado_tramo(e, &s, sizeof s);
    ESTADO_APARTE(e, p.rom);
    ESTADO_APARTE(e, p.puntero);
    ESTADO_APARTE(e, s.puntero);                        /* uno del segundo tramo */
    estado_del_gabinete(e, &p.interruptores, sizeof p.interruptores);
    estado_anillo(e, p.salida, sizeof p.salida[0], 8, p.leidas, p.producidas);
}

static void llenar(int n)
{
    memset(&p, 0, sizeof p);
    memset(&s, 0, sizeof s);
    for (size_t i = 0; i < sizeof p.rom; i++) p.rom[i] = (uint8_t)(i * 3);
    for (size_t i = 0; i < sizeof p.ram; i++) p.ram[i] = (uint8_t)(i * n);
    for (int i = 0; i < 8; i++) p.salida[i][0] = p.salida[i][1] = (int16_t)(100 * n + i);
    p.ciclos = (uint32_t)n * 1000u;
    p.puntero = p.ram + n;
    p.interruptores = (uint8_t)n;
    p.producidas = 21;          /* sin leer, de la 18 a la 20: los lugares 2, 3 y 4 */
    p.leidas = 18;
    memset(s.zram, n, sizeof s.zram);
    s.reloj = (uint32_t)n;
    s.puntero = s.zram + n;
}

static size_t escribir(uint8_t *b, size_t cabe)
{
    EstadoPlaca e;
    describir(&e);
    return estado_placa_escribir(&e, b, cabe);
}

static int leer(const uint8_t *b, size_t n, char *err, size_t errn)
{
    EstadoPlaca e;
    describir(&e);
    return estado_placa_leer(&e, b, n, err, errn);
}

/* El bloque que lleva un estado, desempaquetado */
static void bloque(const uint8_t *b, size_t n, Prueba *q, Sonido *t)
{
    static uint8_t d[sizeof *q + sizeof *t];
    char err[200] = "";
    OK(estado_desempaquetar(d, sizeof d, b, n, MAGIA, 3, crc32_calcular(p.rom, sizeof p.rom), err, sizeof err) == 0);
    memcpy(q, d, sizeof *q);
    memcpy(t, d + sizeof *q, sizeof *t);
}

static void ida_y_vuelta(void)
{
    static uint8_t b[4096], b2[4096];
    static Prueba q;
    static Sonido t;
    char err[200] = "";
    EstadoPlaca e;

    llenar(5);
    describir(&e);
    const size_t cota = estado_placa_tam(&e);
    OK(cota == estado_cota(sizeof p + sizeof s) && cota <= sizeof b);
    OK(escribir(b, cota - 1) == 0);
    const size_t n = escribir(b, sizeof b);
    OK(n > 0 && n <= cota);

    bloque(b, n, &q, &t);
    OK(q.ciclos == 5000 && !memcmp(q.ram, p.ram, sizeof p.ram) && !memcmp(t.zram, s.zram, sizeof t.zram) && t.reloj == 5);
    OK(q.rom[1] == 0 && q.puntero == NULL && t.puntero == NULL);        /* los apartes van a cero */
    OK(q.interruptores == 5);                           /* los interruptores, como están */
    OK(q.salida[1][0] == 0 && q.salida[2][0] == 502 && q.salida[4][1] == 504 && q.salida[5][0] == 0 && q.salida[0][0] == 0);

    llenar(9);
    OK(leer(b, n, err, sizeof err) == 0);
    OK(p.ciclos == 5000 && p.ram[7] == 35 && s.zram[31] == 5 && s.reloj == 5);
    OK(p.rom[1] == 3 && p.puntero == p.ram + 9 && s.puntero == s.zram + 9 && p.interruptores == 9);     /* lo de esta placa */
    OK(p.salida[3][0] == 503 && p.salida[6][0] == 0);
    p.interruptores = 5;
    OK(escribir(b2, sizeof b2) == n && !memcmp(b, b2, n));                      /* guardar lo cargado da lo mismo */
}

static void anillos(void)
{
    static uint8_t b[4096];
    static Prueba q;
    static Sonido t;
    static const struct { uint64_t desde, hasta; int vivos; } CASOS[] = {
        { 0, 0, 0x00 }, { 18, 18, 0x00 }, { 20, 18, 0x00 }, { 16, 24, 0xFF }, { 3, 24, 0xFF }, { 6, 11, 0xC7 }, { 0, 3, 0x07 },
        { 8, 15, 0x7F }, { 9, 16, 0xFE },
    };
    for (int i = 0; i < (int)(sizeof CASOS / sizeof CASOS[0]); i++) {
        llenar(5);
        p.leidas = CASOS[i].desde;
        p.producidas = CASOS[i].hasta;
        bloque(b, escribir(b, sizeof b), &q, &t);
        int vivos = 0;
        for (int j = 0; j < 8; j++) vivos |= (q.salida[j][0] != 0) << j;
        OK(vivos == CASOS[i].vivos);
    }
    OK(estado_flujo_desde(48000, 55930, 48000) == 55930 - 64);
    OK(estado_flujo_desde(10, 48000, 48000) == 0 && estado_flujo_desde(10, 48000, 0) == 0);
}

static void rechazos(const char *carpeta)
{
    static uint8_t b[4096], malo[4096];
    static Prueba q;
    static Sonido t;
    char err[1000] = "", ruta[600], ruta2[600];
    EstadoPlaca e;

    llenar(5);
    const size_t n = escribir(b, sizeof b);
    llenar(9);
    q = p;
    t = s;
#define INTACTA() (!memcmp(&p, &q, sizeof p) && !memcmp(&s, &t, sizeof s))
    OK(leer(b, n - 1, err, sizeof err) == 1 && err[0] && INTACTA());
    OK(leer(b, 0, err, sizeof err) == 1 && INTACTA());
    memcpy(malo, b, n);
    malo[n / 2] ^= 1;
    OK(leer(malo, n, err, sizeof err) == 1 && INTACTA());
    p.rom[0] ^= 1;                                      /* otro programa: es de otro set */
    q = p;
    err[0] = 0;
    OK(leer(b, n, err, sizeof err) == 1 && err[0] && INTACTA());
    p.rom[0] ^= 1;
    q = p;
    describir(&e);
    e.version = 4;
    OK(estado_placa_leer(&e, b, n, err, sizeof err) == 1 && INTACTA());
    describir(&e);
    e.rom = NULL;                                       /* el CRC-32 que da la placa en vez del suyo */
    e.programa = crc32_calcular(p.rom, sizeof p.rom) ^ 1u;
    OK(estado_placa_leer(&e, b, n, err, sizeof err) == 1 && INTACTA());

    describir(&e);                                      /* un aparte o un anillo que no es de ningún tramo */
    ESTADO_APARTE(&e, ruta);
    OK(estado_placa_escribir(&e, malo, sizeof malo) == 0);
    OK(estado_placa_leer(&e, b, n, err, sizeof err) == 1 && INTACTA());
    describir(&e);
    estado_anillo(&e, ruta, 1, 8, 0, 1);
    OK(estado_placa_escribir(&e, malo, sizeof malo) == 0);

    snprintf(ruta, sizeof ruta, "%s/a.est", carpeta);
    snprintf(ruta2, sizeof ruta2, "%s/no_existe/a.est", carpeta);
    for (int que = 0; que < 3; que++) {                 /* más de lo que cabe en las tablas: no se pierde en silencio */
        describir(&e);
        const int caben = que == 0 ? ESTADO_TRAMOS - e.n_tramos : que == 1 ? ESTADO_APARTES - e.n_apartes
                                                                           : ESTADO_ANILLOS - e.n_anillos;
        for (int i = 0; i <= caben; i++) {
            OK(e.sobran == 0);
            if (que == 0) estado_tramo(&e, &t, 0);
            else if (que == 1) ESTADO_APARTE(&e, p.puntero);
            else estado_anillo(&e, p.salida, sizeof p.salida[0], 8, 0, 8);
        }
        err[0] = 0;
        OK(e.sobran == 1 && estado_placa_escribir(&e, malo, sizeof malo) == 0);
        OK(estado_placa_leer(&e, b, n, err, sizeof err) == 1 && strstr(err, "describe mal") && INTACTA());
        OK(estado_placa_guardar(&e, ruta, err, sizeof err) == 1 && strstr(err, "describe mal"));
    }

    /* Con archivos */
    describir(&e);
    OK(estado_placa_guardar(&e, ruta2, err, sizeof err) == 1 && strstr(err, "no se pudo crear"));
    OK(estado_placa_cargar(&e, ruta2, err, sizeof err) == 1 && strstr(err, "no se pudo abrir"));
    OK(estado_placa_guardar(&e, ruta, err, sizeof err) == 0);
    llenar(2);
    describir(&e);
    OK(estado_placa_cargar(&e, ruta, err, sizeof err) == 0 && p.ciclos == 9000);
    FILE *f = fopen(ruta, "ab");
    OK(f != NULL);
    if (f) { fputc(0, f); fclose(f); }
    q = p;
    t = s;
    OK(estado_placa_cargar(&e, ruta, err, sizeof err) == 1 && strstr(err, "a.est: ") && INTACTA());
}

/* Un formato propio, como el de Sunset Riders: el bloque tal cual, con el programa delante */
static size_t cota_propia(size_t n) { return n + 4; }

static size_t escribir_propio(uint8_t *dst, size_t cabe, uint32_t programa, const uint8_t *datos, size_t n)
{
    if (cabe < n + 4) return 0;
    memcpy(dst, &programa, 4);
    memcpy(dst + 4, datos, n);
    return n + 4;
}

static int leer_propio(uint8_t *datos, size_t n, const uint8_t *src, size_t tam, uint32_t programa, char *err, size_t errn)
{
    if (tam != n + 4 || memcmp(src, &programa, 4)) { snprintf(err, errn, "no es de los suyos"); return 1; }
    memcpy(datos, src + 4, n);
    return 0;
}

static void formato_propio(const char *carpeta)
{
    static const EstadoFormato F = { cota_propia, escribir_propio, leer_propio };
    static uint8_t b[4096];
    char err[1000] = "", ruta[600];
    EstadoPlaca e;
    llenar(5);
    describir(&e);
    e.formato = &F;
    OK(estado_placa_tam(&e) == sizeof p + sizeof s + 4);
    const size_t n = estado_placa_escribir(&e, b, sizeof b);
    OK(n == sizeof p + sizeof s + 4);
    llenar(9);
    describir(&e);
    e.formato = &F;
    OK(estado_placa_leer(&e, b, n, err, sizeof err) == 0 && p.ciclos == 5000 && p.interruptores == 9);
    OK(estado_placa_leer(&e, b, n - 1, err, sizeof err) == 1 && !strcmp(err, "no es de los suyos"));

    /* A un archivo que ya mide lo máximo también se le nota un byte de más */
    snprintf(ruta, sizeof ruta, "%s/propio.est", carpeta);
    OK(estado_placa_guardar(&e, ruta, err, sizeof err) == 0 && estado_placa_cargar(&e, ruta, err, sizeof err) == 0);
    FILE *f = fopen(ruta, "ab");
    OK(f != NULL);
    if (f) { fputc(0, f); fclose(f); }
    OK(estado_placa_cargar(&e, ruta, err, sizeof err) == 1 && strstr(err, "no es de los suyos"));
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    ida_y_vuelta();
    anillos();
    rechazos(argv[1]);
    formato_propio(argv[1]);
    printf("%d comprobaciones, %d fallos\n", hechas, fallos);
    return fallos != 0;
}
