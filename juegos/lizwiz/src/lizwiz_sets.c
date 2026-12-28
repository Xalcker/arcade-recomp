/*
 * Tabla de sets de lizwiz. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/lizwiz/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "pac_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "6e.cpu", 0, 0x1000, 0x32bc1990u, "467c9d70e07f403b6b9118aebe4e6d0abb40a5c1",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "6f.cpu", 0, 0x1000, 0xef24b414u, "12fce48008c4f9387df0c84f3b0d7c5a1b35d898",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "6h.cpu", 0, 0x1000, 0x30bed83du, "8c2458f98320c6887580c71632b544da0a582ba2",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "6j.cpu", 0, 0x1000, 0xdd09baebu, "f91447ec1f06bf95106e6872d80dcb82e1d42ffb",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
    { "wiza", 0, 0x1000, 0xf6dea3a6u, "ec0b123fd2e6de6681ca14f35fda249b2c2ec44f",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x8000 },
    { "wizb", 0, 0x1000, 0xf27fb5a8u, "3ea384a1064302709d97fc16b347d3c012e90ac7",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x9000 },
    { "5e.cpu", 0, 0x1000, 0x45059e73u, "c960cd5720bfa21db73e1000fe8be7d5baf2a3a1",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "5f.cpu", 0, 0x1000, 0xd2469717u, "194c8f816e5ff7614b3db4f355223667105738fa",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "7f.cpu", 0, 0x20, 0x7549a947u, "4f2c3e7d6c38f0b9a90317f91feb3f86c9a0d0a5",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x20, 0x0 },
    { "4a.cpu", 0, 0x100, 0x5fdca536u, "3a09b29374031aaa3722932aff974a467b3bb201",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x100, 0x20 },
    { "82s126.1m", 0, 0x100, 0xa9cc86bfu, "bbcec0570aeceb582ff8238a4bc8546a23430081",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x0 },
    { "82s126.3m", 0, 0x100, 0x77245b66u, "0c4d0bee858b97632411c440bea6948a74759746",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x100 },
};

static const RomTrozo t_lizwiz[] = {
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1985", lizwiz, NULL, pac_maquina, 2, 1, 0, "Techstar (Sunn license)", "Lizard Wizard", 0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "2 mon = 1 créd", "1 mon = 1 créd", "1 mon = 2 créd", "Juego libre" };
static const uint8_t b0[] = { 0x01, 0x03, 0x02, 0x00 };
static const char *const v1[] = { "2", "3", "4", "5" };
static const uint8_t b1[] = { 0x0C, 0x08, 0x04, 0x00 };
static const char *const v2[] = { "75000", "100000", "125000", "150000" };
static const uint8_t b2[] = { 0x30, 0x20, 0x10, 0x00 };
static const char *const v3[] = { "Normal", "Difícil" };
static const uint8_t b3[] = { 0x40, 0x00 };

static const ArcadeDip dips0[] = {
    { "monedas", "Monedas", 0, 0x03, 0x03, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "vidas", "Vidas", 0, 0x0C, 0x08, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "vida_extra", "Vida extra", 0, 0x30, 0x30, 0, 0x00, 0x00, ROM_N(b2), v2, b2 },
    { "dificultad", "Dificultad", 0, 0x40, 0x40, 0, 0x00, 0x00, ROM_N(b3), v3, b3 },
};

static const ArcadeDips dips[] = {
    { "lizwiz", dips0, ROM_N(dips0) },
};
static const char *const bancos[] = { "DSW1" };

const ArcadeSets pac_roms = { "lizwiz", sets, 1, comunes, ROM_N(comunes), bancos, ROM_N(bancos), dips, ROM_N(dips) };
