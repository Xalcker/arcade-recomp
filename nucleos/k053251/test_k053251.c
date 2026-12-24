/*
 * Pruebas del K053251 común: bases de color, prioridades y orden de las capas.
 *
 *   clang -std=c99 -Wall -Wextra -o test_k053251 test_k053251.c k053251.c && ./test_k053251
 */
#include <stdio.h>

#include "k053251.h"

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

int main(void)
{
    K053251 k;
    k053251_reset(&k);
    CHECK(k.palidx[K053251_CI0] == 0 && k.palidx[K053251_CI4] == 0, "tras el reset todas las bases son 0");

    k053251_write(&k, 9, 0x39);       /* CI0 = 1, CI1 = 2, CI2 = 3 (en bloques de 32) */
    k053251_write(&k, 10, 0x2B);      /* CI3 = 3, CI4 = 5 (en bloques de 16) */
    CHECK(k.palidx[0] == 32 && k.palidx[1] == 64 && k.palidx[2] == 96 && k.palidx[3] == 48 && k.palidx[4] == 80,
          "bases %d %d %d %d %d", k.palidx[0], k.palidx[1], k.palidx[2], k.palidx[3], k.palidx[4]);
    k053251_write(&k, 0x12, 0xFF);    /* el registro se toma en los 4 bits bajos y el valor, en 6 */
    CHECK(k.regs[2] == 0x3F && k053251_prioridad(k.regs, K053251_CI2) == 0x3F, "prioridad");
    const uint8_t crudos[16] = { 0, 0, 0xC5, 0, 0, 0, 0, 0, 0, 0xC1 };
    CHECK(k053251_prioridad(crudos, 2) == 0x05 && k053251_base_de_color(crudos, K053251_CI0) == 32,
          "sobre registros sin enmascarar solo cuentan 6 bits");

    int capa[3] = { 0, 1, 2 }, pri[3] = { 10, 30, 20 };
    k053251_ordenar3(capa, pri);
    CHECK(capa[0] == 1 && capa[1] == 2 && capa[2] == 0 && pri[0] == 30 && pri[2] == 10, "de mayor a menor: %d %d %d", capa[0],
          capa[1], capa[2]);
    int capa2[3] = { 0, 1, 2 }, iguales[3] = { 5, 5, 5 };
    k053251_ordenar3(capa2, iguales);
    CHECK(capa2[0] == 0 && capa2[1] == 1 && capa2[2] == 2, "con prioridades iguales no se mueven");

    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
