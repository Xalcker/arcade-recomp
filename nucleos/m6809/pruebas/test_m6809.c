/*
 * Corre un programa inventado (programa_m6809.py) en el banco de pruebas, que anota sus accesos como programa_m6809.lua en MAME. Con el
 * intérprete o, compilado con CON_GENERADO, con lo que escribió nucleos/m6809_gen, y el intérprete para lo que falte.
 *
 *   test_m6809 PROGRAMA.bin SALIDA [TRAZA]
 *   test_m6809 --tabla
 *   test_m6809 --paradas HEX...
 *
 * TRAZA: las instrucciones de la ROM que corrió el intérprete, para el recompilador (como <id>run --trace). --tabla dice las de m6809_tabla.h:
 * código, nombre y modo. --paradas corre cada instrucción y dice en qué ciclo se para la CPU si su tramo termina en el primero, en el segundo...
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

static void decir_paradas(const char *hex)
{
    memset(&g.cpu, 0, sizeof g.cpu);
    g.cpu.pc = 0xF000;
    g.cpu.s = g.cpu.x = 0x0800;
    for (unsigned v, i = 0; sscanf(hex + 2 * i, "%2x", &v) == 1; i++) g.rom[m6809_en_rom(&g, (uint16_t)(0xF000 + i))] = (uint8_t)v;
    g.cyc = 101;                                /* lleva 100 ciclos */
    m6809_interpretar(&g);
    printf("%s", hex);
    for (uint64_t c = 101; c < g.cyc; c++) printf(" %u", (unsigned)(m6809_se_para_en(&g.cpu, c) - 100));
    printf("\n");
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--tabla")) return decir_tabla();
    if (argc > 2 && !strcmp(argv[1], "--paradas")) {
        for (int i = 2; i < argc; i++) decir_paradas(argv[i]);
        return 0;
    }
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
