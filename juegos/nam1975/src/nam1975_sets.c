/*
 * Tabla de sets de nam1975. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/nam1975/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "neogeo_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "neogeo/sp-s2.sp1", 0, 0x20000, 0x9036d879u, "4f5ed7105b7128794654ce82b51723e16e389543",
      NG_REG_BIOS, ROM_INTERCAMBIO, 0, 0x0, 0x20000, 0x0 },
    { "001-p1.p1", 0, 0x80000, 0xcc9fc951u, "92f4e6ddeeb825077d92dbb70b50afea985f15c0",
      NG_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x0 },
    { "001-s1.s1", 0, 0x20000, 0x7988ba51u, "bc2f661f381b06b34ac2fa215dd5689d3bf84832",
      NG_REG_FIJA, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "neogeo/sfix.sfix", 0, 0x20000, 0xc2ea0cfdu, "fd4a618cdcdbf849374f0a50dd8efe9dbab706c3",
      NG_REG_FIJA_BIOS, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "neogeo/000-lo.lo", 0, 0x20000, 0x5a86cff2u, "5992277debadeb64d1c1c64b0a92d9293eaf7e4a",
      NG_REG_ZOOM, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "neogeo/sm1.sm1", 0, 0x20000, 0x94416d67u, "42f9d7ddd6c0931fd64226a60dc73602b2819dcf",
      NG_REG_SM1, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "001-m1.m1", 0, 0x40000, 0xba874463u, "a83514f4b20301f84a98699900e2593f1c1b8846",
      NG_REG_M1, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "001-m1.m1", 0, 0x40000, 0xba874463u, "a83514f4b20301f84a98699900e2593f1c1b8846",
      NG_REG_M1, ROM_LINEAL, 0, 0x0, 0x40000, 0x10000 },
    { "001-v11.v11", 0, 0x80000, 0xa7c3d5e5u, "e3efc86940f91c53b7724c4566cfc21ea1a7a465",
      NG_REG_ADPCM_A, ROM_LINEAL, 0, 0x0, 0x80000, 0x0 },
    { "001-v21.v21", 0, 0x80000, 0x55e670b3u, "a047049646a90b6db2d1882264df9256aa5a85e5",
      NG_REG_ADPCM_B, ROM_LINEAL, 0, 0x0, 0x80000, 0x0 },
    { "001-v22.v22", 0, 0x80000, 0xab0d8368u, "404114db9f3295929080b87a5d0106b40da6223a",
      NG_REG_ADPCM_B, ROM_LINEAL, 0, 0x0, 0x80000, 0x80000 },
    { "001-v23.v23", 0, 0x80000, 0xdf468e28u, "4e5d4a709a4737a87bba4083aeb788f657862f1a",
      NG_REG_ADPCM_B, ROM_LINEAL, 0, 0x0, 0x80000, 0x100000 },
    { "001-c1.c1", 0, 0x80000, 0x32ea98e1u, "c2fb3fb7dd14523a4b4b7fbdb81f44cb4cc48239",
      NG_REG_SPRITES, ROM_BYTE, 0, 0x0, 0x80000, 0x0 },
    { "001-c2.c2", 0, 0x80000, 0xcbc4064cu, "224c970fd060d841fd430c946ef609bb57b6d78c",
      NG_REG_SPRITES, ROM_BYTE, 0, 0x0, 0x80000, 0x1 },
    { "001-c3.c3", 0, 0x80000, 0x0151054cu, "f24fb501a7845f64833f4e5a461bcf9dc3262557",
      NG_REG_SPRITES, ROM_BYTE, 0, 0x0, 0x80000, 0x100000 },
    { "001-c4.c4", 0, 0x80000, 0x0a32570du, "f108446ec7844fde25f7a4ab454f76d384bf5e52",
      NG_REG_SPRITES, ROM_BYTE, 0, 0x0, 0x80000, 0x100001 },
    { "001-c5.c5", 0, 0x80000, 0x90b74cc2u, "89898da36db259180e5261ed45eafc99ca13e504",
      NG_REG_SPRITES, ROM_BYTE, 0, 0x0, 0x80000, 0x200000 },
    { "001-c6.c6", 0, 0x80000, 0xe62bed58u, "d05b2903b212a51ee131e52c761b714cb787683e",
      NG_REG_SPRITES, ROM_BYTE, 0, 0x0, 0x80000, 0x200001 },
};

static const RomTrozo t_nam1975[] = {
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1990", nam1975, NULL, neogeo_maquina, 2, 4, 0, "SNK", "NAM-1975 (NGM-001 ~ NGH-001)", 0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "No", "Sí" };
static const uint8_t b0[] = { 0x01, 0x00 };
static const char *const v1[] = { "Normal", "VS Mode" };
static const uint8_t b1[] = { 0x02, 0x00 };
static const char *const v2[] = { "Joystick", "Mahjong Panel" };
static const uint8_t b2[] = { 0x04, 0x00 };
static const char *const v3[] = { "1", "2", "3", "4" };
static const uint8_t b3[] = { 0x18, 0x10, 0x08, 0x00 };
static const uint8_t b4[] = { 0x20, 0x00 };
static const uint8_t b5[] = { 0x40, 0x00 };
static const uint8_t b6[] = { 0x80, 0x00 };

static const ArcadeDip dips0[] = {
    { "setting_mode", "Setting Mode", 0, 0x01, 0x01, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "mueble", "Mueble", 0, 0x02, 0x02, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "controller", "Controller", 0, 0x04, 0x04, 0, 0x00, 0x00, ROM_N(b2), v2, b2 },
    { "comm_setting_cabinet_no", "COMM Setting (Cabinet No.)", 0, 0x18, 0x18, 0, 0x00, 0x00, ROM_N(b3), v3, b3 },
    { "comm_setting_link_enable", "COMM Setting (Link Enable)", 0, 0x20, 0x20, 0, 0x00, 0x00, ROM_N(b4), v0, b4 },
    { "juego_libre", "Juego libre", 0, 0x40, 0x40, 0, 0x00, 0x00, ROM_N(b5), v0, b5 },
    { "congelar_la_imagen", "Congelar la imagen", 0, 0x80, 0x80, 0, 0x00, 0x00, ROM_N(b6), v0, b6 },
};

static const ArcadeDips dips[] = {
    { "nam1975", dips0, ROM_N(dips0) },
};
static const char *const bancos[] = { "DSW" };

const ArcadeSets neogeo_roms = { "nam1975", sets, 1, comunes, ROM_N(comunes), bancos, ROM_N(bancos), dips, ROM_N(dips) };
