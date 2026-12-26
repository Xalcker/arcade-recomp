/*
 * Corre un programa inventado (programa_m6809.py) en el banco de pruebas, que anota sus accesos como programa_m6809.lua en MAME. Con el
 * intérprete o, compilado con CON_GENERADO, con lo que escribió nucleos/m6809_gen, y el intérprete para lo que falte.
 *
 *   test_m6809 PROGRAMA.bin SALIDA [TRAZA]
 *   test_m6809 --tabla
 *
 * TRAZA: las instrucciones de la ROM que corrió el intérprete, para el recompilador (como <id>run --trace). --tabla dice las de m6809_tabla.h:
 * código, nombre y modo.
 */
#include <stdio.h>
#include <string.h>

#include "banco.h"
#include "m6809_correr.h"
#ifdef CON_GENERADO
#include "prueba_recomp.h"
#endif

static Banco g;
static uint32_t traza[BANCO_ROM];

static int decir_tabla(void)
{
    static const char *const modos[] = { "", "INH", "IMM8", "IMM16", "PB", "REL8", "REL16", "IDX", "DIR", "EXT" };
    for (int i = 0; i < 0x300; i++) if (m6809_op[i].modo) printf("%03X %s %s\n", (unsigned)i, m6809_op[i].nombre, modos[m6809_op[i].modo]);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--tabla")) return decir_tabla();
    if (argc != 3 && argc != 4) {
        fprintf(stderr, "uso: test_m6809 PROGRAMA.bin SALIDA [TRAZA]\n");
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
    m6809_reiniciar(&g);
    g.cyc = M9_ARRANQUE;
#ifdef M6809_ES_6309
    g.cpu.firq = 1;
#else
    g.cpu.irq = 1;
#endif
    metrica_de = &g;
#ifdef CON_GENERADO
    m6809_correr(&g, banco_despues, m6809_nativo);
#else
    m6809_correr(&g, banco_despues, NULL);
#endif
    fclose(g.anota);
    if (argc == 4) {
        f = fopen(argv[3], "wb");
        if (!f) return 1;
        for (uint32_t o = 0; o < BANCO_ROM; o++) if (traza[o]) fprintf(f, "00:%06X\n", (unsigned)o);
        fclose(f);
    }
    if (g.cpu.ilegal) printf("código ilegal en %04X\n", g.cpu.ilegal_pc);
    printf("%llu ciclos; instrucciones: %llu nativas y %llu interpretadas\n", (unsigned long long)g.cyc, (unsigned long long)metrica.ins_nat,
           (unsigned long long)metrica.ins_int);
    return !g.fin || g.cpu.ilegal;
}
