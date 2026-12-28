/*
 * Tabla de sets de ponpoko. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/ponpoko/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "pac_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "ppoko5.bin", 0, 0x1000, 0x54ca3d7du, "b54299b00573fbd6d3278586df0c12c09235615d",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x8000 },
    { "ppoko6.bin", 0, 0x1000, 0x3055c7e0u, "ab3fb9c8846effdcea0569d08a84c5fa19057a8f",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x9000 },
    { "ppoko7.bin", 0, 0x1000, 0x3cbe47cau, "577c79c016be26a9fc7895cef0f30bf3f0b15097",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0xa000 },
    { "82s123.7f", 0, 0x20, 0x2fc650bdu, "8d0268dee78e47c712202b0ec4f1f51109b1f2a5",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x20, 0x0 },
    { "82s126.4a", 0, 0x100, 0x3eb3a8e4u, "19097b5f60d1030f8b82d9f1d3a241f93e5c75d6",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x100, 0x20 },
    { "82s126.1m", 0, 0x100, 0xa9cc86bfu, "bbcec0570aeceb582ff8238a4bc8546a23430081",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x0 },
    { "82s126.3m", 0, 0x100, 0x77245b66u, "0c4d0bee858b97632411c440bea6948a74759746",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x100 },
};

static const RomTrozo t_ponpoko[] = {
    { "ppokoj1.bin", 0, 0x1000, 0xffa3c004u, "d9e3186dcd4eb94d02bd24ad56030b248721537f",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "ppokoj2.bin", 0, 0x1000, 0x4a496866u, "4b8bd13e58040c30ca032b54fb47d889677e8c6f",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "ppokoj3.bin", 0, 0x1000, 0x17da6ca3u, "1a57767557c13fa3d08e4451fb9fb1f7219b26ef",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "ppokoj4.bin", 0, 0x1000, 0x9d39a565u, "d4835ee97c9b3c63504d8b576a11f0a3a97057ec",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
    { "ppokoj8.bin", 0, 0x1000, 0x04b63fc6u, "9b86ae34aaefa2813d29a4f7b24cee40eadcc6a1",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0xb000 },
    { "ppoko9.bin", 0, 0x1000, 0xb73e1a06u, "f1229e804eb15827b71f0e769a8c9e496c6d1de7",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "ppoko10.bin", 0, 0x1000, 0x62069b5du, "1b58ad1c2cc2d12f4e492fdd665b726d50c80364",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
};

static const RomTrozo t_candory[] = {
    { "ppokoj1.bin", 0, 0x1000, 0xffa3c004u, "d9e3186dcd4eb94d02bd24ad56030b248721537f",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "ppokoj2.bin", 0, 0x1000, 0x4a496866u, "4b8bd13e58040c30ca032b54fb47d889677e8c6f",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "ppokoj3.bin", 0, 0x1000, 0x17da6ca3u, "1a57767557c13fa3d08e4451fb9fb1f7219b26ef",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "ppokoj4.bin", 0, 0x1000, 0x9d39a565u, "d4835ee97c9b3c63504d8b576a11f0a3a97057ec",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
    { "ppokoj8.bin", 0, 0x1000, 0x04b63fc6u, "9b86ae34aaefa2813d29a4f7b24cee40eadcc6a1",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0xb000 },
    { "candory.v2", 0, 0x1000, 0x7d16bdffu, "36cce50b4f7b545efa4733ef9842919931a78353",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "candory.v1", 0, 0x1000, 0xe08ac188u, "68e66180d1c89c19d00320e5105373a70aab9dfb",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
};

static const RomTrozo t_ponpokov[] = {
    { "ppoko1.bin", 0, 0x1000, 0x49077667u, "3e760cd4dbe5913e58d786caf510237ff635c775",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "ppoko2.bin", 0, 0x1000, 0x5101781au, "a82fbd2418ac7866f9463092e9dd37fd7ba9b694",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "ppoko3.bin", 0, 0x1000, 0xd790ed22u, "2d32f91f6993232db40b44b35bd2503d85e5c874",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "ppoko4.bin", 0, 0x1000, 0x4e449069u, "d5e6e346f80e66eb0db530de9721d9b6f22e86ae",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
    { "ppoko8.bin", 0, 0x1000, 0xb39be27du, "c299d22d26da68bec8fc53c898523135ec4016fa",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0xb000 },
    { "ppoko9.bin", 0, 0x1000, 0xb73e1a06u, "f1229e804eb15827b71f0e769a8c9e496c6d1de7",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "ppoko10.bin", 0, 0x1000, 0x62069b5du, "1b58ad1c2cc2d12f4e492fdd665b726d50c80364",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1982", ponpoko,  NULL,      pac_maquina_0, 2, 1, 0, "Sigma Enterprises Inc.",                        "Ponpoko",                              0),
    GAME("1982", candory,  "ponpoko", pac_maquina_0, 2, 1, 0, "bootleg",                                       "Candory (Ponpoko bootleg with Mario)", 0),
    GAME("1982", ponpokov, "ponpoko", pac_maquina_0, 2, 1, 0, "Sigma Enterprises Inc. (Venture Line license)", "Ponpoko (Venture Line)",               0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "10000", "30000", "50000", "Ninguna" };
static const uint8_t b0[] = { 0x01, 0x02, 0x03, 0x00 };
static const char *const v1[] = { "2", "3", "4", "5" };
static const uint8_t b1[] = { 0x00, 0x10, 0x20, 0x30 };
static const char *const v2[] = { "Vertical", "Mesa" };
static const uint8_t b2[] = { 0x40, 0x00 };
static const char *const v3[] = { "A 3 = 1, B 3 = 1", "A 3 = 1, B 1 = 2", "A 3 = 1, B 1 = 4", "A 2 = 1, B 2 = 1", "A 2 = 1, B 1 = 1", "A 2 = 1, B 1 = 3", "A 2 = 1, B 1 = 5", "A 2 = 1, B 1 = 6", "A 1 = 1, B 1 = 1", "A 1 = 1, B 4 = 5", "A 1 = 1, B 2 = 3", "A 1 = 1, B 1 = 3", "A 1 = 1, B 1 = 5", "A 1 = 1, B 1 = 6", "A 1 = 2, B 1 = 2", "Juego libre" };
static const uint8_t b3[] = { 0x04, 0x0E, 0x0F, 0x02, 0x0D, 0x07, 0x0B, 0x0C, 0x01, 0x06, 0x05, 0x0A, 0x08, 0x09, 0x03, 0x00 };
static const char *const v4[] = { "No", "Sí" };

static const ArcadeDip dips0[] = {
    { "vida_extra", "Vida extra", 0, 0x03, 0x01, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "vidas", "Vidas", 0, 0x30, 0x20, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "mueble", "Mueble", 0, 0x40, 0x40, 0, 0x00, 0x00, ROM_N(b2), v2, b2 },
    { "monedas", "Monedas", 1, 0x0F, 0x01, 0, 0x00, 0x00, ROM_N(b3), v3, b3 },
    { "sonido_en_atraccion", "Sonido en atracción", 1, 0x40, 0x00, 0, 0x00, 0x00, ROM_N(b2), v4, b2 },
};

static const ArcadeDips dips[] = {
    { "ponpoko candory ponpokov", dips0, ROM_N(dips0) },
};
static const char *const bancos[] = { "DSW1", "DSW2" };

const ArcadeSets pac_roms = { "ponpoko", sets, 3, comunes, ROM_N(comunes), bancos, ROM_N(bancos), dips, ROM_N(dips) };
