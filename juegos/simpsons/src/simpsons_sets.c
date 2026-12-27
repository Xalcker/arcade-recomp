/*
 * Tabla de sets de simpsons. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/simpsons/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "simpsons_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "072-b07.18h", 0, 0x80000, 0xba1ec910u, "0805ccb641271dea43185dc0365732260db1763d",
      SI_REG_TILES, ROM_PALABRA32, 0, 0x0, 0x80000, 0x0 },
    { "072-b06.16h", 0, 0x80000, 0xcf2bbcabu, "47afea47f9bc8cb5eb1c7b7fbafe954b3e749aeb",
      SI_REG_TILES, ROM_PALABRA32, 0, 0x0, 0x80000, 0x2 },
    { "072-b08.3n", 0, 0x100000, 0x7de500adu, "61b76b8f402e3bde1509679aaaa28ef08cafb0ab",
      SI_REG_SPRITES, ROM_PALABRA64, 0, 0x0, 0x100000, 0x0 },
    { "072-b09.8n", 0, 0x100000, 0xaa085093u, "925239d79bf607021d371263352618876f59c1f8",
      SI_REG_SPRITES, ROM_PALABRA64, 0, 0x0, 0x100000, 0x2 },
    { "072-b10.12n", 0, 0x100000, 0x577dbd53u, "e603e03e3dcba766074561faa92afafa5761953d",
      SI_REG_SPRITES, ROM_PALABRA64, 0, 0x0, 0x100000, 0x4 },
    { "072-b11.16l", 0, 0x100000, 0x55fab05du, "54db8559d71ed257de9a29c8808654eaea0df9e2",
      SI_REG_SPRITES, ROM_PALABRA64, 0, 0x0, 0x100000, 0x6 },
    { "072-d05.1f", 0, 0x100000, 0x1397a73bu, "369422c84cca5472967af54b8351e29fcd69f621",
      SI_REG_PCM, ROM_LINEAL, 0, 0x0, 0x100000, 0x0 },
    { "072-d04.1d", 0, 0x40000, 0x78778013u, "edbd6d83b0d1a20df39bb160b92395586fa3c32d",
      SI_REG_PCM, ROM_LINEAL, 0, 0x0, 0x40000, 0x100000 },
};

static const RomTrozo t_simpsons[] = {
    { "072-g02.16c", 0, 0x20000, 0x580ce1d6u, "5b07fb8e8041e1663980aa35d853fdc13b22dac5",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "072-g01.17c", 0, 0x20000, 0x9f843defu, "858432b59101b0577c5cec6ac0c7c20ab0780c9a",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
    { "072-j13.13c", 0, 0x20000, 0xaade2abdu, "10f178d5ed399b4866266e075d91ca3db26798f8",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x40000 },
    { "072-j12.15c", 0, 0x20000, 0x479e12f2u, "15a6cb12e68b4773a29ab463640a43f8e814de59",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x60000 },
    { "072-e03.6g", 0, 0x20000, 0x866b7a35u, "98905764eb4c7d968ccc17618a1f24ee12e33c0e",
      SI_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "072-e03.6g", 0, 0x20000, 0x866b7a35u, "98905764eb4c7d968ccc17618a1f24ee12e33c0e",
      SI_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x18000, 0x10000 },
    { "simpsons.12c.nv", 0, 0x80, 0xec3f0449u, "da35b98cd10bfabe9df3ede05462fabeb0e01ca9",
      SI_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_simpsons2p[] = {
    { "072-g02.16c", 0, 0x20000, 0x580ce1d6u, "5b07fb8e8041e1663980aa35d853fdc13b22dac5",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "072-p01.17c", 0, 0x20000, 0x07ceeaeau, "c18255ae1d578c2d53de80d6323cdf41cbe47b57",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
    { "072-013.13c", 0, 0x20000, 0x8781105au, "ef2f16f7a56d3715536511c674df4b3aab1be2bd",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x40000 },
    { "072-012.15c", 0, 0x20000, 0x244f9289u, "eeda7f5c7340cbd1a1cd576af48cd5d1a629914a",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x60000 },
    { "072-g03.6g", 0, 0x20000, 0x76c1850cu, "9047c6b26c4e33c74eb7400a807d3d9f206f7bbe",
      SI_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "072-g03.6g", 0, 0x20000, 0x76c1850cu, "9047c6b26c4e33c74eb7400a807d3d9f206f7bbe",
      SI_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x18000, 0x10000 },
    { "simpsons2p.12c.nv", 0, 0x80, 0xfbac4e30u, "d3ff3a392550d9b06400b9292a44bdac7ba5c801",
      SI_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_simpsons2p2[] = {
    { "072-g02.16c", 0, 0x20000, 0x580ce1d6u, "5b07fb8e8041e1663980aa35d853fdc13b22dac5",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "072-p01.17c", 0, 0x20000, 0x07ceeaeau, "c18255ae1d578c2d53de80d6323cdf41cbe47b57",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
    { "072-_13.13c", 0, 0x20000, 0x54e6df66u, "1b83ae56cf1deb51b04880fa421f06568c938a99",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x40000 },
    { "072-_12.15c", 0, 0x20000, 0x96636225u, "5de95606e5c9337f18bc42f4df791cacafa20399",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x60000 },
    { "072-g03.6g", 0, 0x20000, 0x76c1850cu, "9047c6b26c4e33c74eb7400a807d3d9f206f7bbe",
      SI_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "072-g03.6g", 0, 0x20000, 0x76c1850cu, "9047c6b26c4e33c74eb7400a807d3d9f206f7bbe",
      SI_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x18000, 0x10000 },
    { "simpsons2p2.12c.nv", 0, 0x80, 0xfbac4e30u, "d3ff3a392550d9b06400b9292a44bdac7ba5c801",
      SI_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_simpsons2p3[] = {
    { "072-g02.16c", 0, 0x20000, 0x580ce1d6u, "5b07fb8e8041e1663980aa35d853fdc13b22dac5",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "072-p01.17c", 0, 0x20000, 0x07ceeaeau, "c18255ae1d578c2d53de80d6323cdf41cbe47b57",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
    { "4.13c", 0, 0x20000, 0xc3040e4fu, "f6b5cbee5d7c6642a11d115bb6d93a7f2821cd8f",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x40000 },
    { "3.15c", 0, 0x20000, 0xeb4f5781u, "58a556e9b4b9e4bd0e76ac86ab8e062c3f1e2d31",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x60000 },
    { "072-g03.6g", 0, 0x20000, 0x76c1850cu, "9047c6b26c4e33c74eb7400a807d3d9f206f7bbe",
      SI_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "072-g03.6g", 0, 0x20000, 0x76c1850cu, "9047c6b26c4e33c74eb7400a807d3d9f206f7bbe",
      SI_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x18000, 0x10000 },
    { "simpsons2p.12c.nv", 0, 0x80, 0xfbac4e30u, "d3ff3a392550d9b06400b9292a44bdac7ba5c801",
      SI_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_simpsons2pa[] = {
    { "072-g02.16c", 0, 0x20000, 0x580ce1d6u, "5b07fb8e8041e1663980aa35d853fdc13b22dac5",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "072-p01.17c", 0, 0x20000, 0x07ceeaeau, "c18255ae1d578c2d53de80d6323cdf41cbe47b57",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
    { "072-113.13c", 0, 0x20000, 0x8781105au, "ef2f16f7a56d3715536511c674df4b3aab1be2bd",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x40000 },
    { "072-112.15c", 0, 0x20000, 0x3bd69404u, "e055fed7e9bde8315ae2f9b2d35bc05fece6b80b",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x60000 },
    { "072-e03.6g", 0, 0x20000, 0x866b7a35u, "98905764eb4c7d968ccc17618a1f24ee12e33c0e",
      SI_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "072-e03.6g", 0, 0x20000, 0x866b7a35u, "98905764eb4c7d968ccc17618a1f24ee12e33c0e",
      SI_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x18000, 0x10000 },
    { "simpsons2pa.12c.nv", 0, 0x80, 0xfbac4e30u, "d3ff3a392550d9b06400b9292a44bdac7ba5c801",
      SI_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_simpsons2pj[] = {
    { "072-s02.16c", 0, 0x20000, 0x265f7a47u, "d39c19a5e303f822313409343b209947f4c47ae4",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "072-t01.17c", 0, 0x20000, 0x91de5c2du, "1e18a5585ed821ec7cda69bdcdbfa4e6c71455c6",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
    { "072-213.13c", 0, 0x20000, 0xb326a9aeu, "f222c33f2e8b306f2f0ef6f0da9febbf8219e1a4",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x40000 },
    { "072-212.15c", 0, 0x20000, 0x584d9d37u, "61b9df4dfb323b7284894e5e1eb9d713ebf64721",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x60000 },
    { "072-g03.6g", 0, 0x20000, 0x76c1850cu, "9047c6b26c4e33c74eb7400a807d3d9f206f7bbe",
      SI_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "072-g03.6g", 0, 0x20000, 0x76c1850cu, "9047c6b26c4e33c74eb7400a807d3d9f206f7bbe",
      SI_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x18000, 0x10000 },
    { "simpsons2pj.12c.nv", 0, 0x80, 0x3550a54eu, "370cd40a12c471b3b6690ecbdde9c7979bc2a652",
      SI_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_simpsons4pa[] = {
    { "072-v02.16c", "072-g02.16c", 0x20000, 0x580ce1d6u, "5b07fb8e8041e1663980aa35d853fdc13b22dac5",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "072-v01.17c", 0, 0x20000, 0xeffd6c09u, "e5bcdb753bccdd76de18ad6ff7346f74fd02a78f",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
    { "072-x13.13c", 0, 0x20000, 0x3304abb9u, "8f23160077f30d76c0c73e0b3f20996826433566",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x40000 },
    { "072-x12.15c", 0, 0x20000, 0xfa4fca12u, "3b52a8a52bddfa73d8577315b655eb57ac758326",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x60000 },
    { "072-g03.6g", 0, 0x20000, 0x76c1850cu, "9047c6b26c4e33c74eb7400a807d3d9f206f7bbe",
      SI_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "072-g03.6g", 0, 0x20000, 0x76c1850cu, "9047c6b26c4e33c74eb7400a807d3d9f206f7bbe",
      SI_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x18000, 0x10000 },
    { "simpsons4pa.12c.nv", "simpsons.12c.nv", 0x80, 0xec3f0449u, "da35b98cd10bfabe9df3ede05462fabeb0e01ca9",
      SI_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_simpsons4pe[] = {
    { "072-g02.16c", 0, 0x20000, 0x580ce1d6u, "5b07fb8e8041e1663980aa35d853fdc13b22dac5",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "072-g01.17c", 0, 0x20000, 0x9f843defu, "858432b59101b0577c5cec6ac0c7c20ab0780c9a",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
    { "072-m13.13c", 0, 0x20000, 0xf36c9423u, "4a7311ffcb2e6916006c1e79dfc231e7fc570781",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x40000 },
    { "072-l12.15c", 0, 0x20000, 0x84f9d9bau, "d52f999b7c8125daea5e9b5754c6e82c17861d1b",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x60000 },
    { "072-e03.6g", 0, 0x20000, 0x866b7a35u, "98905764eb4c7d968ccc17618a1f24ee12e33c0e",
      SI_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "072-e03.6g", 0, 0x20000, 0x866b7a35u, "98905764eb4c7d968ccc17618a1f24ee12e33c0e",
      SI_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x18000, 0x10000 },
    { "simpsons4pe.12c.nv", "simpsons.12c.nv", 0x80, 0xec3f0449u, "da35b98cd10bfabe9df3ede05462fabeb0e01ca9",
      SI_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_simpsons4pe2[] = {
    { "2 e. devices.16c", "072-g02.16c", 0x20000, 0x580ce1d6u, "5b07fb8e8041e1663980aa35d853fdc13b22dac5",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "1 e. devices.17c", "072-g01.17c", 0x20000, 0x9f843defu, "858432b59101b0577c5cec6ac0c7c20ab0780c9a",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
    { "4 e. devices.13c", 0, 0x20000, 0x5f0ada6au, "7aec6083210b751084d32709c9dc50afe524fc02",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x40000 },
    { "3 e. devices.15c", 0, 0x20000, 0x22d00d1fu, "ed73695fb55c5cf931e536c34ef504f0f7b6213d",
      SI_REG_PROG, ROM_LINEAL, 0, 0x0, 0x20000, 0x60000 },
    { "5 e. devices.6g", "072-e03.6g", 0x20000, 0x866b7a35u, "98905764eb4c7d968ccc17618a1f24ee12e33c0e",
      SI_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "5 e. devices.6g", "072-e03.6g", 0x20000, 0x866b7a35u, "98905764eb4c7d968ccc17618a1f24ee12e33c0e",
      SI_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x18000, 0x10000 },
    { "simpsons4pe2.12c.nv", "simpsons.12c.nv", 0x80, 0xec3f0449u, "da35b98cd10bfabe9df3ede05462fabeb0e01ca9",
      SI_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1991", simpsons,     NULL,       simpsons_maquina, 4, 2, 0, "Konami", "The Simpsons (4 Players World, set 1)", 0),
    GAME("1991", simpsons2p,   "simpsons", simpsons_maquina, 2, 2, 0, "Konami", "The Simpsons (2 Players World, set 1)", 0),
    GAME("1991", simpsons2p2,  "simpsons", simpsons_maquina, 2, 2, 0, "Konami", "The Simpsons (2 Players World, set 2)", 0),
    GAME("1991", simpsons2p3,  "simpsons", simpsons_maquina, 2, 2, 0, "Konami", "The Simpsons (2 Players World, set 3)", 0),
    GAME("1991", simpsons2pa,  "simpsons", simpsons_maquina, 2, 2, 0, "Konami", "The Simpsons (2 Players Asia)",         0),
    GAME("1991", simpsons2pj,  "simpsons", simpsons_maquina, 2, 2, 0, "Konami", "The Simpsons (2 Players Japan)",        0),
    GAME("1991", simpsons4pa,  "simpsons", simpsons_maquina, 4, 2, 0, "Konami", "The Simpsons (4 Players Asia)",         0),
    GAME("1991", simpsons4pe,  "simpsons", simpsons_maquina, 4, 2, 0, "Konami", "The Simpsons (4 Players World, set 2)", 0),
    GAME("1991", simpsons4pe2, "simpsons", simpsons_maquina, 4, 2, 0, "Konami", "The Simpsons (4 Players World, set 3)", 0),
};

const ArcadeSets simpsons_roms = { "simpsons", sets, 9, comunes, ROM_N(comunes), NULL, 0, NULL, 0 };
