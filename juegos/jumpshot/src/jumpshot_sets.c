/*
 * Tabla de sets de jumpshot. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/jumpshot/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "pac_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "5e", 0, 0x1000, 0xd9fa90f5u, "3c37fe077a77baa802230dddbc4bb2c05985d2bb",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "5f", 0, 0x1000, 0x2ec711c1u, "fcc3169f48eb7d4af533ad0169701e4230ff5a1f",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "prom.7f", 0, 0x20, 0x872b42f3u, "bbcd392ba3d2a5715e92fa0f7a7cf1e7e6e655a2",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x20, 0x0 },
    { "prom.4a", 0, 0x100, 0x0399f39fu, "e98f08da4666cab44e01acb760a1bd2fc858bc0d",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x100, 0x20 },
    { "82s126.1m", 0, 0x100, 0xa9cc86bfu, "bbcec0570aeceb582ff8238a4bc8546a23430081",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x0 },
    { "82s126.3m", 0, 0x100, 0x77245b66u, "0c4d0bee858b97632411c440bea6948a74759746",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x100 },
};

static const RomTrozo t_jumpshot[] = {
    { "6e", 0, 0x1000, 0xf00def9au, "465a7f368e61a1e6614d6eab0fa2c6319920eaa5",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "6f", 0, 0x1000, 0xf70deae2u, "a8a8369e865b62cb9ed66d3de2396c6a5fced549",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "6h", 0, 0x1000, 0x894d6f68u, "8693ffc29587cdd1be0b42cede53f8f450a2c7fa",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "6j", 0, 0x1000, 0xf15a108au, "db5c8394f688c6f889cadddeeae4fbca63c29a4c",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
};

static const RomTrozo t_jumpshotp[] = {
    { "js6e.bin", 0, 0x1000, 0xacc5e15eu, "c9516f2d0862b29a3efe19eb13ab68decd670ca8",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "js6f.bin", 0, 0x1000, 0x62b48ba4u, "a17d8ca68de6116822cf4eff70eada04a3fbb4c3",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "js6h.bin", 0, 0x1000, 0x7c9b5e30u, "44c7694b8bd774550ec865d133f5660b90350428",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "js6j.bin", 0, 0x1000, 0x9f0c39f6u, "8714c9b0853206ec5d79155b4310195b46fafbf6",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1985", jumpshot,  NULL,       pac_maquina, 2, 1, 0, "Bally Midway", "Jump Shot",                    0),
    GAME("1985", jumpshotp, "jumpshot", pac_maquina, 2, 1, 0, "Bally Midway", "Jump Shot Engineering Sample", 0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "2 minutos", "3 minutos", "4 minutos" };
static const uint8_t b0[] = { 0x02, 0x03, 0x01 };
static const char *const v1[] = { "Más clara", "Más oscura" };
static const uint8_t b1[] = { 0x04, 0x00 };
static const uint8_t b2[] = { 0x08, 0x00 };
static const char *const v2[] = { "No", "Sí" };
static const uint8_t b3[] = { 0x10, 0x00 };
static const char *const v3[] = { "1 créd", "2 créd" };
static const uint8_t b4[] = { 0x20, 0x00 };
static const char *const v4[] = { "Corto", "Medio", "Largo" };

static const ArcadeDip dips0[] = {
    { "tiempo", "Tiempo", 0, 0x03, 0x01, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "piel_del_jugador_1", "Piel del jugador 1", 0, 0x04, 0x04, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "piel_del_jugador_2", "Piel del jugador 2", 0, 0x08, 0x08, 0, 0x00, 0x00, ROM_N(b2), v1, b2 },
    { "juego_libre", "Juego libre", 0, 0x10, 0x10, 0, 0x00, 0x00, ROM_N(b3), v2, b3 },
    { "duelo", "Duelo", 0, 0x20, 0x00, 0, 0x00, 0x00, ROM_N(b4), v3, b4 },
};

static const ArcadeDip dips1[] = {
    { "limite_de_tiempo", "Límite de tiempo", 0, 0x03, 0x01, 0, 0x00, 0x00, ROM_N(b0), v4, b0 },
    { "piel_de_los_dos", "Piel de los dos", 0, 0x08, 0x08, 0, 0x00, 0x00, ROM_N(b2), v1, b2 },
    { "juego_libre", "Juego libre", 0, 0x10, 0x10, 0, 0x00, 0x00, ROM_N(b3), v2, b3 },
    { "duelo", "Duelo", 0, 0x20, 0x00, 0, 0x00, 0x00, ROM_N(b4), v3, b4 },
};

static const ArcadeDips dips[] = {
    { "jumpshot", dips0, ROM_N(dips0) },
    { "jumpshotp", dips1, ROM_N(dips1) },
};
static const char *const bancos[] = { "DSW1" };

const ArcadeSets pac_roms = { "jumpshot", sets, 2, comunes, ROM_N(comunes), bancos, ROM_N(bancos), dips, ROM_N(dips) };
