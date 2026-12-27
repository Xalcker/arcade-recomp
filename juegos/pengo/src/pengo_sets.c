/*
 * Tabla de sets de pengo. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/pengo/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "pengo_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "epr-1640.ic92", 0, 0x2000, 0xd7eec6cdu, "e542bcc28f292be9a0a29d949de726e0b55e654a",
      PENGO_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "epr-1640.ic92", 0, 0x2000, 0xd7eec6cdu, "e542bcc28f292be9a0a29d949de726e0b55e654a",
      PENGO_REG_GFX, ROM_LINEAL, 0, 0x1000, 0x1000, 0x2000 },
    { "epr-1695.ic105", 0, 0x2000, 0x5bfd26e9u, "bdec535e486b43a8f5550334beff423eeace10b2",
      PENGO_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "epr-1695.ic105", 0, 0x2000, 0x5bfd26e9u, "bdec535e486b43a8f5550334beff423eeace10b2",
      PENGO_REG_GFX, ROM_LINEAL, 0, 0x1000, 0x1000, 0x3000 },
    { "pr1633.ic78", 0, 0x20, 0x3a5844ecu, "680eab0e1204c9b74adc11588461651b474021bb",
      PENGO_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x20, 0x0 },
    { "pr1634.ic88", 0, 0x400, 0x766b139bu, "3fcd66610fcaee814953a115bf5e04788923181f",
      PENGO_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x400, 0x20 },
    { "pr1635.ic51", 0, 0x100, 0xc29dea27u, "563c9770028fe39188e62630711589d6ed242a66",
      PENGO_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x0 },
    { "pr1636.ic70", 0, 0x100, 0x77245b66u, "0c4d0bee858b97632411c440bea6948a74759746",
      PENGO_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x100 },
};

static const RomTrozo t_pengo[] = {
    { "epr-5128.ic8", 0, 0x1000, 0x3dfeb20eu, "a387b72501da77bf38b58619d2099083a0463e1f",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "epr-5129.ic7", 0, 0x1000, 0x1db341bdu, "d1c66bb9cf479e6960dbcd35c820097a81eaa555",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "epr-5130.ic15", 0, 0x1000, 0x7c2842d5u, "a8a568da68babd0ccb9f2cee4182fc01c3138494",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "epr-5131a.ic14", 0, 0x1000, 0x6e3c1f2fu, "2ee821b0f6e0f3cfeae7f5ff25a6e9bd977efce0",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
    { "epr-5132.ic21", 0, 0x1000, 0x95f354ffu, "fdebc68a6d87f8ecdf52a57a34ae5ae844a13510",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x4000 },
    { "epr-5133.ic20", 0, 0x1000, 0x0fdb04b8u, "ed814d58318c1055e475ff678609d189727bf9b4",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x5000 },
    { "epr-5134.ic32", 0, 0x1000, 0xe5920728u, "0ac5ffdad7bdcb32e630b9582e1b1aaece5198c9",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x6000 },
    { "epr-5135a.ic31", 0, 0x1000, 0x13de47edu, "332b484d47c9921ed93432755bb2d7a9d4628939",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x7000 },
};

static const RomTrozo t_pengoj[] = {
    { "epr-5120.ic8", 0, 0x1000, 0xf01afb60u, "1db732a17a9f79f8f1751f80c77889142928e41b",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "epr-5121.ic7", 0, 0x1000, 0x2eb38353u, "d351347f93a3ed01c8b5274ec19352dd611a8dd4",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "epr-5122.ic15", 0, 0x1000, 0xc33400d7u, "7b9617d22a9de8d3658abe34b5d2171ce37acc39",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "epr-5123.ic14", 0, 0x1000, 0x6a85c6a2u, "444acc08607c892bb20b3a02753169addf5b11de",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
    { "epr-5124.ic21", "epr-5132.ic21", 0x1000, 0x95f354ffu, "fdebc68a6d87f8ecdf52a57a34ae5ae844a13510",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x4000 },
    { "epr-5125.ic20", 0, 0x1000, 0x1a42310fu, "fef20385299a709ee17ed16510ac5702bd5cc257",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x5000 },
    { "epr-5126.ic32", "epr-5134.ic32", 0x1000, 0xe5920728u, "0ac5ffdad7bdcb32e630b9582e1b1aaece5198c9",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x6000 },
    { "epr-5127.ic31", 0, 0x1000, 0xa7d3d1d6u, "20e4353208c3803d8879b25f821ea617e9a19cc4",
      PENGO_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x7000 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1982", pengo,  NULL,    pengo_maquina, 2, 1, 0, "Sega", "Pengo (World, not encrypted, rev A)", 0),
    GAME("1982", pengoj, "pengo", pengo_maquina, 2, 1, 0, "Sega", "Pengo (Japan, not encrypted)",        0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "30000", "50000" };
static const uint8_t b0[] = { 0x00, 0x01 };
static const char *const v1[] = { "No", "Sí" };
static const uint8_t b1[] = { 0x02, 0x00 };
static const char *const v2[] = { "Vertical", "Mesa" };
static const uint8_t b2[] = { 0x00, 0x04 };
static const char *const v3[] = { "2", "3", "4", "5" };
static const uint8_t b3[] = { 0x18, 0x10, 0x08, 0x00 };
static const char *const v4[] = { "Fácil", "Media", "Difícil", "Muy difícil" };
static const uint8_t b4[] = { 0xC0, 0x80, 0x40, 0x00 };
static const char *const v5[] = { "4 mon = 1 créd", "3 mon = 1 créd", "2 mon = 1 créd", "2 = 1 créd, 5 = 3", "2 = 1 créd, 4 = 3", "1 mon = 1 créd", "1 = 1 créd, 5 = 6", "1 = 1 créd, 4 = 5", "1 = 1 créd, 2 = 3", "1 mon = 2 créd", "1 = 2 créd, 5 = 11", "1 = 2 créd, 4 = 9", "1 mon = 3 créd", "1 mon = 4 créd", "1 mon = 5 créd", "1 mon = 6 créd" };
static const uint8_t b5[] = { 0x00, 0x08, 0x04, 0x09, 0x05, 0x0C, 0x0D, 0x03, 0x0B, 0x02, 0x07, 0x0F, 0x0A, 0x06, 0x0E, 0x01 };
static const uint8_t b6[] = { 0x00, 0x80, 0x40, 0x90, 0x50, 0xC0, 0xD0, 0x30, 0xB0, 0x20, 0x70, 0xF0, 0xA0, 0x60, 0xE0, 0x10 };

static const ArcadeDip dips0[] = {
    { "vida_extra", "Vida extra", 0, 0x01, 0x00, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "sonido_en_atraccion", "Sonido en atracción", 0, 0x02, 0x00, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "mueble", "Mueble", 0, 0x04, 0x00, 0, 0x00, 0x00, ROM_N(b2), v2, b2 },
    { "vidas", "Vidas", 0, 0x18, 0x10, 0, 0x00, 0x00, ROM_N(b3), v3, b3 },
    { "dificultad", "Dificultad", 0, 0xC0, 0x80, 0, 0x00, 0x00, ROM_N(b4), v4, b4 },
    { "monedas_a", "Monedas A", 1, 0x0F, 0x0C, 0, 0x00, 0x00, ROM_N(b5), v5, b5 },
    { "monedas_b", "Monedas B", 1, 0xF0, 0xC0, 0, 0x00, 0x00, ROM_N(b6), v5, b6 },
};

static const ArcadeDips dips[] = {
    { "pengo pengoj", dips0, ROM_N(dips0) },
};
static const char *const bancos[] = { "DSW1", "DSW2" };

const ArcadeSets pengo_roms = { "pengo", sets, 2, comunes, ROM_N(comunes), bancos, ROM_N(bancos), dips, ROM_N(dips) };
