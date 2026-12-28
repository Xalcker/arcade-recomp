/*
 * El núcleo sin ymfm: la secuencia de secuencia.h y el hash de lo que sale (muestras, puertos e IRQ), que test_ym2610.py compara con el que
 * dio ymfm (cmp_ym2610.cpp). Además, una copia del chip hecha a media carrera sigue igual que el original: todo lo que recuerda está en la
 * estructura, que es lo que guardan los estados.
 */
#include <stdio.h>
#include <string.h>

#include "ym2610.h"
#include "secuencia.h"

#define MUESTRAS    500000ul
#define SEMILLAS    2u

static uint8_t rom_a[SEC_ROM_TAM], rom_b[SEC_ROM_TAM];

static uint32_t correr(Ym2610 *y, uint32_t *x, unsigned long desde, unsigned long hasta, uint32_t h, unsigned long *sonando)
{
    for (unsigned long n = desde; n < hasta; n++) {
        const uint64_t t = (uint64_t)n * YM2610_CICLOS_POR_MUESTRA;
        while (ym2610_siguiente(y) <= t) ym2610_vencer(y);

        SecOp ops[SEC_MAX_OPS];
        int reiniciar;
        const int hay = sec_paso(x, ops, &reiniciar);
        if (reiniciar) ym2610_reiniciar(y);
        for (int i = 0; i < hay; i++) ym2610_escribir(y, ops[i].puerto, ops[i].dato, t);

        int32_t salida[3];
        ym2610_muestra(y, salida);
        for (int l = 0; l < 3; l++) {
            h = sec_hash(h, (uint32_t)salida[l]);
            if (salida[l]) sonando[l]++;
        }
        for (unsigned puerto = 0; puerto < 3; puerto++) h = sec_hash(h, ym2610_leer(y, puerto, t));
        h = sec_hash(h, ym2610_irq(y) ? 1u : 0u);
    }
    return h;
}

int main(void)
{
    static Ym2610 chip, copia;
    uint32_t h = SEC_HASH0;
    unsigned long sonando[3] = { 0, 0, 0 }, aparte[3] = { 0, 0, 0 };
    for (uint32_t semilla = 1; semilla <= SEMILLAS; semilla++) {
        sec_rom(rom_a, semilla);
        sec_rom(rom_b, semilla + 7u);
        ym2610_iniciar(&chip, rom_a, SEC_ROM_TAM, rom_b, SEC_ROM_TAM);
        uint32_t x = semilla;
        h = correr(&chip, &x, 0, MUESTRAS / 2, h, sonando);
        memcpy(&copia, &chip, sizeof chip);
        uint32_t x_copia = x;
        const uint32_t del_original = correr(&chip, &x, MUESTRAS / 2, MUESTRAS, h, sonando);
        const uint32_t de_la_copia = correr(&copia, &x_copia, MUESTRAS / 2, MUESTRAS, h, aparte);
        if (del_original != de_la_copia) {
            printf("semilla %u: la copia del estado no sigue igual\n", (unsigned)semilla);
            return 1;
        }
        h = del_original;
    }
    printf("hash %08x\n", (unsigned)h);
    printf("con sonido: %lu, %lu y %lu\n", sonando[0], sonando[1], sonando[2]);
    printf("ym2610: ok\n");
    return 0;
}
