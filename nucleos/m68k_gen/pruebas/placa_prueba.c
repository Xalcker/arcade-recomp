/*
 * Una placa de mentira para probar el generador sin ninguna placa de verdad (test_m68k_gen.py): RAM en 0xFF0000 y en
 * 0x900000, el programa siempre es una imagen cruda y las rutinas en RAM son las de programa.py, más dos que el generador
 * tiene que descartar (una en el mismo sitio que otra y una dentro del programa). Con --set bios hay además otra ROM en
 * 0xC00000.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "m68k_gen.h"
#include "placa.h"              /* la de nucleos/m68k/pruebas */

static uint8_t imagen_[0x100000];

/* El generador usa el decodificador de m68k.c, que viene con el intérprete: su bus no se llama nunca aquí */
uint16_t m68k_fetch(struct M68K_HOST *g, uint32_t a) { (void)g; (void)a; return 0; }
uint8_t  m68k_rd8(struct M68K_HOST *g, uint32_t a) { (void)g; (void)a; return 0; }
uint16_t m68k_rd16(struct M68K_HOST *g, uint32_t a) { (void)g; (void)a; return 0; }
void     m68k_wr8(struct M68K_HOST *g, uint32_t a, uint8_t v) { (void)g; (void)a; (void)v; }
void     m68k_wr16(struct M68K_HOST *g, uint32_t a, uint16_t v) { (void)g; (void)a; (void)v; }
uint16_t m68k_peek16(struct M68K_HOST *g, uint32_t a) { (void)g; (void)a; return 0; }
void     m68k_reset_line(struct M68K_HOST *g) { (void)g; }
void     m68k_int_ack(struct M68K_HOST *g, int nivel) { (void)g; (void)nivel; }

/* Del mapa, el generador solo mira las direcciones y si es ROM */
static const BusRango RANGOS[] = {
    { 0x000000, 0x0FFFFF, BUS_TIPO_ROM, 0, 0, NULL, NULL },
    { 0x900000, 0x92FFFF, BUS_TIPO_RAM, 0, 0, NULL, NULL },
    { 0xC00000, 0xC000FF, BUS_TIPO_ROM, 0, 0, NULL, NULL },
    { 0xFF0000, 0xFFFFFF, BUS_TIPO_RAM, 0, 0, NULL, NULL },
};
static const BusMapa MAPA = { .rangos = RANGOS, .n = BUS_FILAS(RANGOS) };

/* La otra ROM: la tabla de vectores (pila y arranque), el arranque, que salta al programa, y una rutina que llama a otra del
 * programa a la que nadie más llega */
static const uint8_t BIOS[0x100] = {
    [0x00] = 0x00, 0xFF, 0xF0, 0x00, 0x00, 0xC0, 0x00, 0x40,
    [0x40] = 0x4E, 0xF9, 0x00, 0x00, 0x04, 0x00,            /* jmp $400 */
    [0x60] = 0x4E, 0xB9, 0x00, 0x00, 0x12, 0x00, 0x4E, 0x75, /* jsr $1200 / rts */
};
static int con_bios;

static int tramos(M68kGenTramo *t)
{
    if (!con_bios) return 0;
    t[0] = (M68kGenTramo){ .destino = 0xC00000, .largo = sizeof BIOS, .bytes = BIOS, .vectores = 8 };
    return 1;
}

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn)
{
    (void)carpeta;
    con_bios = !strcmp(set, "bios");
    FILE *f = imagen ? fopen(imagen, "rb") : NULL;
    if (!f) { snprintf(err, errn, "esta placa solo lee una imagen (--imagen)"); return 1; }
    *tam = fread(imagen_, 1, sizeof imagen_, f);
    fclose(f);
    *rom = imagen_;
    return 0;
}

static int copias(const uint8_t *rom, size_t tam, M68kGenCopia *c)
{
    if (tam < 0x1050) return 0;
    memset(c, 0, 4 * sizeof *c);
    c[0].destino = 0x910900;
    c[0].largo = 16;
    for (int i = 0; i < 16; i++) c[0].bytes[i] = (uint8_t)(rom[0x1000 + i] + 3);
    c[1].destino = 0x918900;
    c[1].largo = 16;
    for (int i = 0; i < 16; i += 2) {
        unsigned v = (unsigned)(rom[0x1040 + i] << 8 | rom[0x1041 + i]) + 0x18u;
        c[1].bytes[i] = (uint8_t)(v >> 8);
        c[1].bytes[i + 1] = (uint8_t)v;
    }
    c[2] = c[0];                                /* choca con la primera: se descarta */
    c[2].destino += 4;
    c[3] = c[0];                                /* dentro del programa: se descarta */
    c[3].destino = 0x100;
    return 4;
}

int main(int argc, char **argv)
{
    const M68kGenPlaca placa = {
        .programa = "pruebagen", .tipo = "Placa", .prefijo = "prueba", .set_padre = "imagen", .vectores = 64,
        .codigo_desde = 0xC0, .mapa = &MAPA, .cargar = cargar, .copias = copias, .tramos = tramos,
    };
    return m68k_gen(argc, argv, &placa);
}
