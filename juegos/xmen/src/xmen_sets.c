/*
 * Tabla de sets de xmen. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/xmen/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "xmen_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "065-a02.9d", 0, 0x40000, 0xb31dc44cu, "4bdac05826b4d6d4fe46686ede5190e2f73eefc5",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x80000 },
    { "065-a03.9f", 0, 0x40000, 0x13842fe6u, "b61f094eb94336edb8708d3437ead9b853b2d6e6",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x80001 },
    { "065-a01.6f", 0, 0x20000, 0x147d3a4du, "a14409fe991e803b9e7812303e3a9ebd857d8b01",
      XM_REG_Z80, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "065-a08.15l", 0, 0x100000, 0x6b649acau, "2595f314517738e8614facf578cc951a6c36a180",
      XM_REG_TILES, ROM_PALABRA32, 0, 0x0, 0x100000, 0x0 },
    { "065-a07.16l", 0, 0x100000, 0xc5dc8fc4u, "9887cb002c8b72be7ce933cb397f00cdc5506c8c",
      XM_REG_TILES, ROM_PALABRA32, 0, 0x0, 0x100000, 0x2 },
    { "065-a09.2h", 0, 0x100000, 0xea05d52fu, "7f2c14f907355856fb94e3a67b73aa1919776835",
      XM_REG_SPRITES, ROM_PALABRA64, 0, 0x0, 0x100000, 0x0 },
    { "065-a10.2l", 0, 0x100000, 0x96b91802u, "641943557b59b91f0edd49ec8a73cef7d9268b32",
      XM_REG_SPRITES, ROM_PALABRA64, 0, 0x0, 0x100000, 0x2 },
    { "065-a12.1h", 0, 0x100000, 0x321ed07au, "5b00ed676daeea974bdce6701667cfe573099dad",
      XM_REG_SPRITES, ROM_PALABRA64, 0, 0x0, 0x100000, 0x4 },
    { "065-a11.1l", 0, 0x100000, 0x46da948eu, "168ac9178ee5bad5931557fb549e1237971d7839",
      XM_REG_SPRITES, ROM_PALABRA64, 0, 0x0, 0x100000, 0x6 },
    { "065-a06.1f", 0, 0x200000, 0x5adbcee0u, "435feda697193bc51db80eba46be474cbbc1de4b",
      XM_REG_PCM, ROM_LINEAL, 0, 0x0, 0x200000, 0x0 },
};

static const RomTrozo t_xmen[] = {
    { "065-eba04.10d", 0, 0x20000, 0x3588c5ecu, "7966e7259038468845dafd19e5f7fc576c2901fa",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "065-eba05.10f", 0, 0x20000, 0x79ce32f8u, "1a21b38d4a82103d78e246aca68ed3e4afaf60f3",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "xmen_eba.nv", 0, 0x80, 0x37f8e77au, "0b92caba33486c6fd104806aa96f735743bb2221",
      XM_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_xmen2pa[] = {
    { "065-aaa04.10d", 0, 0x20000, 0x7f8b27c2u, "052db1f47671564a440544a41fc397a19d1aff3a",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "065-aaa05.10f", 0, 0x20000, 0x841ed636u, "33f96022ce3dae9b49eb51fd4e8f7387a1777002",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "xmen_aaa.nv", 0, 0x80, 0x750fd447u, "27884c1ceb0b5174f7d06e1e06bbbd6d6c5b47e7",
      XM_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_xmen2pe[] = {
    { "065-eaa04.10d", 0, 0x20000, 0x502861e7u, "f96aab2d2006703065de5bd7e341f929d04f5f60",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "065-eaa05.10f", 0, 0x20000, 0xca6071bfu, "454ddc3b598389e960e87e577a01a7de71d1f591",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "xmen_eaa.nv", 0, 0x80, 0x1cbcb653u, "a86b4ad34ccbd868662ff8c61eb21ec07e8bf8b1",
      XM_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_xmen2pj[] = {
    { "065-jaa04.10d", 0, 0x20000, 0x66746339u, "8cc5f5deb4178b0444ffc5974940a30cb003114e",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "065-jaa05.10f", 0, 0x20000, 0x1215b706u, "b746dedab9c509b5cd941f0f4ddd3709e8a58cce",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "xmen_jaa.nv", 0, 0x80, 0x849a9e19u, "bd335a2d33bf4433de4fd57b8108b216eb3a2cf1",
      XM_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_xmen2pu[] = {
    { "065-uab04.10d", 0, 0x20000, 0xff003db1u, "b8aeb98dc0a38f0bda152d893fb60679bbdbadb3",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "065-uab05.10f", 0, 0x20000, 0x4e99a943u, "66b47de497a116b2002cc5496c1a3f4173a55bc5",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "xmen_uab.nv", 0, 0x80, 0x79b76593u, "f9921a2963f249fa341bfb57cc9e213e2efed9b9",
      XM_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_xmena[] = {
    { "065-aea04.10d", 0, 0x20000, 0x0e8d2e98u, "f58613bd8719566ae04d4b5f03864524a7c86a65",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "065-aea05.10f", 0, 0x20000, 0x0b742a4eu, "ed9c986261e72af7a80b44f9c2c576c265807e90",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "xmen_aea.nv", 0, 0x80, 0xd73d4f20u, "b39906eb59ecf8f1e8141b467021e0a581186d47",
      XM_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_xmenaa[] = {
    { "065-ada04.10d", 0, 0x20000, 0xb8276624u, "5b601393faa4bf578d84b590eb2360ad400368a5",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "065-ada05.10f", 0, 0x20000, 0xc68582adu, "d2ca23cc0ad08e7f3d5c533f6fe43d4c215c114e",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "xmen_ada.nv", 0, 0x80, 0xa77a3891u, "84ec257790d5c1859ffcbc9371a72ea99d7f8928",
      XM_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_xmenj[] = {
    { "065-jba04.10d", 0, 0x20000, 0xd86cf5ebu, "8bf67eb6cdb7187142557c27b058282886984a61",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "065-jba05.10f", 0, 0x20000, 0xabbc8126u, "482a3c9be45b9d77460bd3df94e3c6cf285e63a2",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "xmen_jba.nv", 0, 0x80, 0x7439cea7u, "d34b8ed0549b0457362159098e5c86b1356e35d0",
      XM_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_xmenja[] = {
    { "065-jea04.10d", 0, 0x20000, 0x655a61d6u, "30a50b0a13205252d1cec6b6a6300e25c2f376c6",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "065-jea05.10f", 0, 0x20000, 0x7ea9fc84u, "767f957c0c2f6a2d938d9e37388a17a6bce01dd8",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "xmen_jea.nv", 0, 0x80, 0xdf5b6bc6u, "42fff0793bb1488bcdd69c39a8c5f58cdf39e1ff",
      XM_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_xmenu[] = {
    { "065-ubb04.10d", 0, 0x20000, 0xf896c93bu, "0bee89fe4d36a9b2ded864770198eb2df6903580",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "065-ubb05.10f", 0, 0x20000, 0xe02e5d64u, "9838c1cf9862db3ca70a23ef5f3c5883729c4e0c",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "xmen_ubb.nv", 0, 0x80, 0x52f334bau, "171c22b5ac41bcbbcfc31528cf49c096f6829a72",
      XM_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_xmenua[] = {
    { "065-ueb04.10d", 0, 0x20000, 0xeee4e7efu, "72fe588bc58c692e7f9891f3e89c7d6fcc28c480",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "065-ueb05.10f", 0, 0x20000, 0xc3b2ffdeu, "27b32429c8c35cf15d1e5437535c4c335eee2118",
      XM_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "xmen_ueb.nv", 0, 0x80, 0xdb85fef4u, "9387d2f4dbb3cb5cdf59d2304393ac50b3c12ebe",
      XM_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1992", xmen,    NULL,   xmen_maquina, 4, 3, 0, "Konami", "X-Men (4 Players ver EBA)", 0),
    GAME("1992", xmen2pa, "xmen", xmen_maquina, 2, 3, 0, "Konami", "X-Men (2 Players ver AAA)", 0),
    GAME("1992", xmen2pe, "xmen", xmen_maquina, 2, 3, 0, "Konami", "X-Men (2 Players ver EAA)", 0),
    GAME("1992", xmen2pj, "xmen", xmen_maquina, 2, 3, 0, "Konami", "X-Men (2 Players ver JAA)", 0),
    GAME("1992", xmen2pu, "xmen", xmen_maquina, 2, 3, 0, "Konami", "X-Men (2 Players ver UAB)", 0),
    GAME("1992", xmena,   "xmen", xmen_maquina, 4, 3, 0, "Konami", "X-Men (4 Players ver AEA)", 0),
    GAME("1992", xmenaa,  "xmen", xmen_maquina, 4, 3, 0, "Konami", "X-Men (4 Players ver ADA)", 0),
    GAME("1992", xmenj,   "xmen", xmen_maquina, 4, 3, 0, "Konami", "X-Men (4 Players ver JBA)", 0),
    GAME("1992", xmenja,  "xmen", xmen_maquina, 4, 3, 0, "Konami", "X-Men (4 Players ver JEA)", 0),
    GAME("1992", xmenu,   "xmen", xmen_maquina, 4, 3, 0, "Konami", "X-Men (4 Players ver UBB)", 0),
    GAME("1992", xmenua,  "xmen", xmen_maquina, 4, 3, 0, "Konami", "X-Men (4 Players ver UEB)", 0),
};

const ArcadeSets xmen_roms = { "xmen", sets, 11, comunes, ROM_N(comunes), NULL, 0, NULL, 0 };
