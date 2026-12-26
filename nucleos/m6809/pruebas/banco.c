/* La memoria del banco de pruebas (ver banco.h): desde la primera marca anota cada acceso a la RAM, «R|W dir dato ciclo» */
#include "banco.h"
#include "m6809_correr.h"

METRICA_DEFINIR

static int en_ventana(uint16_t a) { return a >= BANCO_VENTANA && a < BANCO_VENTANA + BANCO_TAM; }

uint32_t m6809_en_rom(const Banco *b, uint16_t a)
{
    if (a >= BANCO_FIJA) return BANCO_ROM - 0x10000u + a;
    return en_ventana(a) ? b->banco + (a - BANCO_VENTANA) : M9_SIN_ROM;
}

uint8_t m6809_ver(const Banco *b, uint16_t a)
{
    const uint32_t o = m6809_en_rom(b, a);
    return o != M9_SIN_ROM ? b->rom[o] : a < 0x1000 ? b->ram[a] : 0xFF;
}

void m6809_int_ack(Banco *b, int nivel) { (void)b; (void)nivel; }

static void anotar(const Banco *b, char que, uint16_t a, uint8_t v)
{
    if (a < 0x1000 && b->marca && !b->fin) fprintf(b->anota, "%c %04x %02x %llu\n", que, a, v, (unsigned long long)(b->cyc - b->inicio));
}

uint8_t m6809_leer(Banco *b, uint16_t a)
{
    const uint8_t v = m6809_ver(b, a);
    anotar(b, 'R', a, v);
    return v;
}

void m6809_escribir(Banco *b, uint16_t a, uint8_t v)
{
    if (a == 0x0FFE && !b->marca) {
        b->marca = 1;
        b->inicio = b->cyc;
        fprintf(b->anota, "inicio %llu\n", (unsigned long long)b->cyc);
    }
    anotar(b, 'W', a, v);
    if (a < 0x1000) b->ram[a] = v;
#ifdef M6809_ES_6309
    if (a == 0x3808) { b->banco = (v >> 5) * BANCO_TAM; b->cpu.cambio = 1; }
#else
    if (a == 0x0FF0) { b->banco = (v & 7u) * BANCO_TAM; b->cpu.cambio = 1; }
#endif
    if (a == 0x0FFA) b->fin = 1;
}
