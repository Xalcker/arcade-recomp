/*
 * Tabla de sets de snowbros. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/snowbros/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "snowbros_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "sbros-4.29", 0, 0x8000, 0xe6eab4e4u, "d08187d03b21192e188784cb840a37a7bdb5ad32",
      SB_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "sbros-1.41", 0, 0x80000, 0x16f06b3au, "c64d3b2d32f0f0fcf1d8c5f02f8589d59ddfd428",
      SB_REG_GFX, ROM_LINEAL, 0, 0x0, 0x80000, 0x0 },
};

static const RomTrozo t_snowbros[] = {
    { "sn6.bin", 0, 0x20000, 0x4899ddcfu, "47d750d3022a80e47ffabe47566bb2556cc8d477",
      SB_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "sn5.bin", 0, 0x20000, 0xad310d3fu, "f39295b38d99087dbb9c5b00bf9cb963337a50e2",
      SB_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
};

static const RomTrozo t_snowbrosa[] = {
    { "sbros-3a.5", 0, 0x20000, 0x10cb37e1u, "786be4640f8df2c81a32decc189ea7657ace00c6",
      SB_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "sbros-2a.6", 0, 0x20000, 0xab91cc1eu, "8cff61539dc7d35fcbf110d3e54fc1883e7b8509",
      SB_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
};

static const RomTrozo t_snowbrosb[] = {
    { "sbros3-a", 0, 0x20000, 0x301627d6u, "0d1dc70091c87e9c27916d4232ff31b7381a64e1",
      SB_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "sbros2-a", 0, 0x20000, 0xf6689f41u, "e4fd27b930a31479c0d99e0ddd23d5db34044666",
      SB_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
};

static const RomTrozo t_snowbrosc[] = {
    { "3-a.ic5", 0, 0x20000, 0xe1bc346bu, "a20c343d9ed2ad4f785d21076499008edad251f9",
      SB_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "2-a.ic6", 0, 0x20000, 0x1be27f9du, "76dd14480b9274831e51016f7bb57459d7b15cf9",
      SB_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
};

static const RomTrozo t_snowbrosd[] = {
    { "sbk_3-a.bin", 0, 0x20000, 0x97174d40u, "481e8c680af8b03d4bcf97b87ca0ba5a3ffca0d7",
      SB_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "sbk_2-a.bin", 0, 0x20000, 0x80cc80e5u, "1eeca0924c93e9f0536683160e80c59871569088",
      SB_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
};

static const RomTrozo t_snowbrosj[] = {
    { "snowbros.3", 0, 0x20000, 0x3f504f9eu, "700758b114c3fde6ea8f84222af0850dba13cd3b",
      SB_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "snowbros.2", 0, 0x20000, 0x854b02bcu, "4ad1548eef94dcb95119cb4a7dcdefa037591b5b",
      SB_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1990", snowbros,  NULL,       snowbros_maquina, 2, 3, 0,                  "Toaplan",                   "Snow Bros. - Nick & Tom (set 1)",           0),
    GAME("1990", snowbrosa, "snowbros", snowbros_maquina, 2, 3, 0,                  "Toaplan",                   "Snow Bros. - Nick & Tom (set 2)",           0),
    GAME("1990", snowbrosb, "snowbros", snowbros_maquina, 2, 3, 0,                  "Toaplan",                   "Snow Bros. - Nick & Tom (set 3)",           0),
    GAME("1990", snowbrosc, "snowbros", snowbros_maquina, 2, 3, 0,                  "Toaplan",                   "Snow Bros. - Nick & Tom (set 4)",           0),
    GAME("1990", snowbrosd, "snowbros", snowbros_maquina, 2, 3, SB_DSW1_SIN_REGION, "Toaplan (Dooyong license)", "Snow Bros. - Nick & Tom (Dooyong license)", 0),
    GAME("1990", snowbrosj, "snowbros", snowbros_maquina, 2, 3, SB_DSW1_SIN_REGION, "Toaplan",                   "Snow Bros. - Nick & Tom (Japan)",           0),
};

const ArcadeSets snowbros_roms = { "snowbros", sets, 6, comunes, ROM_N(comunes) };
