/*
 * Tabla de sets de tmnt2. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/tmnt2/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "kt2_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "063b01.2f", 0, 0x10000, 0x364f548au, "e0636e27d4fc48b2ccb1417b63d2b68d9e272c06",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "063b12.16k", 0, 0x80000, 0xd3283d19u, "49e4daa9cbe4d99bf71fcee6237cb434a0d55312",
      KT2_REG_TILES, ROM_PALABRA32, 0, 0x0, 0x80000, 0x0 },
    { "063b11.12k", 0, 0x80000, 0x6ebc0c15u, "e6848405076937fbf8ec6d318293a0ff922725f4",
      KT2_REG_TILES, ROM_PALABRA32, 0, 0x0, 0x80000, 0x2 },
    { "063b09.7l", 0, 0x100000, 0x2d7a9d2au, "a26f9c1a07152bc8c7bcd797d4485bf848f5e2a0",
      KT2_REG_SPRITES, ROM_PALABRA32, 0, 0x0, 0x100000, 0x0 },
    { "063b07.3l", 0, 0x100000, 0xd9bee7bfu, "7bbb65138fbd216b80412783e6f0072742101440",
      KT2_REG_SPRITES, ROM_PALABRA32, 0, 0x0, 0x100000, 0x2 },
    { "063b10.7k", 0, 0x80000, 0xf2dd296eu, "a2aad10bfb0904dd73c2ee11049648c94de7f4d5",
      KT2_REG_SPRITES, ROM_PALABRA32, 0, 0x0, 0x80000, 0x200000 },
    { "063b08.3k", 0, 0x80000, 0x3b1ae36fu, "9e69cae8b517497ac77c4d148f56f2bb6a23de89",
      KT2_REG_SPRITES, ROM_PALABRA32, 0, 0x0, 0x80000, 0x200002 },
    { "063b06.1d", 0, 0x200000, 0x1e510aa5u, "02b9bd6bb6b098026a620e4d671c40a31ad9e318",
      KT2_REG_MUESTRAS, ROM_LINEAL, 0, 0x0, 0x200000, 0x0 },
};

static const RomTrozo t_tmnt2[] = {
    { "063uaa02.8e", 0, 0x20000, 0x58d5c93du, "6618678ec2da33d2ee6335cca7c9d49e9148b799",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "063uaa03.8g", 0, 0x20000, 0x0541fec9u, "985364616a95e7dd008b5be02c0f0bf5eef54b3d",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "063uaa04.10e", 0, 0x20000, 0x1d441a7du, "97ce51eaf1c7560c19d8453f93ce01b0f71fe36d",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "063uaa05.10g", 0, 0x20000, 0x9c428273u, "92202b6061313e464c2d9760926852b833994d28",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "tmnt2_uaa.nv", 0, 0x80, 0x284357bdu, "4f1c78b7cc86379678b1b84bcf59f8599a8c3686",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_tmht22pe[] = {
    { "063eba02.8e", 0, 0x20000, 0x99409094u, "18059da85c59eb6ce193111bb8c7bd6601b1e698",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "063eba03.8g", 0, 0x20000, 0x4d65650fu, "95c03b215f1db8377b2f6b4686055fcf0117f878",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "063eba04.10e", 0, 0x20000, 0xf6e3b9c7u, "1ad5cb30ad3ef6e2cd954c3e2f1b6775cbf7a676",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "063eba05.10g", 0, 0x20000, 0x1bad6696u, "8da436bce4cafd9e09e5272f0c1c37395c26ac02",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "tmnt2_eba.nv", 0, 0x80, 0xc0a3ed50u, "6deec720c7f1c607740076cb8b5b5becd175aed0",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_tmht24pe[] = {
    { "063eaa02.8e", 0, 0x20000, 0x665a68deu, "3cefc2cb0f0a42f1044ef04862669fc7893005da",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "063eaa03.8g", 0, 0x20000, 0x7b7fb3afu, "1c96283af8fc81c30136dfe2efbd113cb7dd3d66",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "063eaa04.10e", 0, 0x20000, 0x69f38e1du, "a63aa86a11f803fa3f07c5eb2fdbdb75bb850d55",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "063eaa05.10g", 0, 0x20000, 0x818032afu, "60d416a58696add58493c0f2297b3a4af5f46d6d",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "tmnt2_eaa.nv", 0, 0x80, 0x124af18fu, "bbd0629663135fc6c08b000b886ea76a96592a9e",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_tmnt22pu[] = {
    { "063uda02.8e", 0, 0x20000, 0xaadffe3au, "f20eaef64f81b91726675006aa45807b0841f046",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "063uda03.8g", 0, 0x20000, 0x125687a8u, "ab8eb954a56cbb18a26af3431aa8d60406ef23b5",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "063uda04.10e", 0, 0x20000, 0xfb5c7dedu, "322ec2a4a6a2ecea0865bc72b6c1d23e52da33da",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "063uda05.10g", 0, 0x20000, 0x3c40fe66u, "d2d1f24bf8ab44d24478f021f0b651095f623860",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "tmnt2_uda.nv", 0, 0x80, 0x44928d33u, "44024927987f6bb8bdac3dbd1fdc81d7b55c0f5a",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_tmnt24pu[] = {
    { "063uea02.8e", 0, 0x20000, 0x5eebc67fu, "dbfbe0bdd40cfb01824d59e9785759ffdfdcba55",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "063uea03.8g", 0, 0x20000, 0x1b956869u, "3cea77c8b6ca93899a044c28a45f5966937b7df7",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "063uea04.10e", 0, 0x20000, 0xe13d93a6u, "7297a4c19d1e338fa41a3983bb9179a6c3cd6ea4",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "063uea05.10g", 0, 0x20000, 0xa3a1f5eau, "6d869a8ba457c40928ca0bcf3e5b7a436faa185c",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "tmnt2_uea.nv", 0, 0x80, 0x4f086faau, "de5395737173a6b12ab0cab33f42c44151ceff89",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_tmnt2a[] = {
    { "063ada02.8e", 0, 0x20000, 0x4f11b587u, "111051da23ce7035405b4d12c0f18dcc1d6c8ddc",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "063ada03.8g", 0, 0x20000, 0x82a1b9acu, "161e8fd33e0e5c9349fec98b02225ed37578e488",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "063ada04.10e", 0, 0x20000, 0x05ad187au, "27a36a02ef792d87ffa2364537c42b6c50d6e4f0",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "063ada05.10g", 0, 0x20000, 0xd4826547u, "ffee07be64469fa386a0979352b4fe20c352fee4",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "tmnt2_ada.nv", 0, 0x80, 0x063068a0u, "c1da5319428fd8fb60305a2d7cc166596b2fe5a4",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_tmnt2o[] = {
    { "063oaa02.8e", 0, 0x20000, 0x07067dbfu, "3ffd6f09b24dfd9a403097cbba19ae7b51110dc5",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "063oaa03.8g", 0, 0x20000, 0xb0fadf6bu, "8dde410d323dd6dd5b08b32b5363875782b45191",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "063oaa04.10e", 0, 0x20000, 0xb5eb7c49u, "72193d8a334f22cf7a617e42eaebce45b8eb83f2",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "063oaa05.10g", 0, 0x20000, 0xbd4dcca4u, "3b47c086fccefe172746c00af88e1f98914c6567",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "tmnt2_oaa.nv", 0, 0x80, 0xe3858340u, "6bac93b5485d68dfd2e15615fa7e95d631e9bf67",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1991", tmnt2,    NULL,    kt2_maquina, 4, 2, 0,             "Konami", "Teenage Mutant Ninja Turtles: Turtles in Time (4 Players ver UAA)", 0),
    GAME("1991", tmht22pe, "tmnt2", kt2_maquina, 2, 2, KT2_CON_START, "Konami", "Teenage Mutant Hero Turtles: Turtles in Time (2 Players ver EBA)",  0),
    GAME("1991", tmht24pe, "tmnt2", kt2_maquina, 4, 2, 0,             "Konami", "Teenage Mutant Hero Turtles: Turtles in Time (4 Players ver EAA)",  0),
    GAME("1991", tmnt22pu, "tmnt2", kt2_maquina, 2, 2, KT2_CON_START, "Konami", "Teenage Mutant Ninja Turtles: Turtles in Time (2 Players ver UDA)", 0),
    GAME("1991", tmnt24pu, "tmnt2", kt2_maquina, 4, 2, KT2_CON_START, "Konami", "Teenage Mutant Ninja Turtles: Turtles in Time (4 Players ver UEA)", 0),
    GAME("1991", tmnt2a,   "tmnt2", kt2_maquina, 4, 2, KT2_CON_START, "Konami", "Teenage Mutant Ninja Turtles: Turtles in Time (4 Players ver ADA)", 0),
    GAME("1991", tmnt2o,   "tmnt2", kt2_maquina, 4, 2, KT2_CON_START, "Konami", "Teenage Mutant Ninja Turtles: Turtles in Time (4 Players ver OAA)", 0),
};

const ArcadeSets kt2_roms = { "tmnt2", sets, 7, comunes, ROM_N(comunes), NULL, 0, NULL, 0 };
