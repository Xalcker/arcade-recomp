/*
 * El núcleo contra ymfm, muestra a muestra, con la secuencia de secuencia.h: las muestras de la FM con los ADPCM y del SSG, los tres
 * puertos que se leen y la línea IRQ, y al final el hash de lo que dio ymfm, el que fija test_ym2610.py. Necesita las fuentes de ymfm, que
 * no están en el repo (ver PROCEDENCIA.md).
 *
 *     cmp_ym2610 [muestras] [semillas]
 */
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "ymfm_opn.h"

extern "C" {
#include "ym2610.h"
}
#include "secuencia.h"

namespace {

uint8_t rom_a[SEC_ROM_TAM], rom_b[SEC_ROM_TAM];

struct Anfitrion : public ymfm::ymfm_interface {
    uint64_t ahora = 0, fin_ocupado = 0, vence[2] = { YM2610_NUNCA, YM2610_NUNCA };
    bool irq = false;

    void ymfm_set_timer(uint32_t t, int32_t ciclos) override { vence[t] = ciclos >= 0 ? ahora + (uint64_t)ciclos : YM2610_NUNCA; }
    void ymfm_set_busy_end(uint32_t ciclos) override { fin_ocupado = ahora + ciclos; }
    bool ymfm_is_busy() override { return ahora < fin_ocupado; }
    void ymfm_update_irq(bool si) override { irq = si; }
    uint8_t ymfm_external_read(ymfm::access_class tipo, uint32_t dir) override
    {
        const uint8_t *rom = tipo == ymfm::ACCESS_ADPCM_A ? rom_a : rom_b;
        return dir < SEC_ROM_TAM ? rom[dir] : 0;
    }
    void vencer(uint64_t hasta)
    {
        for (;;) {
            const int t = vence[0] <= vence[1] ? 0 : 1;
            if (vence[t] > hasta) return;
            const uint64_t antes = ahora;
            ahora = vence[t];
            vence[t] = YM2610_NUNCA;
            m_engine->engine_timer_expired((uint32_t)t);
            ahora = antes;
        }
    }
};

int comparar(unsigned long muestras, uint32_t semilla, uint32_t &hash)
{
    static Ym2610 nuestro;
    Anfitrion anfitrion;
    ymfm::ym2610 chip(anfitrion);
    chip.set_fidelity(ymfm::OPN_FIDELITY_MED);      /* la de MAME */
    chip.reset();
    sec_rom(rom_a, semilla);
    sec_rom(rom_b, semilla + 7u);
    ym2610_iniciar(&nuestro, rom_a, SEC_ROM_TAM, rom_b, SEC_ROM_TAM);

    uint32_t x = semilla;
    unsigned long sonando[3] = { 0, 0, 0 }, escrituras = 0;
    for (unsigned long n = 0; n < muestras; n++) {
        const uint64_t t = (uint64_t)n * YM2610_CICLOS_POR_MUESTRA;
        anfitrion.ahora = t;
        anfitrion.vencer(t);
        while (ym2610_siguiente(&nuestro) <= t) ym2610_vencer(&nuestro);

        SecOp ops[SEC_MAX_OPS];
        int reiniciar;
        const int hay = sec_paso(&x, ops, &reiniciar);
        if (reiniciar) {
            chip.reset();
            ym2610_reiniciar(&nuestro);
        }
        for (int i = 0; i < hay; i++) {
            chip.write(ops[i].puerto, ops[i].dato);
            ym2610_escribir(&nuestro, ops[i].puerto, ops[i].dato, t);
            escrituras++;
        }

        ymfm::ym2610::output_data suya;
        chip.generate(&suya, 1);
        int32_t mia[3];
        ym2610_muestra(&nuestro, mia);
        for (int l = 0; l < 3; l++) {
            if (mia[l] != suya.data[l]) {
                std::printf("semilla %u, muestra %lu, salida %d: ymfm %d, nuestro %d\n", (unsigned)semilla, n, l, suya.data[l], mia[l]);
                return 1;
            }
            if (mia[l]) sonando[l]++;
            hash = sec_hash(hash, (uint32_t)suya.data[l]);
        }
        for (unsigned puerto = 0; puerto < 3; puerto++) {
            const uint8_t suyo = chip.read(puerto), mio = ym2610_leer(&nuestro, puerto, t);
            if (suyo != mio) {
                std::printf("semilla %u, muestra %lu, puerto %u: ymfm %02X, nuestro %02X\n", (unsigned)semilla, n, puerto, suyo, mio);
                return 1;
            }
            hash = sec_hash(hash, suyo);
        }
        if (anfitrion.irq != (ym2610_irq(&nuestro) != 0)) {
            std::printf("semilla %u, muestra %lu: IRQ de ymfm %d, la nuestra %d\n", (unsigned)semilla, n, (int)anfitrion.irq,
                        ym2610_irq(&nuestro));
            return 1;
        }
        hash = sec_hash(hash, anfitrion.irq ? 1u : 0u);
    }
    std::printf("semilla %u: %lu muestras iguales, %lu escrituras; con sonido: %lu, %lu y %lu\n", (unsigned)semilla, muestras, escrituras,
                sonando[0], sonando[1], sonando[2]);
    return 0;
}

}

int main(int argc, char **argv)
{
    const unsigned long muestras = argc > 1 ? std::strtoul(argv[1], nullptr, 10) : 1000000ul;
    const unsigned semillas = argc > 2 ? (unsigned)std::strtoul(argv[2], nullptr, 10) : 4u;
    uint32_t hash = SEC_HASH0;
    for (unsigned s = 1; s <= semillas; s++)
        if (comparar(muestras, s, hash)) return 1;
    std::printf("hash %08x\ncmp_ym2610: ok\n", (unsigned)hash);
    return 0;
}
