/*
 * Guardado de estado. Con la carpeta del set como argumento: corre 400 cuadros, guarda, corre otros 300 y anota el
 * resultado; carga el estado y vuelve a correr 300: tiene que dar exactamente lo mismo (RAM, registros, ciclos y
 * audio). También comprueba que un estado de otro set, uno dañado y uno truncado se rechazan sin tocar la placa.
 * Sin argumentos solo prueba el rechazo de archivos que no son estados.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kt2.h"
#include "kt2_estado.h"
#include "kt2_io.h"
#include "kt2_load.h"
#include "kt2_placa.h"

static int fallos = 0;

#define CHECK(c) do { \
        if (!(c)) { fprintf(stderr, "FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); fallos++; } \
    } while (0)

static Kt2 g, copia;

static int guardar(Kt2 *p, const char *ruta)
{
    char err[256];
    EstadoPlaca e;
    kt2_estado(p, &e);
    return estado_placa_guardar(&e, ruta, err, sizeof err);
}

static int cargar(Kt2 *p, const char *ruta)
{
    char err[256];
    EstadoPlaca e;
    kt2_estado(p, &e);
    return estado_placa_cargar(&e, ruta, err, sizeof err);
}

static void correr(Kt2 *p, long desde, long hasta)
{
    for (long k = desde; k < hasta; k++) {
        kt2_pulsar_monedas(p, 0x01, k % 500 >= 100 && k % 500 < 103);
        kt2_pulsar(p, 0, (u8)(1u << ((k / 40) % 8)), k % 40 < 8);
        plan_cuadro(p);
    }
}

static int mismo(const Kt2 *a, const Kt2 *b)
{
    return a->cyc == b->cyc && a->cpu.pc == b->cpu.pc && !memcmp(a->ram, b->ram, sizeof a->ram) &&
           !memcmp(a->cpu.d, b->cpu.d, sizeof a->cpu.d) && !memcmp(a->pal, b->pal, sizeof a->pal) &&
           !memcmp(a->zram, b->zram, sizeof a->zram) && a->aud_n == b->aud_n &&
           !memcmp(a->aud_anillo, b->aud_anillo, sizeof a->aud_anillo) &&
           !memcmp(&a->eeprom, &b->eeprom, sizeof a->eeprom) && !memcmp(&a->opm, &b->opm, sizeof a->opm) &&
           !memcmp(&a->k260, &b->k260, sizeof a->k260);
}

int main(int argc, char **argv)
{
    char err[256];
    CHECK(cargar(&g, "no_existe.sav") == 1);
    FILE *f = fopen("basura.sav", "wb");
    if (f) { fputs("no soy un estado guardado de nada, solo texto", f); fclose(f); }
    CHECK(cargar(&g, "basura.sav") == 1);
    remove("basura.sav");
    if (argc < 2) {
        if (fallos) { fprintf(stderr, "test_estado: %d fallos\n", fallos); return 1; }
        puts("test_estado: PASS (sin ROMs)");
        return 0;
    }

    u8 eeprom[128];
    CHECK(kt2_cargar_set(&g, argv[1], "ssriders", eeprom, err, sizeof err) == 0);
    kt2_encender(&g, eeprom);
    correr(&g, 0, 400);
    CHECK(guardar(&g, "prueba_estado.sav") == 0);
    correr(&g, 400, 700);
    memcpy(&copia, &g, sizeof g);            /* lo que tiene que repetirse */

    CHECK(cargar(&g, "prueba_estado.sav") == 0);
    CHECK(g.cuadros == 400);
    correr(&g, 400, 700);
    CHECK(mismo(&g, &copia));

    /* Otra placa distinta (otro set) rechaza el estado y queda intacta */
    Kt2 *otra = &copia;
    memset(otra, 0, sizeof *otra);
    CHECK(kt2_cargar_set(otra, argv[1], "ssridersebd", eeprom, err, sizeof err) == 0);
    kt2_encender(otra, eeprom);
    u64 ciclos = otra->cyc;
    CHECK(cargar(otra, "prueba_estado.sav") == 1);
    CHECK(otra->cyc == ciclos);

    /* Truncado y dañado */
    FILE *in = fopen("prueba_estado.sav", "rb");
    static u8 datos[1 << 22];
    size_t n = in ? fread(datos, 1, sizeof datos, in) : 0;
    if (in) fclose(in);
    CHECK(n > 100);
    f = fopen("corto.sav", "wb");
    if (f) { fwrite(datos, 1, n / 2, f); fclose(f); }
    CHECK(cargar(&g, "corto.sav") == 1);
    datos[8] ^= 0xFF;                         /* el tamaño de Kt2 */
    f = fopen("malo.sav", "wb");
    if (f) { fwrite(datos, 1, n, f); fclose(f); }
    CHECK(cargar(&g, "malo.sav") == 1);
    remove("corto.sav"); remove("malo.sav"); remove("prueba_estado.sav");

    if (fallos) { fprintf(stderr, "test_estado: %d fallos\n", fallos); return 1; }
    puts("test_estado: PASS");
    return 0;
}
