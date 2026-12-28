/*
 * Tabla de sets de birdiy. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/birdiy/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "pac_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "a6.6a", 0, 0x1000, 0x3a58f8adu, "39e990ad4ee1fdec248665149bdb1072c8c01a9a",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "c6.6c", 0, 0x1000, 0xfec61ea2u, "f7ff528d2bcede2434d0a33ee0193b50113ef720",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "a4.4a", 0, 0x1000, 0x3392783bu, "e477f4284fd5b6c9f3619bd35cee6dbe8a2456b8",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "c4.4c", 0, 0x1000, 0x2391d83du, "6933f1e11a7a84c26a3a45b240e55157a2400e9c",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
    { "c1.1c", 0, 0x1000, 0x8f6bf54fu, "6e09a9c2b143908766837529b174f97dd5058b53",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "c3.3c", 0, 0x1000, 0x10b55440u, "4f3cf5d8954725cf791146abf8918c43138602e1",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "n82s123n.10n", 0, 0x20, 0xff344446u, "45eb37533da8912645a089b014f3b3384702114a",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x20, 0x0 },
    { "n82s129n.9m", 0, 0x100, 0x63efb927u, "5c144a613fc4960a1dfd7ead89e7fee258a63171",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x100, 0x20 },
    { "n82s129n.4k", 0, 0x100, 0xa9cc86bfu, "bbcec0570aeceb582ff8238a4bc8546a23430081",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x0 },
    { "n82s129n.6l", 0, 0x100, 0x77245b66u, "0c4d0bee858b97632411c440bea6948a74759746",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x100 },
};

static const RomTrozo t_birdiy[] = {
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1983", birdiy, NULL, pac_maquina_270, 2, 1, 0, "Mama Top", "Birdiy", 0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "2 mon = 1 créd", "1 mon = 1 créd", "1 mon = 2 créd", "Juego libre" };
static const uint8_t b0[] = { 0x03, 0x01, 0x02, 0x00 };
static const char *const v1[] = { "1", "2", "3", "4" };
static const uint8_t b1[] = { 0x00, 0x04, 0x08, 0x0C };
static const char *const v2[] = { "Vertical", "Mesa" };
static const uint8_t b2[] = { 0x00, 0x10 };

static const ArcadeDip dips0[] = {
    { "monedas", "Monedas", 0, 0x03, 0x01, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "vidas", "Vidas", 0, 0x0C, 0x08, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "mueble", "Mueble", 0, 0x10, 0x00, 0, 0x00, 0x00, ROM_N(b2), v2, b2 },
};

static const ArcadeDips dips[] = {
    { "birdiy", dips0, ROM_N(dips0) },
};
static const char *const bancos[] = { "DSW1" };

const ArcadeSets pac_roms = { "birdiy", sets, 1, comunes, ROM_N(comunes), bancos, ROM_N(bancos), dips, ROM_N(dips) };
