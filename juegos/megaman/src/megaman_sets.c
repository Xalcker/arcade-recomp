/*
 * Tabla de sets de megaman. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/megaman/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "cps1_load.h"

static const RomTrozo t_megaman[] = {
    { "rcmu_23b.8f", 0, 0x80000, 0x1cd33c7au, "687fb3b6d660d7350447193f1911c47972e7a020",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x0 },
    { "rcmu_22b.7f", 0, 0x80000, 0x708268c4u, "554e011cad285b95dd1b6aa19be61b2413662a3a",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "rcmu_21a.6f", 0, 0x80000, 0x4376ea95u, "7370ceffca513aa9f68a74f6869d561476589200",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x100000 },
    { "rcm_01.3a", 0, 0x80000, 0x6ecdf13fu, "2a8fe06bf5011e3f990f90d9224f91d8631ec0cc",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "rcm_02.4a", 0, 0x80000, 0x944d4f0fu, "665dc9a537e9c9b565f6136f939ff5c2861f875f",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "rcm_03.5a", 0, 0x80000, 0x36f3073cu, "457d68e63599d06a136e152a9ad60adac1c91edd",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "rcm_04.6a", 0, 0x80000, 0x54e622ffu, "36f6297e3d410f041be5e582919478b0d52520ca",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "rcm_05.7a", 0, 0x80000, 0x5dd131fdu, "1a7fc8cf38901245d40901996e946e7ad9c0e0c5",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200000 },
    { "rcm_06.8a", 0, 0x80000, 0xf0faf813u, "adff01c2ecc4c8ce6f8a50cbd07d8f8bb9f48168",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200002 },
    { "rcm_07.9a", 0, 0x80000, 0x826de013u, "47f36b1d92a487c43c8dadc8293b8e6f40649286",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200004 },
    { "rcm_08.10a", 0, 0x80000, 0xfbff64cfu, "f0cb531ef195dc1dcd224a208906a62fb5d199a1",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200006 },
    { "rcm_10.3c", 0, 0x80000, 0x4dc8ada9u, "776c2b3ef24c2b8f390c05a9c6728b14ceec696e",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x400000 },
    { "rcm_11.4c", 0, 0x80000, 0xf2b9ee06u, "db315b00d1caed1a8c0f6e0ae726e8fa05b011fa",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x400002 },
    { "rcm_12.5c", 0, 0x80000, 0xfed5f203u, "23db14490519b5e2d0bb92ffe6e14540d1999e4b",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x400004 },
    { "rcm_13.6c", 0, 0x80000, 0x5069d4a9u, "b832b98be94371af52bd4bb911e18ec57430a7db",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x400006 },
    { "rcm_14.7c", 0, 0x80000, 0x303be3bdu, "1e5c3fd71966ea9f457840c40582795b501c323e",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x600000 },
    { "rcm_15.8c", 0, 0x80000, 0x4f2d372fu, "db6a94d1f92c1b96e404b38ebcb1eedbec3ae6cc",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x600002 },
    { "rcm_16.9c", 0, 0x80000, 0x93d97fdeu, "e4be5216f98ad08a9118d629d398be2bd54e2e2a",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x600004 },
    { "rcm_17.10c", 0, 0x80000, 0x92371042u, "c55833cbaddcc986edd23c009a3e3c7ff09c2708",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x600006 },
    { "rcm_09.11a", 0, 0x10000, 0x22ac8f5fu, "d1441d880f98034645cb4fcecd7bb746bde638af",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "rcm_09.11a", 0, 0x10000, 0x22ac8f5fu, "d1441d880f98034645cb4fcecd7bb746bde638af",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "rcm_18.11c", 0, 0x20000, 0x80f1f8aau, "4a5b7b2a6941ad68da7472c63362c7bcd353fa54",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "rcm_19.12c", 0, 0x20000, 0xf257dbe1u, "967def6b6f93039dbc46373caabeb3301577be75",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_megamana[] = {
    { "rcma_23b.8f", 0, 0x80000, 0x61e4a397u, "a90b1cbef4206a4554398bc458a4b3e2c46d4c4f",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x0 },
    { "rcma_22b.7f", "rcmu_22b.7f", 0x80000, 0x708268c4u, "554e011cad285b95dd1b6aa19be61b2413662a3a",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "rcma_21a.6f", "rcmu_21a.6f", 0x80000, 0x4376ea95u, "7370ceffca513aa9f68a74f6869d561476589200",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x100000 },
    { "rcm_01.3a", 0, 0x80000, 0x6ecdf13fu, "2a8fe06bf5011e3f990f90d9224f91d8631ec0cc",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "rcm_02.4a", 0, 0x80000, 0x944d4f0fu, "665dc9a537e9c9b565f6136f939ff5c2861f875f",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "rcm_03.5a", 0, 0x80000, 0x36f3073cu, "457d68e63599d06a136e152a9ad60adac1c91edd",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "rcm_04.6a", 0, 0x80000, 0x54e622ffu, "36f6297e3d410f041be5e582919478b0d52520ca",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "rcm_05.7a", 0, 0x80000, 0x5dd131fdu, "1a7fc8cf38901245d40901996e946e7ad9c0e0c5",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200000 },
    { "rcm_06.8a", 0, 0x80000, 0xf0faf813u, "adff01c2ecc4c8ce6f8a50cbd07d8f8bb9f48168",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200002 },
    { "rcm_07.9a", 0, 0x80000, 0x826de013u, "47f36b1d92a487c43c8dadc8293b8e6f40649286",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200004 },
    { "rcm_08.10a", 0, 0x80000, 0xfbff64cfu, "f0cb531ef195dc1dcd224a208906a62fb5d199a1",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200006 },
    { "rcm_10.3c", 0, 0x80000, 0x4dc8ada9u, "776c2b3ef24c2b8f390c05a9c6728b14ceec696e",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x400000 },
    { "rcm_11.4c", 0, 0x80000, 0xf2b9ee06u, "db315b00d1caed1a8c0f6e0ae726e8fa05b011fa",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x400002 },
    { "rcm_12.5c", 0, 0x80000, 0xfed5f203u, "23db14490519b5e2d0bb92ffe6e14540d1999e4b",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x400004 },
    { "rcm_13.6c", 0, 0x80000, 0x5069d4a9u, "b832b98be94371af52bd4bb911e18ec57430a7db",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x400006 },
    { "rcm_14.7c", 0, 0x80000, 0x303be3bdu, "1e5c3fd71966ea9f457840c40582795b501c323e",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x600000 },
    { "rcm_15.8c", 0, 0x80000, 0x4f2d372fu, "db6a94d1f92c1b96e404b38ebcb1eedbec3ae6cc",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x600002 },
    { "rcm_16.9c", 0, 0x80000, 0x93d97fdeu, "e4be5216f98ad08a9118d629d398be2bd54e2e2a",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x600004 },
    { "rcm_17.10c", 0, 0x80000, 0x92371042u, "c55833cbaddcc986edd23c009a3e3c7ff09c2708",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x600006 },
    { "rcm_09.12a", 0, 0x20000, 0x9632d6efu, "2bcb6f17005ffbc9ef8fa4478a814f24b2e6e0b6",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "rcm_09.12a", 0, 0x20000, 0x9632d6efu, "2bcb6f17005ffbc9ef8fa4478a814f24b2e6e0b6",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x18000, 0x10000 },
    { "rcm_18.11c", 0, 0x20000, 0x80f1f8aau, "4a5b7b2a6941ad68da7472c63362c7bcd353fa54",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "rcm_19.12c", 0, 0x20000, 0xf257dbe1u, "967def6b6f93039dbc46373caabeb3301577be75",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_rockmanj[] = {
    { "rcm_23a.8f", 0, 0x80000, 0xefd96cb2u, "cbe81554f60d0c897f3f2ebc5bc966bb03cc23fe",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x0 },
    { "rcm_22a.7f", 0, 0x80000, 0x8729a689u, "14ddb34d8201c544ea9d3d8c2cc52d380bc72930",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "rcm_21a.6f", 0, 0x80000, 0x517ccde2u, "492256c192f0c4814efa1ee1dd390453dd2e5865",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x100000 },
    { "rcm_01.3a", 0, 0x80000, 0x6ecdf13fu, "2a8fe06bf5011e3f990f90d9224f91d8631ec0cc",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "rcm_02.4a", 0, 0x80000, 0x944d4f0fu, "665dc9a537e9c9b565f6136f939ff5c2861f875f",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "rcm_03.5a", 0, 0x80000, 0x36f3073cu, "457d68e63599d06a136e152a9ad60adac1c91edd",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "rcm_04.6a", 0, 0x80000, 0x54e622ffu, "36f6297e3d410f041be5e582919478b0d52520ca",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "rcm_05.7a", 0, 0x80000, 0x5dd131fdu, "1a7fc8cf38901245d40901996e946e7ad9c0e0c5",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200000 },
    { "rcm_06.8a", 0, 0x80000, 0xf0faf813u, "adff01c2ecc4c8ce6f8a50cbd07d8f8bb9f48168",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200002 },
    { "rcm_07.9a", 0, 0x80000, 0x826de013u, "47f36b1d92a487c43c8dadc8293b8e6f40649286",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200004 },
    { "rcm_08.10a", 0, 0x80000, 0xfbff64cfu, "f0cb531ef195dc1dcd224a208906a62fb5d199a1",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200006 },
    { "rcm_10.3c", 0, 0x80000, 0x4dc8ada9u, "776c2b3ef24c2b8f390c05a9c6728b14ceec696e",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x400000 },
    { "rcm_11.4c", 0, 0x80000, 0xf2b9ee06u, "db315b00d1caed1a8c0f6e0ae726e8fa05b011fa",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x400002 },
    { "rcm_12.5c", 0, 0x80000, 0xfed5f203u, "23db14490519b5e2d0bb92ffe6e14540d1999e4b",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x400004 },
    { "rcm_13.6c", 0, 0x80000, 0x5069d4a9u, "b832b98be94371af52bd4bb911e18ec57430a7db",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x400006 },
    { "rcm_14.7c", 0, 0x80000, 0x303be3bdu, "1e5c3fd71966ea9f457840c40582795b501c323e",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x600000 },
    { "rcm_15.8c", 0, 0x80000, 0x4f2d372fu, "db6a94d1f92c1b96e404b38ebcb1eedbec3ae6cc",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x600002 },
    { "rcm_16.9c", 0, 0x80000, 0x93d97fdeu, "e4be5216f98ad08a9118d629d398be2bd54e2e2a",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x600004 },
    { "rcm_17.10c", 0, 0x80000, 0x92371042u, "c55833cbaddcc986edd23c009a3e3c7ff09c2708",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x600006 },
    { "rcm_09.12a", 0, 0x20000, 0x9632d6efu, "2bcb6f17005ffbc9ef8fa4478a814f24b2e6e0b6",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "rcm_09.12a", 0, 0x20000, 0x9632d6efu, "2bcb6f17005ffbc9ef8fa4478a814f24b2e6e0b6",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x18000, 0x10000 },
    { "rcm_18.11c", 0, 0x20000, 0x80f1f8aau, "4a5b7b2a6941ad68da7472c63362c7bcd353fa54",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "rcm_19.12c", 0, 0x20000, 0xf257dbe1u, "967def6b6f93039dbc46373caabeb3301577be75",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1995", megaman,  NULL,      cps1_12mhz, 2, 3, 0, "Capcom", "Mega Man: The Power Battle (CPS1, USA 951006)",  0),
    GAME("1995", megamana, "megaman", cps1_12mhz, 2, 3, 0, "Capcom", "Mega Man: The Power Battle (CPS1, Asia 951006)", 0),
    GAME("1995", rockmanj, "megaman", cps1_12mhz, 2, 3, 0, "Capcom", "Rockman: The Power Battle (CPS1, Japan 950922)", 0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "9 mon = 1 créd", "8 mon = 1 créd", "7 mon = 1 créd", "6 mon = 1 créd", "5 mon = 1 créd", "4 mon = 1 créd", "3 mon = 1 créd", "2 mon = 1 créd", "2 = 1, sigue 1", "1 mon = 1 créd", "1 mon = 2 créd", "1 mon = 3 créd", "1 mon = 4 créd", "1 mon = 5 créd", "1 mon = 6 créd", "1 mon = 7 créd", "1 mon = 8 créd", "1 mon = 9 créd", "Juego libre" };
static const uint8_t b0[] = { 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x0E, 0x1F, 0x1E, 0x1D, 0x1C, 0x1B, 0x1A, 0x19, 0x18, 0x17, 0x0D };
static const char *const v1[] = { "1 común", "2 comunes", "2 separadas" };
static const uint8_t b1[] = { 0x20, 0x60, 0x40 };
static const char *const v2[] = { "Fácil", "Normal", "Difícil", "Muy difícil" };
static const uint8_t b2[] = { 0x03, 0x02, 0x01, 0x00 };
static const char *const v3[] = { "100", "90", "70", "60" };
static const uint8_t b3[] = { 0x0C, 0x08, 0x04, 0x00 };
static const char *const v4[] = { "No", "Sí" };
static const uint8_t b4[] = { 0x00, 0x40 };
static const uint8_t b5[] = { 0x01, 0x00 };
static const uint8_t b6[] = { 0x00, 0x02 };
static const uint8_t b7[] = { 0x00, 0x04 };
static const char *const v5[] = { "Juego", "Prueba" };
static const uint8_t b8[] = { 0x80, 0x00 };

static const ArcadeDip dips0[] = {
    { "monedas", "Monedas", 0, 0x1F, 0x1F, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "ranuras", "Ranuras", 0, 0x60, 0x60, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "dificultad", "Dificultad", 1, 0x03, 0x02, 0, 0x00, 0x00, ROM_N(b2), v2, b2 },
    { "tiempo", "Tiempo", 1, 0x0C, 0x0C, 0, 0x00, 0x00, ROM_N(b3), v3, b3 },
    { "voces", "Voces", 1, 0x40, 0x40, 0, 0x00, 0x00, ROM_N(b4), v4, b4 },
    { "pantalla_volteada", "Pantalla volteada", 2, 0x01, 0x01, 0, 0x00, 0x00, ROM_N(b5), v4, b5 },
    { "sonido_en_atraccion", "Sonido en atracción", 2, 0x02, 0x02, 0, 0x00, 0x00, ROM_N(b6), v4, b6 },
    { "se_puede_continuar", "Se puede continuar", 2, 0x04, 0x04, 0, 0x00, 0x00, ROM_N(b7), v4, b7 },
    { "modo", "Modo", 2, 0x80, 0x80, 0, 0x00, 0x00, ROM_N(b8), v5, b8 },
};

static const ArcadeDip dips1[] = {
    { "monedas", "Monedas", 0, 0x1F, 0x1F, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "ranuras", "Ranuras", 0, 0x60, 0x60, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "dificultad", "Dificultad", 1, 0x03, 0x02, 0, 0x00, 0x00, ROM_N(b2), v2, b2 },
    { "tiempo", "Tiempo", 1, 0x0C, 0x0C, 0, 0x00, 0x00, ROM_N(b3), v3, b3 },
    { "pantalla_volteada", "Pantalla volteada", 2, 0x01, 0x01, 0, 0x00, 0x00, ROM_N(b5), v4, b5 },
    { "sonido_en_atraccion", "Sonido en atracción", 2, 0x02, 0x02, 0, 0x00, 0x00, ROM_N(b6), v4, b6 },
    { "se_puede_continuar", "Se puede continuar", 2, 0x04, 0x04, 0, 0x00, 0x00, ROM_N(b7), v4, b7 },
    { "modo", "Modo", 2, 0x80, 0x80, 0, 0x00, 0x00, ROM_N(b8), v5, b8 },
};

static const ArcadeDips dips[] = {
    { "megaman megamana", dips0, ROM_N(dips0) },
    { "rockmanj", dips1, ROM_N(dips1) },
};
static const char *const bancos[] = { "DSWA", "DSWB", "DSWC" };

const ArcadeSets cps1_roms = { "megaman", sets, 3, NULL, 0, bancos, ROM_N(bancos), dips, ROM_N(dips) };
