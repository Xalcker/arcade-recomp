/*
 * El cargador común (placas/comun/src/roms.h) con un juego inventado: los modos de carga, dónde busca los archivos, qué dice
 * cuando algo no coincide y que un fallo no toca las regiones. Recibe una carpeta vacía donde puede escribir.
 */
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define crear_carpeta(d) _mkdir(d)
#else
#include <sys/stat.h>
#define crear_carpeta(d) mkdir(d, 0700)
#endif

#include "crc32.h"
#include "roms.h"
#include "sha1.h"

static int fallos, hechas;
#define OK(c) do { hechas++; if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

/* --- Modos de carga --- */

static void modos(void)
{
    static const uint8_t d[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    uint8_t r[80];
    RomTrozo a = { "x", 0, 8, 0, "", 0, ROM_LINEAL, 0, 0, 8, 1 };

    memset(r, 0, 80);
    OK(!roms_colocar(r, 80, &a, d) && r[0] == 0 && r[1] == 1 && r[8] == 8 && r[9] == 0);
    OK(roms_colocar(r, 8, &a, d) == 1);         /* el último byte es el 8: en 8 bytes no cabe */
    OK(roms_colocar(r, 9, &a, d) == 0);

    a.modo = ROM_INTERCAMBIO; a.desp = 0;
    memset(r, 0, 80);
    OK(!roms_colocar(r, 80, &a, d) && r[0] == 2 && r[1] == 1 && r[6] == 8 && r[7] == 7);
    OK(roms_colocar(r, 7, &a, d) == 1);
    OK(roms_colocar(r, 8, &a, d) == 0);

    a.modo = ROM_BYTE; a.desp = 1;
    memset(r, 0, 80);
    OK(!roms_colocar(r, 80, &a, d) && r[0] == 0 && r[1] == 1 && r[2] == 0 && r[3] == 2 && r[15] == 8);
    OK(roms_colocar(r, 15, &a, d) == 1);
    OK(roms_colocar(r, 16, &a, d) == 0);

    a.modo = ROM_PALABRA32; a.desp = 2;
    memset(r, 0, 80);
    OK(!roms_colocar(r, 80, &a, d) && r[0] == 0 && r[2] == 1 && r[3] == 2 && r[4] == 0 && r[6] == 3 && r[7] == 4 && r[14] == 7 &&
       r[15] == 8);
    OK(roms_colocar(r, 15, &a, d) == 1);
    OK(roms_colocar(r, 16, &a, d) == 0);

    a.modo = ROM_PALABRA64; a.desp = 2;
    memset(r, 0, 80);
    OK(!roms_colocar(r, 80, &a, d) && r[2] == 1 && r[3] == 2 && r[4] == 0 && r[10] == 3 && r[11] == 4 && r[26] == 7 && r[27] == 8);
    OK(roms_colocar(r, 27, &a, d) == 1);        /* el último byte es el 27: en 27 bytes no cabe */
    OK(roms_colocar(r, 28, &a, d) == 0);

    a.modo = ROM_BYTE64; a.desp = 7;
    memset(r, 0, 80);
    OK(!roms_colocar(r, 80, &a, d) && r[7] == 1 && r[15] == 2 && r[63] == 8 && r[8] == 0);
    OK(roms_colocar(r, 63, &a, d) == 1);

    a.modo = ROM_PARES64; a.desp = 1;
    memset(r, 0, 80);
    OK(!roms_colocar(r, 80, &a, d) && r[1] == 1 && r[2] == 0 && r[3] == 2 && r[9] == 3 && r[11] == 4 && r[25] == 7 && r[27] == 8);
    OK(roms_colocar(r, 27, &a, d) == 1);

    a.modo = ROM_MODOS;                         /* no existe */
    OK(roms_colocar(r, 80, &a, d) == 1);

    /* Un trozo del archivo: del byte 2, cuatro bytes */
    a.modo = ROM_LINEAL; a.desp = 0; a.desde = 2; a.largo = 4;
    memset(r, 0, 80);
    OK(!roms_colocar(r, 80, &a, d) && r[0] == 3 && r[3] == 6 && r[4] == 0);
    a.largo = 8;                                /* se sale del archivo */
    OK(roms_colocar(r, 80, &a, d) == 1);
    a.desde = 10; a.largo = 2;
    OK(roms_colocar(r, 80, &a, d) == 1);
    a.desde = 0; a.largo = 3;                   /* los trozos van de dos en dos */
    OK(roms_colocar(r, 80, &a, d) == 1);

    /* Bits 0 y 7 cambiados */
    static const uint8_t b[4] = { 0x01, 0x80, 0x7E, 0x93 };
    RomTrozo bt = { "b", 0, 4, 0, "", 0, ROM_LINEAL, 1, 0, 4, 0 };
    memset(r, 0, 80);
    OK(!roms_colocar(r, 80, &bt, b) && r[0] == 0x80 && r[1] == 0x01 && r[2] == 0x7E && r[3] == 0x93);
    static const uint8_t b2[2] = { 0x13, 0x80 };
    bt.tam = bt.largo = 2;
    OK(!roms_colocar(r, 80, &bt, b2) && r[0] == 0x92 && r[1] == 0x01);
}

/* --- Un juego de dos sets --- */

enum { PROG, GFX, NV, REGIONES };
#define TAM 16
static uint8_t bytes_a[TAM], bytes_b[TAM], bytes_c[TAM];
static char sha_a[41], sha_b[41], sha_c[41], err[1600];
static uint8_t prog[2 * TAM], gfx[64], nv[TAM];

static void escribir(const char *dir, const char *nombre, const uint8_t *d, size_t n)
{
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/%s", dir, nombre);
    FILE *f = fopen(ruta, "wb");
    OK(f != NULL);
    if (!f) return;
    OK(fwrite(d, 1, n, f) == n);
    fclose(f);
}

static void borrar(const char *dir, const char *nombre)
{
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/%s", dir, nombre);
    OK(remove(ruta) == 0);
}

static void llenar(int v)
{
    memset(prog, v, sizeof prog);
    memset(gfx, v, sizeof gfx);
    memset(nv, v, sizeof nv);
}

static int todo_es(const uint8_t *d, size_t n, int v)
{
    for (size_t i = 0; i < n; i++)
        if (d[i] != v) return 0;
    return 1;
}

static void cargador(const char *dir)
{
    for (int i = 0; i < TAM; i++) { bytes_a[i] = (uint8_t)(i + 1); bytes_b[i] = (uint8_t)(0x80 + i); bytes_c[i] = (uint8_t)(3 * i); }
    sha1_hex(bytes_a, TAM, sha_a);
    sha1_hex(bytes_b, TAM, sha_b);
    sha1_hex(bytes_c, TAM, sha_c);
    uint32_t crc_a = crc32_calcular(bytes_a, TAM), crc_b = crc32_calcular(bytes_b, TAM), crc_c = crc32_calcular(bytes_c, TAM);

    /* La EEPROM es de los dos sets. El clon reparte su programa en dos mitades cruzadas, y sobre los gráficos pone un trozo que
     * tapa a otro */
    const RomTrozo comunes[] = { { "e.nv", 0, TAM, crc_c, sha_c, NV, ROM_LINEAL, 0, 0, TAM, 0 } };
    const RomTrozo t_padre[] = {
        { "p.bin", 0, TAM, crc_a, sha_a, PROG, ROM_LINEAL, 0, 0, TAM, 0 },
        { "g.bin", 0, TAM, crc_b, sha_b, GFX, ROM_LINEAL, 0, 0, TAM, 0 },
    };
    const RomTrozo t_clon[] = {
        { "otro.bin", "p.bin", TAM, crc_a, sha_a, PROG, ROM_LINEAL, 0, 0, TAM / 2, TAM / 2 },
        { "otro.bin", "p.bin", TAM, crc_a, sha_a, PROG, ROM_LINEAL, 0, TAM / 2, TAM / 2, 0 },
        { "g.bin", 0, TAM, crc_b, sha_b, GFX, ROM_LINEAL, 0, 0, TAM, 0 },
        { "otro.bin", "p.bin", TAM, crc_a, sha_a, GFX, ROM_LINEAL, 0, 0, 2, 4 },
    };
    static const ArcadeMaquina maquina = { .ancho = 8, .alto = 8, .audio_hz = 48000 };
    const ArcadeSet sets[] = {
        GAME("1990", padre, NULL,    maquina, 2, 3, 0, "Nadie", "Un juego (World)", 0),
        GAME("1991", clon,  "padre", maquina, 4, 6, 5, "Otro",  "Un juego (Japan)", 1),
    };
    const ArcadeSets juego = { "padre", sets, ROM_N(sets), comunes, ROM_N(comunes), NULL, 0, NULL, 0 };
    RomRegion r[REGIONES] = { { prog, sizeof prog }, { gfx, sizeof gfx }, { nv, sizeof nv } };

    /* La fila de la tabla: cada columna en su campo, y las ROM de t_<set> */
    const ArcadeSet *s = arcade_set(&juego, "clon", NULL, 0);
    OK(s == &sets[1] && !strcmp(s->anio, "1991") && !strcmp(s->padre, "padre") && s->maquina == &maquina && s->jugadores == 4);
    OK(s->botones == 6 && s->opciones == 5 && !strcmp(s->fabricante, "Otro") && !strcmp(s->titulo, "Un juego (Japan)"));
    OK(s->sin_volcado == 1 && s->trozos == t_clon && s->n == 4 && !sets[0].padre && sets[0].n == 2);
    OK(arcade_set(&juego, "nada", err, sizeof err) == NULL && strstr(err, "set desconocido: nada") && strstr(err, "no es un set de padre"));

    OK(roms_archivos(&juego, &sets[0]) == 3 && roms_archivos(&juego, &sets[1]) == 3);
    OK(strcmp(roms_nombre(&juego, 0), "padre") == 0 && strcmp(roms_nombre(&juego, 1), "clon") == 0);
    OK(roms_nombre(&juego, -1) == NULL && roms_nombre(&juego, 2) == NULL);
    OK(roms_fin(&juego, &sets[1], PROG) == TAM && roms_fin(&juego, &sets[1], NV) == TAM && roms_fin(&juego, &sets[1], 7) == 0);

    char del_clon[1024];
    snprintf(del_clon, sizeof del_clon, "%s/clon", dir);
    OK(crear_carpeta(del_clon) == 0);

    /* Falta un archivo: dice cuál y no toca nada, tampoco las regiones de los que sí estaban */
    escribir(dir, "e.nv", bytes_c, TAM);
    escribir(dir, "p.bin", bytes_a, TAM);
    llenar(0x55);
    OK(roms_cargar(&juego, dir, "padre", r, REGIONES, err, sizeof err) == 1 && strstr(err, "no se pudo abrir") && strstr(err, "g.bin"));
    OK(todo_es(prog, sizeof prog, 0x55) && todo_es(gfx, sizeof gfx, 0x55) && todo_es(nv, sizeof nv, 0x55));

    /* g.bin del padre solo está en la carpeta del clon (archivo compartido entre sets). Lo que los archivos no llenan, en 0 */
    escribir(del_clon, "g.bin", bytes_b, TAM);
    OK(roms_cargar(&juego, dir, "padre", r, REGIONES, err, sizeof err) == 0);
    OK(memcmp(prog, bytes_a, TAM) == 0 && todo_es(prog + TAM, TAM, 0));
    OK(memcmp(gfx, bytes_b, TAM) == 0 && todo_es(gfx + TAM, sizeof gfx - TAM, 0) && memcmp(nv, bytes_c, TAM) == 0);

    /* El clon encuentra su programa con el nombre del padre («merge») */
    llenar(0x55);
    OK(roms_cargar(&juego, dir, "clon", r, REGIONES, err, sizeof err) == 0);
    OK(memcmp(prog, bytes_a + TAM / 2, TAM / 2) == 0 && memcmp(prog + TAM / 2, bytes_a, TAM / 2) == 0);
    OK(gfx[3] == bytes_b[3] && gfx[4] == bytes_a[0] && gfx[5] == bytes_a[1] && gfx[6] == bytes_b[6]);

    /* Un archivo con el mismo nombre y otro contenido se salta si el bueno está en otra carpeta */
    escribir(dir, "g.bin", bytes_a, TAM);
    OK(roms_cargar(&juego, dir, "padre", r, REGIONES, err, sizeof err) == 0 && memcmp(gfx, bytes_b, TAM) == 0);

    /* Si solo está el malo, se dice por qué no vale */
    borrar(del_clon, "g.bin");
    char espera[64];
    snprintf(espera, sizeof espera, "g.bin: CRC-32 %08lx, se esperaba %08lx", (unsigned long)crc_a, (unsigned long)crc_b);
    llenar(0x55);
    OK(roms_cargar(&juego, dir, "padre", r, REGIONES, err, sizeof err) == 1 && strstr(err, espera) == err);
    OK(todo_es(prog, sizeof prog, 0x55));
    static uint8_t largo[TAM + 5];
    memcpy(largo, bytes_b, TAM);
    escribir(dir, "g.bin", largo, TAM + 5);
    OK(roms_cargar(&juego, dir, "padre", r, REGIONES, err, sizeof err) == 1 && strstr(err, "g.bin: tamaño 21, se esperaba 16") == err);
    escribir(dir, "g.bin", largo, TAM - 1);
    OK(roms_cargar(&juego, dir, "padre", r, REGIONES, err, sizeof err) == 1 && strstr(err, "g.bin: tamaño 15, se esperaba 16") == err);

    /* Una región que no se pide (tamaño 0) no hace falta: sus archivos no se buscan. Con datos NULL se comprueban sin guardar */
    RomRegion solo[REGIONES] = { { prog, sizeof prog }, { NULL, 0 }, { NULL, 0 } };
    OK(roms_cargar(&juego, dir, "padre", solo, REGIONES, err, sizeof err) == 0 && memcmp(prog, bytes_a, TAM) == 0);
    solo[GFX].tam = sizeof gfx;
    llenar(0x55);
    OK(roms_cargar(&juego, dir, "padre", solo, REGIONES, err, sizeof err) == 1 && strstr(err, "g.bin") == err);
    OK(todo_es(prog, sizeof prog, 0x55));
    escribir(dir, "g.bin", bytes_b, TAM);
    OK(roms_cargar(&juego, dir, "padre", solo, REGIONES, err, sizeof err) == 0 && todo_es(gfx, sizeof gfx, 0x55));

    /* Una tabla mal formada: un trozo que no cabe, o una región que la placa no tiene */
    RomRegion chica[REGIONES] = { { prog, TAM - 1 }, { gfx, sizeof gfx }, { nv, sizeof nv } };
    llenar(0x55);
    OK(roms_cargar(&juego, dir, "padre", chica, REGIONES, err, sizeof err) == 1 && strstr(err, "no cabe") && todo_es(prog, TAM, 0x55));
    OK(roms_cargar(&juego, dir, "padre", r, NV, err, sizeof err) == 1 && strstr(err, "no cabe"));
    OK(roms_cargar(&juego, dir, "nada", r, REGIONES, err, sizeof err) == 1 && strstr(err, "set desconocido: nada"));

    /* Con el CRC-32 bueno y otro SHA-1 tampoco vale. Y dos filas pueden pedir el mismo nombre con distinto contenido */
    const RomTrozo t_otro_sha[] = { { "p.bin", 0, TAM, crc_a, sha_b, PROG, ROM_LINEAL, 0, 0, TAM, 0 } };
    const RomTrozo t_mismo[] = {
        { "g.bin", 0, TAM, crc_b, sha_b, PROG, ROM_LINEAL, 0, 0, TAM, 0 },
        { "g.bin", 0, TAM, crc_a, sha_a, GFX, ROM_LINEAL, 0, 0, TAM, 0 },
    };
    const ArcadeSet raros[] = {
        GAME("1990", otro_sha, NULL,       maquina, 1, 1, 0, "Nadie", "Otro SHA-1", 0),
        GAME("1990", mismo,    "otro_sha", maquina, 1, 1, 0, "Nadie", "El mismo nombre", 0),
    };
    const ArcadeSets juego2 = { "otro_sha", raros, ROM_N(raros), NULL, 0, NULL, 0, NULL, 0 };
    char del_otro[1024];
    snprintf(del_otro, sizeof del_otro, "%s/mismo", dir);
    OK(crear_carpeta(del_otro) == 0);
    OK(roms_cargar(&juego2, dir, "otro_sha", r, REGIONES, err, sizeof err) == 1 && strstr(err, "p.bin: SHA-1 ") == err);
    escribir(del_otro, "g.bin", bytes_a, TAM);
    OK(roms_archivos(&juego2, &raros[1]) == 2);
    OK(roms_cargar(&juego2, dir, "mismo", r, REGIONES, err, sizeof err) == 0 && !memcmp(prog, bytes_b, TAM) && !memcmp(gfx, bytes_a, TAM));

    /* El que tiene el mismo contenido que uno de otro set vale también con el nombre que lleva allí, que el padre no conoce */
    const RomTrozo t_uno[] = { { "uno.bin", 0, TAM, crc_c, sha_c, PROG, ROM_LINEAL, 0, 0, TAM, 0 } };
    const RomTrozo t_dos[] = { { "dos.bin", 0, TAM, crc_c, sha_c, PROG, ROM_LINEAL, 0, 0, TAM, 0 } };
    const RomTrozo t_tres[] = { { "tres.bin", 0, TAM, crc_b, sha_b, PROG, ROM_LINEAL, 0, 0, TAM, 0 } };
    const ArcadeSet iguales[] = {
        GAME("1990", uno,  NULL,  maquina, 1, 1, 0, "Nadie", "Uno", 0),
        GAME("1990", dos,  "uno", maquina, 1, 1, 0, "Nadie", "Dos", 0),
        GAME("1990", tres, "uno", maquina, 1, 1, 0, "Nadie", "Tres", 0),
    };
    const ArcadeSets juego3 = { "uno", iguales, ROM_N(iguales), NULL, 0, NULL, 0, NULL, 0 };
    char del_dos[1024];
    snprintf(del_dos, sizeof del_dos, "%s/dos", dir);
    OK(crear_carpeta(del_dos) == 0);
    escribir(dir, "tres.bin", bytes_c, TAM);        /* su contenido es otro: no se prueba con ese nombre */
    OK(roms_cargar(&juego3, dir, "uno", r, REGIONES, err, sizeof err) == 1 && strstr(err, "no se pudo abrir") && strstr(err, "uno.bin"));
    escribir(del_dos, "dos.bin", bytes_c, TAM);
    OK(roms_cargar(&juego3, dir, "uno", r, REGIONES, err, sizeof err) == 0 && !memcmp(prog, bytes_c, TAM));

    /* Una imagen cruda del programa */
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/imagen.bin", dir);
    escribir(dir, "imagen.bin", bytes_a, 8);
    OK(roms_imagen(ruta, 12, r, REGIONES, err, sizeof err) == 0);
    OK(memcmp(prog, bytes_a, 8) == 0 && todo_es(prog + 8, sizeof prog - 8, 0) && todo_es(gfx, sizeof gfx, 0) && todo_es(nv, sizeof nv, 0));
    escribir(dir, "imagen.bin", bytes_a, 13);
    llenar(0x55);
    OK(roms_imagen(ruta, 12, r, REGIONES, err, sizeof err) == 1 && strstr(err, "de 8 a 12 bytes, no 13") && todo_es(prog, sizeof prog, 0x55));
    escribir(dir, "imagen.bin", bytes_a, 7);
    OK(roms_imagen(ruta, 12, r, REGIONES, err, sizeof err) == 1 && strstr(err, "de 8 a 12 bytes, no 7"));
    borrar(dir, "imagen.bin");
    OK(roms_imagen(ruta, 12, r, REGIONES, err, sizeof err) == 1 && strstr(err, "no se pudo abrir"));
}

/* --- Los sets en .zip --- */

static uint8_t *le(uint8_t *p, uint32_t v, int n)
{
    for (int i = 0; i < n; i++) *p++ = (uint8_t)(v >> (8 * i));
    return p;
}

/* Un zip sin comprimir con esos archivos de TAM bytes. Todos se llaman «x»: el nombre no se mira. Lo demás lo prueba nucleos/zip */
static void escribir_zip(const char *dir, const char *nombre, int n, const uint8_t *const *datos)
{
    static uint8_t zip[1024], indice[512];
    uint8_t *p = zip, *q = indice;
    for (int i = 0; i < n; i++) {
        const uint32_t crc = crc32_calcular(datos[i], TAM), desde = (uint32_t)(p - zip);
        p = le(le(le(le(le(p, 0x04034B50u, 4), 10, 2), 0, 8), crc, 4), TAM, 4);
        p = le(le(le(p, TAM, 4), 1, 4), 'x', 1);
        memcpy(p, datos[i], TAM);
        p += TAM;
        q = le(le(le(le(le(q, 0x02014B50u, 4), 10, 4), 0, 8), crc, 4), TAM, 4);
        q = le(le(le(le(q, TAM, 4), 1, 2), 0, 12), desde, 4);
        q = le(q, 'x', 1);
    }
    const uint32_t desde = (uint32_t)(p - zip), largo = (uint32_t)(q - indice);
    memcpy(p, indice, largo);
    p = le(le(le(le(p + largo, 0x06054B50u, 4), 0, 4), (uint32_t)n, 2), (uint32_t)n, 2);
    p = le(le(le(p, largo, 4), desde, 4), 0, 2);
    escribir(dir, nombre, zip, (size_t)(p - zip));
}

#define ZIP(dir, nombre, ...) \
    escribir_zip(dir, nombre, (int)(sizeof (const uint8_t *[]){ __VA_ARGS__ } / sizeof (uint8_t *)), (const uint8_t *[]){ __VA_ARGS__ })

static void comprimidos(const char *raiz)
{
    const uint32_t crc_a = crc32_calcular(bytes_a, TAM), crc_b = crc32_calcular(bytes_b, TAM), crc_c = crc32_calcular(bytes_c, TAM);
    /* El clon cambia el programa y comparte los gráficos con el padre; el otro clon lleva el programa del primero */
    const RomTrozo t_padre[] = {
        { "p.bin", 0, TAM, crc_a, sha_a, PROG, ROM_LINEAL, 0, 0, TAM, 0 },
        { "g.bin", 0, TAM, crc_b, sha_b, GFX, ROM_LINEAL, 0, 0, TAM, 0 },
    };
    const RomTrozo t_clon[] = {
        { "pc.bin", 0, TAM, crc_c, sha_c, PROG, ROM_LINEAL, 0, 0, TAM, 0 },
        { "g.bin", "g.bin", TAM, crc_b, sha_b, GFX, ROM_LINEAL, 0, 0, TAM, 0 },
    };
    const RomTrozo t_otro[] = { { "po.bin", 0, TAM, crc_c, sha_c, PROG, ROM_LINEAL, 0, 0, TAM, 0 } };
    static const ArcadeMaquina maquina = { .ancho = 8, .alto = 8, .audio_hz = 48000 };
    const ArcadeSet sets[] = {
        GAME("1990", padre, NULL,    maquina, 1, 1, 0, "Nadie", "Un juego", 0),
        GAME("1990", clon,  "padre", maquina, 1, 1, 0, "Nadie", "Un clon", 0),
        GAME("1990", otro,  "padre", maquina, 1, 1, 0, "Nadie", "Otro clon", 0),
    };
    const ArcadeSets juego = { "padre", sets, ROM_N(sets), NULL, 0, NULL, 0, NULL, 0 };
    const RomRegion r[REGIONES] = { { prog, sizeof prog }, { gfx, sizeof gfx }, { nv, sizeof nv } };
#define CARGA(set) (llenar(0x55), roms_cargar(&juego, dir, set, r, REGIONES, err, sizeof err) == 0)
#define PADRE_BIEN (CARGA("padre") && !memcmp(prog, bytes_a, TAM) && !memcmp(gfx, bytes_b, TAM))
#define CLON_BIEN (CARGA("clon") && !memcmp(prog, bytes_c, TAM) && !memcmp(gfx, bytes_b, TAM))
#define CARPETA(nombre) do { snprintf(dir, sizeof dir, "%s/%s", raiz, nombre); OK(crear_carpeta(dir) == 0); } while (0)
    char dir[900];

    CARPETA("merged");                          /* el del padre trae los clones */
    ZIP(dir, "padre.zip", bytes_c, bytes_a, bytes_b);
    OK(PADRE_BIEN && CLON_BIEN && CARGA("otro"));

    CARPETA("split");                           /* cada uno, lo suyo */
    ZIP(dir, "clon.zip", bytes_c);
    OK(!CARGA("clon") && strstr(err, "g.bin (CRC-32 ") == err && strstr(err, "no está en"));
    OK(todo_es(prog, sizeof prog, 0x55));
    OK(!CARGA("padre") && CARGA("otro"));       /* lo tiene el zip de otro clon */
    ZIP(dir, "padre.zip", bytes_a, bytes_b);
    OK(PADRE_BIEN && CLON_BIEN);

    CARPETA("non-merged");                      /* cada uno, todo: el del padre no hace falta */
    ZIP(dir, "clon.zip", bytes_c, bytes_b);
    OK(CLON_BIEN && !CARGA("padre"));
    ZIP(dir, "padre.zip", bytes_a, bytes_b);
    OK(PADRE_BIEN);

    /* Un zip que no vale se dice, y no estorba si lo que falta está en otro lado */
    CARPETA("mezcla");
    escribir(dir, "clon.zip", bytes_a, TAM);
    OK(!CARGA("clon") && strstr(err, "pc.bin: no está, y ") == err && strstr(err, "/clon.zip no es un zip"));
    ZIP(dir, "padre.zip", bytes_a, bytes_b, bytes_c);
    OK(CLON_BIEN);
    /* Suelto y dañado, con el bueno en el zip; y suelto y bueno, sin él */
    escribir(dir, "p.bin", bytes_b, TAM);
    OK(PADRE_BIEN);
    ZIP(dir, "padre.zip", bytes_b);
    OK(!CARGA("padre") && strstr(err, "p.bin: CRC-32 ") == err);
    escribir(dir, "p.bin", bytes_a, TAM);
    OK(PADRE_BIEN);

    /* El CRC-32 del índice no basta: el SHA-1 se comprueba igual */
    const RomTrozo t_sha[] = { { "p.bin", 0, TAM, crc_c, sha_b, PROG, ROM_LINEAL, 0, 0, TAM, 0 } };
    const ArcadeSet raro[] = { GAME("1990", sha, NULL, maquina, 1, 1, 0, "Nadie", "Otro SHA-1", 0) };
    const ArcadeSets juego2 = { "sha", raro, 1, NULL, 0, NULL, 0, NULL, 0 };
    CARPETA("otro_sha");
    ZIP(dir, "sha.zip", bytes_c);
    OK(roms_cargar(&juego2, dir, "sha", r, REGIONES, err, sizeof err) == 1 && strstr(err, "p.bin: SHA-1 ") == err);

    /* La ROM de un dispositivo no va en el set: está en su .zip o en su carpeta, con los sets o junto a la carpeta del juego */
    const RomTrozo t_chip[] = {
        { "p.bin", 0, TAM, crc_a, sha_a, PROG, ROM_LINEAL, 0, 0, TAM, 0 },
        { "chip/d.bin", 0, TAM, crc_b, sha_b, GFX, ROM_LINEAL, 0, 0, TAM, 0 },
    };
    const ArcadeSet con_chip[] = { GAME("1990", chip, NULL, maquina, 1, 1, 0, "Nadie", "Con un chip con ROM", 0) };
    const ArcadeSets juego3 = { "chip", con_chip, 1, NULL, 0, NULL, 0, NULL, 0 };
#define CHIP_BIEN (llenar(0x55), roms_cargar(&juego3, dir, "chip", r, REGIONES, err, sizeof err) == 0 && !memcmp(gfx, bytes_b, TAM))
    char sets_de_mame[900];
    CARPETA("con_dispositivo");
    snprintf(sets_de_mame, sizeof sets_de_mame, "%s", dir);
    CARPETA("con_dispositivo/juego");
    escribir(dir, "p.bin", bytes_a, TAM);
    OK(!CHIP_BIEN);
    escribir(dir, "d.bin", bytes_b, TAM);               /* a secas, con las del set */
    OK(CHIP_BIEN);
    escribir(dir, "d.bin", bytes_c, TAM);
    OK(!CHIP_BIEN);
    ZIP(sets_de_mame, "chip.zip", bytes_b);             /* junto a la carpeta */
    OK(CHIP_BIEN);
    escribir(sets_de_mame, "chip.zip", bytes_a, TAM);
    OK(!CHIP_BIEN);
    ZIP(dir, "chip.zip", bytes_b);                      /* con los sets */
    OK(CHIP_BIEN);
    ZIP(dir, "chip.zip", bytes_c);
    OK(!CHIP_BIEN);
    CARPETA("con_dispositivo/chip");                    /* suelta, junto a la carpeta */
    escribir(dir, "d.bin", bytes_b, TAM);
    snprintf(dir, sizeof dir, "%s/juego", sets_de_mame);
    OK(CHIP_BIEN);
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "uso: test_roms CARPETA_VACIA\n"); return 2; }
    modos();
    cargador(argv[1]);
    comprimidos(argv[1]);
    printf("test_roms: %d comprobaciones, %d fallos\n", hechas, fallos);
    return fallos != 0;
}
