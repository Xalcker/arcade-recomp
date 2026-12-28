/*
 * Qué Kabuki lleva un set de la placa QSound, de los que la placa conoce (cps1_juego.h). Lo compila y lo corre medir_juego.py.
 *
 *   kabuki_clave CODIGO DATOS
 *
 * Son los 32 KiB que el Z80 lee como código de instrucción y los mismos leídos como dato (codigo.bin y el principio de audiocpu.bin, de
 * mame/volcar_regiones.lua). No hace falta la ROM cifrada: con la clave buena, en cada dirección hay un byte cifrado que da los dos. Escribe el nombre
 * de la clave, o nada si no es ninguna.
 */
#include <stdio.h>
#include <string.h>

#include "cps1_juego.h"
#include "cps1_qsound.h"

static int leer(const char *ruta, u8 *d)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) return 0;
    const int bien = fread(d, 1, CPS1_QS_FIJA, f) == CPS1_QS_FIJA;
    fclose(f);
    return bien;
}

static int es_la_clave(const KabukiClave *k, const u8 *codigo, const u8 *datos)
{
    static u8 cifrado[CPS1_QS_FIJA], c[CPS1_QS_FIJA], d[CPS1_QS_FIJA], explicado[CPS1_QS_FIJA];
    memset(explicado, 0, sizeof explicado);
    for (int b = 0; b < 256; b++) {
        memset(cifrado, b, sizeof cifrado);
        kabuki_descifrar(k, cifrado, c, d, 0, CPS1_QS_FIJA);
        for (u32 i = 0; i < CPS1_QS_FIJA; i++) explicado[i] |= c[i] == codigo[i] && d[i] == datos[i];
    }
    return memchr(explicado, 0, sizeof explicado) == NULL;
}

int main(int argc, char **argv)
{
    static u8 codigo[CPS1_QS_FIJA], datos[CPS1_QS_FIJA];
    static const struct { const char *nombre; const KabukiClave *k; } CLAVES[] = {
        { "cps1_kabuki_1", &cps1_kabuki_1 }, { "cps1_kabuki_2", &cps1_kabuki_2 },
        { "cps1_kabuki_3", &cps1_kabuki_3 }, { "cps1_kabuki_4", &cps1_kabuki_4 },
    };
    if (argc != 3 || !leer(argv[1], codigo) || !leer(argv[2], datos)) {
        fprintf(stderr, "uso: kabuki_clave CODIGO DATOS (de al menos 32 KiB)\n");
        return 2;
    }
    for (int i = 0; i < ROM_N(CLAVES); i++) if (es_la_clave(CLAVES[i].k, codigo, datos)) puts(CLAVES[i].nombre);
    return 0;
}
