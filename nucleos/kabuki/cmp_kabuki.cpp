// Compara kabuki.c con kabuki.cpp de MAME 0.289, con claves y datos al azar. El código de MAME no está en este repo: test_kabuki.py lo corre si
// MAME_SRC dice dónde está, y lo deja, sin sus #include, en mame_kabuki.inc. Termina con 0 si no hay ninguna diferencia. Imprime también el hash FNV-1a
// de lo que da MAME con la primera clave: es el que fija test_kabuki.c.
#include <cstdint>
#include <cstdio>
#include <vector>

extern "C" {
#include "kabuki.h"
}
#include "mame_kabuki.inc"

static uint32_t semilla = 2654435761u;
static uint32_t azar() { semilla = semilla * 1664525u + 1013904223u; return semilla >> 8; }

int main()
{
    const uint32_t N = 0x8000;
    std::vector<uint8_t> cifrado(N), a(N), b(N), c(N), d(N);
    long difieren = 0;
    uint32_t hash = 2166136261u;
    for (int vuelta = 0; vuelta < 40; vuelta++) {
        KabukiClave k;
        k.cambio_1 = (azar() << 16 | (azar() & 0xFFFF)) & 0x77777777u;
        k.cambio_2 = (azar() << 16 | (azar() & 0xFFFF)) & 0x77777777u;
        k.suma = (uint16_t)azar();
        k.xor_ = (uint8_t)azar();
        for (auto &v : cifrado) v = (uint8_t)azar();
        const uint32_t dir = vuelta % 2 ? 0x8000u : 0u;
        kabuki_decode(cifrado.data(), a.data(), b.data(), (int)dir, (int)N, (int)k.cambio_1, (int)k.cambio_2, k.suma, k.xor_);
        kabuki_descifrar(&k, cifrado.data(), c.data(), d.data(), dir, N);
        for (uint32_t i = 0; i < N; i++) {
            difieren += a[i] != c[i];
            difieren += b[i] != d[i];
            if (!vuelta) hash = ((hash ^ a[i]) * 16777619u ^ b[i]) * 16777619u;
        }
    }
    printf("%ld distintos, hash %08x\n", difieren, (unsigned)hash);
    return difieren ? 1 : 0;
}
