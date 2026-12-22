// Compara ss_opm.c con ymfm (el núcleo del YM2151 de MAME) muestra a muestra, con escrituras de registros
// pseudoaleatorias (teclas, LFO, ruido, envolventes, algoritmos, detune, PM y AM).
//
// ymfm no está en este repositorio (es de MAME, BSD-3). Con las fuentes de ymfm (3rdparty/ymfm/src en el árbol de MAME):
//   clang -c -O1 -I src/machine src/machine/ss_opm.c -o ss_opm.o
//   clang++ -std=c++17 -O1 -I src/machine -I RUTA/ymfm/src tools/ymfm_cmp/cmp_opm.cpp ss_opm.o -o cmp_opm
//   ./cmp_opm [muestras [semilla]]
// Termina con 0 si no hay ninguna diferencia. Imprime también el hash FNV-1a de las muestras de ymfm; es el que fija
// tests/machine/test_opm.c (semilla 1, 300000 muestras).
#include <cstdio>
#include <cstdlib>
#include "ymfm_opm.h"
#include "ymfm_opm.cpp"
extern "C" {
#include "ss_opm.h"
}

static uint32_t rs = 12345;
static uint32_t rnd() { rs = rs * 1664525u + 1013904223u; return rs >> 8; }

struct Interfaz : ymfm::ymfm_interface {};

int main(int argc, char **argv)
{
    long total = argc > 1 ? atol(argv[1]) : 300000;
    int semilla = argc > 2 ? atoi(argv[2]) : 1;
    rs = (uint32_t)semilla * 2654435761u;
    Interfaz intf;
    ymfm::ym2151 chip(intf);
    chip.reset();
    static Opm o;
    opm_iniciar(&o);
    long diffs = 0, con_sonido = 0;
    uint32_t hash = 2166136261u;
    for (long s = 0; s < total; s++) {
        if (s % 2000 == 0) {
            int nw = 1 + rnd() % 12;
            for (int w = 0; w < nw; w++) {
                uint8_t reg, dat;
                int tipo = rnd() % 8;
                if (tipo == 0) { reg = 0x08; dat = (rnd() % 16 << 3) | (rnd() % 8); if (rnd() % 3 == 0) dat &= 7; }
                else if (tipo == 1) { reg = 0x0f; dat = rnd(); }
                else if (tipo == 2) { reg = (uint8_t)(0x18 + rnd() % 4); dat = rnd(); }
                else if (tipo == 3) { reg = (uint8_t)(0x20 + rnd() % 0x20); dat = rnd(); if ((reg & 0xf8) == 0x20) dat |= 0xc0; }
                else { reg = (uint8_t)(0x40 + rnd() % 0xc0); dat = rnd(); }
                if (tipo == 4 && (reg & 0xe0) == 0x60) dat &= 0x30;
                chip.write_address(reg);
                chip.write_data(dat);
                opm_escribir(&o, reg, dat);
            }
        }
        ymfm::ym2151::output_data out;
        chip.generate(&out, 1);
        int32_t m[2];
        opm_muestra(&o, m);
        if (out.data[0] != m[0] || out.data[1] != m[1]) {
            if (diffs < 10) printf("muestra %ld: ymfm %d %d, ss_opm %d %d\n", s, out.data[0], out.data[1], m[0], m[1]);
            diffs++;
        }
        if (out.data[0] || out.data[1]) con_sonido++;
        for (int c = 0; c < 2; c++) { hash ^= (uint32_t)out.data[c]; hash *= 16777619u; }
    }
    printf("%ld muestras, %ld con sonido, %ld diferencias, hash %08x\n", total, con_sonido, diffs, hash);
    return diffs != 0;
}
