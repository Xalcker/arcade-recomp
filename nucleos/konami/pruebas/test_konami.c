/*
 * Corre un programa inventado (programa_konami.py) en el banco de pruebas, que anota sus accesos como programa_konami.lua en MAME. Con el
 * intérprete o, compilado con CON_GENERADO, con lo que escribió nucleos/konami_gen, y el intérprete para lo que falte.
 *
 *   test_konami PROGRAMA.bin SALIDA [TRAZA]
 *
 * TRAZA: las instrucciones de la ROM que corrió el intérprete, para el recompilador (como <id>run --trace).
 */
#include <stdio.h>

#include "banco.h"
#include "konami_correr.h"
#ifdef CON_GENERADO
#include "prueba_recomp.h"
#endif

/* El ciclo en que MAME lee la primera instrucción: antes busca el vector del reset */
#define ARRANQUE 5u

static Banco g;
static uint32_t traza[BANCO_ROM];

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) {
        fprintf(stderr, "uso: test_konami PROGRAMA.bin SALIDA [TRAZA]\n");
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
    g.trace = traza;
    konami_reiniciar(&g);
    g.cyc = ARRANQUE;
    metrica_de = &g;
#ifdef CON_GENERADO
    konami_correr(&g, banco_despues, konami_nativo);
#else
    konami_correr(&g, banco_despues, NULL);
#endif
    fclose(g.anota);
    if (argc == 4) {
        f = fopen(argv[3], "wb");
        if (!f) return 1;
        for (uint32_t o = 0; o < BANCO_ROM; o++) if (traza[o]) fprintf(f, "00:%06X\n", (unsigned)o);
        fclose(f);
    }
    printf("%llu ciclos; instrucciones: %llu nativas y %llu interpretadas\n", (unsigned long long)g.cyc, (unsigned long long)metrica.ins_nat,
           (unsigned long long)metrica.ins_int);
    return !g.fin;
}
