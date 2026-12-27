/*
 * Tabla de sets de unsquad. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/unsquad/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "cps1_load.h"

static const RomTrozo t_unsquad[] = {
    { "aru_30.11f", 0, 0x20000, 0x24d8f88du, "9c39aa1140e92307d6d9c0ca198003282bf78c78",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "aru_35.11h", 0, 0x20000, 0x8b954b59u, "33114f1417d48f60c6da3e14a094be7c0f0fd979",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "aru_31.12f", 0, 0x20000, 0x33e9694bu, "90db3052ac2ff859ede8473dd13e0f5be148590c",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "aru_36.12h", 0, 0x20000, 0x7cc8fb9eu, "f70118d1a368fd4795d9953c55d283305d1f9630",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "ar-32m.8h", 0, 0x80000, 0xae1d7fb0u, "bb51e77574db5e2d807c4ca8e85a5d9661f5d3b3",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "ar-5m.7a", 0, 0x80000, 0xbf4575d8u, "1b268e1698be8ff9c16f80f7b9081b6be9f72601",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "ar-7m.9a", 0, 0x80000, 0xa02945f4u, "ff35cdbd6c1e43b16a906f68e416559cb3d5746b",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "ar-1m.3a", 0, 0x80000, 0x5965ca8du, "49abf80fc012a7f73306139a2871aeac7fd6a3d0",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "ar-3m.5a", 0, 0x80000, 0xac6db17du, "78eef9ba6a392859f70467f6d7cb5aa91964abed",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "ar_09.12b", 0, 0x10000, 0xf3dd1367u, "09eef72e862ac6b1a5cce5a45938b45bf4e456ad",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "ar_09.12b", 0, 0x10000, 0xf3dd1367u, "09eef72e862ac6b1a5cce5a45938b45bf4e456ad",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "aru_18.11c", 0, 0x20000, 0x584b43a9u, "7820815c8c67d484baf2fdad7e55d8c14b98b860",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
};

static const RomTrozo t_area88[] = {
    { "ar_36.12f", 0, 0x20000, 0x65030392u, "d9dea5cfde28345716b0e519ee033c475be0454b",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "ar_42.12h", 0, 0x20000, 0xc48170deu, "e968522dbdd217dd8e4cd6aaeaef801c63488c1d",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "ar_37.13f", "aru_31.12f", 0x20000, 0x33e9694bu, "90db3052ac2ff859ede8473dd13e0f5be148590c",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "ar_43.13h", "aru_36.12h", 0x20000, 0x7cc8fb9eu, "f70118d1a368fd4795d9953c55d283305d1f9630",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "ar_34.10f", 0, 0x20000, 0xf6e80386u, "462c1e9981b733df03e4d084df2d1fc58cf2022c",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "ar_40.10h", 0, 0x20000, 0xbe36c145u, "9ada7ac7361ff8871e2ae61f75e4e5d98936cdc3",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "ar_35.11f", 0, 0x20000, 0x86d98ff3u, "18137974fb7812b45f0d93e584ed14d0af2e6a3e",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0xc0000 },
    { "ar_41.11h", 0, 0x20000, 0x758893d3u, "1245bfd35b0f12bd701cd28c9ce2e85e166a4de2",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0xc0001 },
    { "ar_09.4b", 0, 0x20000, 0xdb9376f8u, "501fc5543c66509f8fc1075c128fb01606ced2ad",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x0 },
    { "ar_01.4a", 0, 0x20000, 0x392151b4u, "ba3c69d852f750b43d8b4b2b58fcb7977cc0e5de",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x1 },
    { "ar_13.9b", 0, 0x20000, 0x81436481u, "85ceba63382959f7084bacb6aedcef80ddd8ad6b",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x2 },
    { "ar_05.9a", 0, 0x20000, 0xe246ed9fu, "aaaad5c81bf7c4ec4b2339fd8f0364096c86e903",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x3 },
    { "ar_24.5e", 0, 0x20000, 0x9cd6e2a3u, "186e756af496b0fb5b65cf7a106fe32c78d542c9",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x4 },
    { "ar_17.5c", 0, 0x20000, 0x0b8e0df4u, "ac8ab79e7237b72df9f42292a0c58aa56effe3a1",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x5 },
    { "ar_38.8h", 0, 0x20000, 0x8b9e75b9u, "eeeaa8f84167f7e8127b90318f052fe5e00c36ac",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x6 },
    { "ar_32.8f", 0, 0x20000, 0xdb6acdcfu, "5842e29a0e29b4869b2c34a5f47f64c1a1f4609a",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x7 },
    { "ar_10.5b", 0, 0x20000, 0x4219b622u, "ecfc47687b466893b9c8587224830d600c754d17",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100000 },
    { "ar_02.5a", 0, 0x20000, 0xbac5dec5u, "e69f5c4e5c07db46f088d3eabfd394e7d639fea0",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100001 },
    { "ar_14.10b", 0, 0x20000, 0xe6bae179u, "31af958dedce5fcc1a7c159f96af4a3a1a4651fb",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100002 },
    { "ar_06.10a", 0, 0x20000, 0xc8f04223u, "c96eba0ce53e8505668dc646344e5b2456d60546",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100003 },
    { "ar_25.7e", 0, 0x20000, 0x15ccf981u, "2dd7a2d573089aa70b33586d6d9e6b8d816bd28e",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100004 },
    { "ar_18.7c", 0, 0x20000, 0x9336db6au, "1704d6f0de08ed283c26ee0bcbb82a838060fe70",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100005 },
    { "ar_39.9h", 0, 0x20000, 0x9b8e1363u, "f830834305248446235cc6b17b17f7f0dd6baa03",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100006 },
    { "ar_33.9f", 0, 0x20000, 0x3968f4b5u, "42722c61c4b514b15f1594fdad688375e2c51e71",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100007 },
    { "ar_23.13c", "ar_09.12b", 0x10000, 0xf3dd1367u, "09eef72e862ac6b1a5cce5a45938b45bf4e456ad",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "ar_23.13c", "ar_09.12b", 0x10000, 0xf3dd1367u, "09eef72e862ac6b1a5cce5a45938b45bf4e456ad",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "ar_30.12e", "aru_18.11c", 0x20000, 0x584b43a9u, "7820815c8c67d484baf2fdad7e55d8c14b98b860",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1989", unsquad, NULL,      cps1_10mhz, 2, 3, 0, "Capcom", "U.N. Squadron (USA)", 0),
    GAME("1989", area88,  "unsquad", cps1_10mhz, 2, 3, 0, "Capcom", "Area 88 (Japan)",     0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "4 mon = 1 créd", "3 mon = 1 créd", "2 mon = 1 créd", "2 = 1 créd, sigue 1", "1 mon = 1 créd", "1 mon = 2 créd", "1 mon = 3 créd", "1 mon = 4 créd" };
static const uint8_t b0[] = { 0x01, 0x02, 0x03, 0x00, 0x07, 0x06, 0x05, 0x04 };
static const uint8_t b1[] = { 0x08, 0x10, 0x18, 0x00, 0x38, 0x30, 0x28, 0x20 };
static const char *const v1[] = { "0 (fácil)", "1", "2", "3 (normal)", "4", "5", "6", "7 (difícil)" };
static const uint8_t b2[] = { 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01, 0x00 };
static const char *const v2[] = { "Pequeño", "Normal", "Grande", "Muy grande" };
static const uint8_t b3[] = { 0x10, 0x18, 0x08, 0x00 };
static const char *const v3[] = { "No", "Sí" };
static const uint8_t b4[] = { 0x04, 0x00 };
static const uint8_t b5[] = { 0x08, 0x00 };
static const uint8_t b6[] = { 0x10, 0x00 };
static const uint8_t b7[] = { 0x20, 0x00 };
static const uint8_t b8[] = { 0x40, 0x00 };
static const char *const v4[] = { "Juego", "Prueba" };
static const uint8_t b9[] = { 0x80, 0x00 };

static const ArcadeDip dips0[] = {
    { "monedas_a", "Monedas A", 0, 0x07, 0x07, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "monedas_b", "Monedas B", 0, 0x38, 0x38, 0, 0x00, 0x00, ROM_N(b1), v0, b1 },
    { "dificultad", "Dificultad", 1, 0x07, 0x04, 0, 0x00, 0x00, ROM_N(b2), v1, b2 },
    { "dano", "Daño", 1, 0x18, 0x18, 0, 0x00, 0x00, ROM_N(b3), v2, b3 },
    { "juego_libre", "Juego libre", 2, 0x04, 0x04, 0, 0x00, 0x00, ROM_N(b4), v3, b4 },
    { "congelar_la_imagen", "Congelar la imagen", 2, 0x08, 0x08, 0, 0x00, 0x00, ROM_N(b5), v3, b5 },
    { "pantalla_volteada", "Pantalla volteada", 2, 0x10, 0x10, 0, 0x00, 0x00, ROM_N(b6), v3, b6 },
    { "sonido_en_atraccion", "Sonido en atracción", 2, 0x20, 0x00, 0, 0x00, 0x00, ROM_N(b7), v3, b7 },
    { "se_puede_continuar", "Se puede continuar", 2, 0x40, 0x00, 0, 0x00, 0x00, ROM_N(b8), v3, b8 },
    { "modo", "Modo", 2, 0x80, 0x80, 0, 0x00, 0x00, ROM_N(b9), v4, b9 },
};

static const ArcadeDips dips[] = {
    { "unsquad area88", dips0, ROM_N(dips0) },
};
static const char *const bancos[] = { "DSWA", "DSWB", "DSWC" };

const ArcadeSets cps1_roms = { "unsquad", sets, 2, NULL, 0, bancos, ROM_N(bancos), dips, ROM_N(dips) };
