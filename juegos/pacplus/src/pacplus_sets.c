/*
 * Tabla de sets de pacplus. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/pacplus/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "pac_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "pacplus.6e", 0, 0x1000, 0xd611ef68u, "8531c54ca6b0de0ea4ccc34e0e801ba9847e75bc",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "pacplus.6f", 0, 0x1000, 0xc7207556u, "8ba97215bdb75f0e70eb8d3223847efe4dc4fb48",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "pacplus.6h", 0, 0x1000, 0xae379430u, "4e8613d51a80cf106f883db79685e1e22541da45",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "pacplus.6j", 0, 0x1000, 0x5a6dff7bu, "b956ae5d66683aab74b90469ad36b5bb361d677e",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
    { "pacplus.5e", 0, 0x1000, 0x022c35dau, "57d7d723c7b029e3415801f4ce83469ec97bb8a1",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "pacplus.5f", 0, 0x1000, 0x4de65cddu, "9c0699204484be819b77f0b212c792fe9e9fae5d",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "pacplus.7f", 0, 0x20, 0x063dd53au, "2e43b46ec3b101d1babab87cdaddfa944116ec06",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x20, 0x0 },
    { "pacplus.4a", 0, 0x100, 0xe271a166u, "cf006536215a7a1d488eebc1d8a2e2a8134ce1a6",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x100, 0x20 },
    { "82s126.1m", 0, 0x100, 0xa9cc86bfu, "bbcec0570aeceb582ff8238a4bc8546a23430081",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x0 },
    { "82s126.3m", 0, 0x100, 0x77245b66u, "0c4d0bee858b97632411c440bea6948a74759746",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x100 },
};

static const RomTrozo t_pacplus[] = {
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1982", pacplus, NULL, pac_maquina, 2, 0, 0, "Namco (Midway license)", "Pac-Man Plus", 0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "2 mon = 1 créd", "1 mon = 1 créd", "1 mon = 2 créd", "Juego libre" };
static const uint8_t b0[] = { 0x03, 0x01, 0x02, 0x00 };
static const char *const v1[] = { "1", "2", "3", "5" };
static const uint8_t b1[] = { 0x00, 0x04, 0x08, 0x0C };
static const char *const v2[] = { "10000", "15000", "20000", "Ninguna" };
static const uint8_t b2[] = { 0x00, 0x10, 0x20, 0x30 };

static const ArcadeDip dips0[] = {
    { "monedas", "Monedas", 0, 0x03, 0x01, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "vidas", "Vidas", 0, 0x0C, 0x08, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "vida_extra", "Vida extra", 0, 0x30, 0x00, 0, 0x00, 0x00, ROM_N(b2), v2, b2 },
};

static const ArcadeDips dips[] = {
    { "pacplus", dips0, ROM_N(dips0) },
};
static const char *const bancos[] = { "DSW1" };

const ArcadeSets pac_roms = { "pacplus", sets, 1, comunes, ROM_N(comunes), bancos, ROM_N(bancos), dips, ROM_N(dips) };
