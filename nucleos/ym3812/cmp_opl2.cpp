// Compara opl2.c con ymfm (el núcleo del YM3812 de MAME) muestra a muestra, con la secuencia de opl2_secuencia.h.
//
// ymfm no está en este repositorio (es de MAME, BSD-3). Con las fuentes de ymfm (3rdparty/ymfm/src en el árbol de MAME):
//   clang -c -O1 nucleos/ym3812/opl2.c -o opl2.o
//   clang++ -std=c++17 -O1 -I nucleos/ym3812 -I RUTA/ymfm/src nucleos/ym3812/cmp_opl2.cpp opl2.o \
//           RUTA/ymfm/src/ymfm_adpcm.cpp RUTA/ymfm/src/ymfm_pcm.cpp -o cmp_opl2
//   ./cmp_opl2 [muestras [semilla]]
// Termina con 0 si no hay ninguna diferencia. Imprime también el hash FNV-1a de las muestras de ymfm; es el que fija
// test_opl2.c (semilla 1, 600000 muestras).
#include <cstdio>
#include <cstdlib>
#include "ymfm_opl.h"
#include "ymfm_opl.cpp"
extern "C" {
#include "opl2.h"
}
#include "opl2_secuencia.h"

// El temporizador 1 de ymfm (el del CSM) se vence a mano
struct Interfaz : ymfm::ymfm_interface {
    void vencer() { m_engine->engine_timer_expired(0); }
};

static Interfaz intf;
static ymfm::ym3812 chip(intf);
static Opl2 o;

static void escribir(uint8_t reg, uint8_t dato)
{
    chip.write_address(reg);
    chip.write_data(dato);
    opl2_escribir(&o, reg, dato);
}
static void vencer()
{
    intf.vencer();
    opl2_csm(&o);
}
static void reiniciar()
{
    chip.reset();
    opl2_reiniciar(&o);
}

int main(int argc, char **argv)
{
    long total = argc > 1 ? atol(argv[1]) : 600000;
    opl2_semilla(argc > 2 ? atoi(argv[2]) : 1);
    opl2_iniciar(&o);
    reiniciar();
    long diferencias = 0, con_sonido = 0;
    uint32_t hash = 2166136261u;
    for (long s = 0; s < total; s++) {
        opl2_secuencia(s, escribir, vencer, reiniciar);
        ymfm::ym3812::output_data salida;
        chip.generate(&salida, 1);
        int32_t m = opl2_muestra(&o);
        if (salida.data[0] != m) {
            if (diferencias < 10) printf("muestra %ld: ymfm %d, opl2 %d\n", s, salida.data[0], m);
            diferencias++;
        }
        if (salida.data[0]) con_sonido++;
        hash ^= (uint32_t)salida.data[0];
        hash *= 16777619u;
    }
    printf("%ld muestras, %ld con sonido, %ld diferencias, hash %08x\n", total, con_sonido, diferencias, hash);
    return diferencias != 0;
}
