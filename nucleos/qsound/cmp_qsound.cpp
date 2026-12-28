// Compara qsound.c con qsoundhle.cpp de MAME 0.289, muestra a muestra y con lo que se lee del chip, con las escrituras al azar de test_estimulo.h.
//
// El código de MAME no está en este repo. test_qsound.py lo corre si MAME_SRC dice dónde están qsoundhle.cpp y qsoundhle.h: junta los dos, sin sus
// #include, en mame_qsoundhle.inc, y lo compila con esto, que pone en su lugar lo poco que piden del resto de MAME.
//
//   ./cmp_qsound [muestras [semilla]]
//
// Termina con 0 si no hay ninguna diferencia. Imprime también el hash FNV-1a de las muestras de MAME: es el que fija test_qsound.c.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

extern "C" {
#include "qsound.h"
}
#include "test_estimulo.h"

// --- Lo que qsoundhle.cpp pide de MAME ---
#define ATTR_COLD
#define DECLARE_DEVICE_TYPE(tipo, clase) extern int tipo;
#define DEFINE_DEVICE_TYPE(tipo, clase, corto, largo) int tipo;
#define save_item(...) do {} while (0)
#define logerror(...) do {} while (0)
#define ROM_START(n) static const tiny_rom_entry rom_##n[] = {
#define ROM_REGION16_LE(...) { 0 },
#define ROM_LOAD16_WORD(...) { 0 },
#define ROM_IGNORE(...) { 0 },
#define ROM_END { 0 } };
#define ROM_NAME(n) rom_##n
#define private public
#define protected public

typedef uint32_t offs_t;
struct tiny_rom_entry { int nada; };
struct machine_config {};
static int QSOUND;

struct sound_stream {
    int16_t sale[2];
    int samples() const { return 1; }
    void put_int(int canal, int, int32_t v, int32_t) { sale[canal] = (int16_t)v; }
    void update() {}                    // las muestras las pide cmp_qsound, antes de cada acceso
};
struct device_t {
    uint32_t reloj;
    device_t(machine_config const &, int, char const *, device_t *, uint32_t c) : reloj(c) {}
    virtual ~device_t() {}
    uint32_t clock() const { return reloj; }
    virtual const tiny_rom_entry *device_rom_region() const { return nullptr; }
    virtual void device_start() {}
    virtual void device_reset() {}
};
struct device_sound_interface {
    sound_stream flujo;
    device_sound_interface(machine_config const &, device_t &) {}
    virtual ~device_sound_interface() {}
    sound_stream *stream_alloc(int, int, uint32_t hz) { if (hz != QSOUND_HZ) std::abort(); return &flujo; }
    virtual void sound_stream_update(sound_stream &) {}
};
template <int Bits> struct device_rom_interface {
    device_rom_interface(machine_config const &, device_t &) {}
    virtual ~device_rom_interface() {}
    uint8_t read_byte(uint32_t a) { return est_rom[a & (EST_MUESTRAS - 1)]; }
    virtual void rom_bank_pre_change() {}
};
template <typename T> struct required_region_ptr {
    required_region_ptr(device_t &, char const *) {}
    T operator[](unsigned i) const { return (T)(est_dsp[2 * i] | est_dsp[2 * i + 1] << 8); }
};

#include "mame_qsoundhle.inc"

int main(int argc, char **argv)
{
    const long total = argc > 1 ? atol(argv[1]) : 300000;
    est_empezar(argc > 2 ? (uint32_t)atol(argv[2]) : 1u);
    machine_config config;
    static qsound_hle_device mame(config, "qsound", nullptr, QSOUND_RELOJ);
    mame.device_start();
    mame.m_state = mame.m_next_state = mame.m_delay_update = 0;         // la memoria de MAME viene en cero
    mame.device_reset();
    static Qsound q;
    qsound_iniciar(&q);
    const QsoundRom rom = { est_rom, EST_MUESTRAS - 1, est_dsp };

    long difieren = 0, con_sonido = 0, modo_2 = 0, con_adpcm = 0;
    uint32_t hash = 2166136261u;
    for (long n = 0; n < total; n++) {
        uint8_t r;
        uint16_t d;
        for (int k = 0; est_escritura(n, k, &r, &d); k++) {
            mame.qsound_w(0, (uint8_t)(d >> 8));
            mame.qsound_w(1, (uint8_t)d);
            mame.qsound_w(2, r);
            qsound_escribir(&q, 0, (uint8_t)(d >> 8));
            qsound_escribir(&q, 1, (uint8_t)d);
            qsound_escribir(&q, 2, r);
        }
        const int lee_igual = mame.qsound_r() == qsound_leer(&q);
        int16_t m[2];
        mame.sound_stream_update(mame.flujo);
        qsound_muestra(&q, &rom, m);
        const int16_t *x = mame.flujo.sale;
        if (x[0] != m[0] || x[1] != m[1] || !lee_igual) {
            if (difieren < 10) printf("muestra %ld: MAME %d %d, qsound %d %d%s\n", n, x[0], x[1], m[0], m[1], lee_igual ? "" : ", y lo que se lee");
            difieren++;
        }
        if (x[0] || x[1]) con_sonido++;
        modo_2 += q.estado == 0x6B2;
        con_adpcm += q.da[16] || q.da[17] || q.da[18];
        for (int i = 0; i < 2; i++) {
            hash = (hash ^ (uint8_t)x[i]) * 16777619u;
            hash = (hash ^ (uint8_t)((uint16_t)x[i] >> 8)) * 16777619u;
        }
    }
    printf("%ld muestras, %ld distintas, %ld con sonido, hash %08x (%ld en el modo 2, %ld con ADPCM)\n", total, difieren, con_sonido, (unsigned)hash, modo_2,
           con_adpcm);
    return difieren ? 1 : 0;
}
