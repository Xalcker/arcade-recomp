/* La memoria del banco de pruebas (ver banco.h): anota cada acceso a 4000-5FFF, «R|W dir dato ciclo» */
#include "banco.h"
#include "konami_correr.h"

METRICA_DEFINIR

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
uint32_t konami_en_rom(const Banco *b, uint16_t pc) { return pc >= 0x6000u ? (uint32_t)(donde(b, pc) - b->rom) : KON_SIN_ROM; }
void konami_int_ack(Banco *b, int nivel) { (void)b; (void)nivel; }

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
