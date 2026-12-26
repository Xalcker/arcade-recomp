/*
 * Corre un programa inventado (sonda.py) con el intérprete y anota sus accesos a 4000-5FFF con el formato de sonda.lua: «R|W dir dato ciclo».
 *
 *   test_konami PROGRAMA.bin SALIDA
 */
#include <stdio.h>
#include <string.h>

#include "banco.h"

/* El ciclo en que MAME lee la primera instrucción: antes busca el vector del reset */
#define ARRANQUE 5u

static Banco g;

static const uint8_t *donde(const Banco *b, uint16_t a)
{
    if (a < 0x6000) return &b->ram[a];
    return a < 0x8000 ? &b->rom[b->banco + (a - 0x6000u)] : &b->rom[BANCO_ROM - 0x10000u + a];
}

static void anotar(const Banco *b, char que, uint16_t a, uint8_t v)
{
    if (a >= 0x4000 && a < 0x6000 && !b->fin) fprintf(b->anota, "%c %04x %02x %llu\n", que, a, v, (unsigned long long)b->cyc);
}

uint8_t konami_ver(const Banco *b, uint16_t a) { return *donde(b, a); }
void konami_lineas(Banco *b, uint8_t v) { b->banco = (v & 0x3Fu) * 0x2000u; }

uint8_t konami_leer(Banco *b, uint16_t a)
{
    const uint8_t v = *donde(b, a);
    anotar(b, 'R', a, v);
    return v;
}

void konami_escribir(Banco *b, uint16_t a, uint8_t v)
{
    anotar(b, 'W', a, v);
    if (a < 0x6000) b->ram[a] = v;
    if (a == 0x5FFA) b->fin = 1;
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "uso: test_konami PROGRAMA.bin SALIDA\n");
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    const size_t n = f ? fread(g.rom, 1, sizeof g.rom, f) : 0;
    if (f) fclose(f);
    if (n != sizeof g.rom) {
        fprintf(stderr, "%s: hacen falta %u bytes\n", argv[1], BANCO_ROM);
        return 1;
    }
    g.anota = fopen(argv[2], "wb");
    if (!g.anota) return 1;
    konami_reiniciar(&g);
    g.cyc = ARRANQUE;
    long instrucciones = 0;
    int mal = 0;
    while (!g.fin && !mal && instrucciones < 100000000) {
        const uint16_t pc = g.cpu.pc;
        instrucciones++;
        if (!konami_interpretar(&g)) {
            printf("código ilegal %02X en %04X\n", konami_ver(&g, pc), pc);
            mal = 1;
        }
    }
    fclose(g.anota);
    printf("%ld instrucciones, %llu ciclos\n", instrucciones, (unsigned long long)g.cyc);
    return mal || !g.fin;
}
