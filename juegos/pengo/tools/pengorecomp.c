/*
 * pengorecomp: el recompilador, el generador común del Z80 (nucleos/z80_gen) con lo de esta placa. Un código generado vale para un
 * solo set, y es código del juego: nunca se versiona. `pengorecomp --ayuda` dice las opciones.
 */
#include <string.h>

#include "pengo_load.h"
#include "z80_gen.h"

static Pengo g;             /* no cabe en la pila */

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn)
{
    if (imagen ? pengo_cargar_imagen(&g, imagen, err, errn) : pengo_cargar_set(&g, carpeta, set, err, errn)) return 1;
    *rom = g.rom;
    *tam = sizeof g.rom;
    return 0;
}

/* El laberinto es un mapa de bits. Para mirar, poner o quitar uno, el juego arma en la RAM un BIT, SET o RES b,(HL) y un RET, y salta ahí:
 * se le reconoce por LD (nn+1),A / LD D,0 / LD E,B / ADD HL,DE / JP nn */
static int copias(const uint8_t *rom, size_t tam, Z80GenCopia *c)
{
    static const uint8_t GRUPO[3] = { 0x46, 0x86, 0xC6 };       /* BIT, RES y SET 0,(HL) */
    for (size_t i = 0; i + 10 <= tam; i++) {
        const uint8_t *b = rom + i;
        const uint16_t escribe = (uint16_t)(b[1] | b[2] << 8), salta = (uint16_t)(b[8] | b[9] << 8);
        if (b[0] != 0x32 || memcmp(b + 3, "\x16\x00\x58\x19\xC3", 5) || escribe != salta + 1u) continue;
        for (unsigned n = 0; n < 24; n++)
            c[n] = (Z80GenCopia){ salta, 3, { 0xCB, (uint8_t)(GRUPO[n / 8] | (n & 7) << 3), 0xC9 } };
        return 24;
    }
    return 0;
}

int main(int argc, char **argv)
{
    static const Z80GenPlaca placa = {          /* en IM 1 y sin NMI, no hay más entradas que el reset y 0x0038 */
        .programa = "pengorecomp", .prefijo = "pengo", .set_padre = "pengo", .mapa = &z80_mapa, .cargar = cargar, .copias = copias,
    };
    return z80_gen(argc, argv, &placa);
}
