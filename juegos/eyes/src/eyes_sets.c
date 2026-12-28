/*
 * Tabla de sets de eyes. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/eyes/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "pac_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "82s126.1m", 0, 0x100, 0xa9cc86bfu, "bbcec0570aeceb582ff8238a4bc8546a23430081",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x0 },
};

static const RomTrozo t_eyes[] = {
    { "d7", 0, 0x1000, 0x3b09ac89u, "a8f1c918da74495bb73172f39364dada38ae4713",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "e7", 0, 0x1000, 0x97096855u, "10d3b164bbbe5eee86e881a1434f0c114ee8adff",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "f7", 0, 0x1000, 0x731e294eu, "96c0308c146dbd85e244c4530af9ae8df78c86de",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "h7", 0, 0x1000, 0x22f7a719u, "eb000b606ecedd52bebbb232e661fb1ef205f8b0",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
    { "d5", 0, 0x1000, 0xd6af0030u, "652b779533e3f00e81cc102b78d367d503b06f33",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "e5", 0, 0x1000, 0xa42b5201u, "2e5cede3b6039c7bd5230de27d02aaa3f35a7b64",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "82s123.7f", 0, 0x20, 0x2fc650bdu, "8d0268dee78e47c712202b0ec4f1f51109b1f2a5",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x20, 0x0 },
    { "82s129.4a", 0, 0x100, 0xd8d78829u, "19820d1651423210083a087fb70ebea73ad34951",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x100, 0x20 },
    { "82s126.3m", 0, 0x100, 0x77245b66u, "0c4d0bee858b97632411c440bea6948a74759746",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x100 },
};

static const RomTrozo t_eyes2[] = {
    { "g38201.7d", 0, 0x1000, 0x2cda7185u, "7ec3ee9bb90e6a1d83ad3aa12fd62184e07b1399",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "g38202.7e", 0, 0x1000, 0xb9fe4f59u, "2d97dc1a0458b406ca0c50d6b8bd0dbe58d21464",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "g38203.7f", 0, 0x1000, 0xd618ba66u, "76d93d8bc09bafac464ebfd002869e21535a365b",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "g38204.7h", 0, 0x1000, 0xcf038276u, "bcf4e129a151e2245e630cf865ce6cb009b405a5",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
    { "g38205.5d", 0, 0x1000, 0x03b1b4c7u, "a90b2fbaee2888ee4f0bcdf80a069c8594ef5ea1",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "g38206.5e", "e5", 0x1000, 0xa42b5201u, "2e5cede3b6039c7bd5230de27d02aaa3f35a7b64",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "82s123.7f", 0, 0x20, 0x2fc650bdu, "8d0268dee78e47c712202b0ec4f1f51109b1f2a5",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x20, 0x0 },
    { "82s129.4a", 0, 0x100, 0xd8d78829u, "19820d1651423210083a087fb70ebea73ad34951",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x100, 0x20 },
    { "82s126.3m", 0, 0x100, 0x77245b66u, "0c4d0bee858b97632411c440bea6948a74759746",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x100 },
};

static const RomTrozo t_eyesb[] = {
    { "1.bin", 0, 0x800, 0x339d279au, "bc2a7801b9f94782f260346255f84a0e84729f01",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x0 },
    { "5.bin", 0, 0x800, 0x1b68a61du, "348ef7b19934b000b03c74bec4796f1089dfc5eb",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x800 },
    { "2.bin", 0, 0x800, 0xd4f9aaf8u, "1e450a7ecf42f9bc2d58823907930dd7aa454215",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x1000 },
    { "6.bin", 0, 0x800, 0x6b41bb80u, "aa3555833a2e8e596e126a749fe12853e4aa05b1",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x1800 },
    { "3.bin", 0, 0x800, 0x748e0e48u, "857de6f7fe79a2613a93fb3efd981edb64c0190e",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x2000 },
    { "7.bin", 0, 0x800, 0x7b7f4a74u, "373229de4ed25d577fe15deb3b6bc36786988284",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x2800 },
    { "4.bin", 0, 0x800, 0x367a3884u, "d55d7eca56412661adac1849a398298670e86d15",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x3000 },
    { "8.bin", 0, 0x800, 0x2baaadaeu, "7b20ed5935e9a4f793f690bab2a6bc0db44d12af",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x3800 },
    { "9.bin", 0, 0x800, 0x342c0653u, "d07e3d4528b72e54a1b5dbed009cce765a5a086f",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x800, 0x0 },
    { "12.bin", 0, 0x800, 0x99af4b30u, "6a0939ff2fa7ae39a960dd4d9f9b7c01f57647c5",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x800, 0x800 },
    { "10.bin", 0, 0x800, 0xb247b82cu, "8c10a8ef5e79b0b5fefad6eb77bfa68a0ca18035",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x800, 0x1000 },
    { "11.bin", 0, 0x800, 0xaaa7a537u, "571d981ed2aad62d7c7f2798e9084228d45523d4",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x800, 0x1800 },
    { "7051.bin", 0, 0x20, 0x2c3cc909u, "32d68d4cfdf9f3e7351353428d268c763e809c63",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x20, 0x0 },
    { "7051-3.bin", "82s129.4a", 0x100, 0xd8d78829u, "19820d1651423210083a087fb70ebea73ad34951",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x100, 0x20 },
    { "7051-2.bin", "82s126.3m", 0x100, 0x77245b66u, "0c4d0bee858b97632411c440bea6948a74759746",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x100 },
};

static const RomTrozo t_eyeszac[] = {
    { "1.7e", 0, 0x1000, 0xe555b265u, "ef3138d3d52b678bf26e8c2299719cca08eef4bf",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "2.7f", 0, 0x1000, 0xd6d73eb5u, "b0c51afc09dd62bdda70710d57ae5b90a5e981ac",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "3.7h", 0, 0x1000, 0x604c940cu, "a611c30e42492fc35d2a215dfc8c3ebda82909f7",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x2000 },
    { "4.7i", 0, 0x1000, 0xacc9cd8bu, "d7fcf1b4b3466ee2187f82080634346a5427385e",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x3000 },
    { "5.5d", "d5", 0x1000, 0xd6af0030u, "652b779533e3f00e81cc102b78d367d503b06f33",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "6.5f", "e5", 0x1000, 0xa42b5201u, "2e5cede3b6039c7bd5230de27d02aaa3f35a7b64",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
    { "82s123.7f", 0, 0x20, 0x2fc650bdu, "8d0268dee78e47c712202b0ec4f1f51109b1f2a5",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x20, 0x0 },
    { "82s129.4a", 0, 0x100, 0xd8d78829u, "19820d1651423210083a087fb70ebea73ad34951",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x100, 0x20 },
    { "82s126.3m", 0, 0x100, 0x77245b66u, "0c4d0bee858b97632411c440bea6948a74759746",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x100 },
};

static const RomTrozo t_eyeszacb[] = {
    { "zacb_11.bin", 0, 0x800, 0x69c1602au, "47b0935406b7ee2f414de58da1d4e81c6277a0c2",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x0 },
    { "zacb_1.bin", 0, 0x800, 0xa4a9d7a0u, "f0b807d2fa347e50df52971aa7539a88f342bad6",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x0 },
    { "zacb_5.bin", 0, 0x800, 0xc32b3f73u, "80d2e987f0318b984e5c7c4d0b5faa262eebeca4",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x800 },
    { "zacb_2.bin", 0, 0x800, 0x195b9473u, "62eb16af38cc9004787dc55433ed3db11af44a4b",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x1000 },
    { "zacb_6.bin", 0, 0x800, 0x292886cbu, "e77c3724c7cd8cd95014194ba4bb2f7e04afb0dd",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x1800 },
    { "zacb_3.bin", 0, 0x800, 0xff94b015u, "6d8f43db3c98cadb35f70e3bff788e653dc132cd",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x2000 },
    { "zacb_7.bin", 0, 0x800, 0x9271c58cu, "e6b8f1807c5852ae4e822d80719a4e8f8b036c31",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x2800 },
    { "zacb_4.bin", 0, 0x800, 0x965cf32bu, "68cc573a24c74f2ab417d0330fc9523e77fda961",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x3000 },
    { "zacb_8.bin", 0, 0x800, 0xc254e92eu, "023b45403ebc69c29516d77950dc69f05a1a130c",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x800, 0x3800 },
    { "x.bin", 0, 0x800, 0x59dce22eu, "81eaef3e4d8299b5133b62d04460abfa519696f5",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x800, 0x0 },
    { "c.bin", 0, 0x800, 0xaaa7a537u, "571d981ed2aad62d7c7f2798e9084228d45523d4",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x800, 0x800 },
    { "b.bin", 0, 0x800, 0x1969792bu, "7c3e2ace75402ad227e6437785b7cfec4db88db8",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x800, 0x1000 },
    { "p.bin", 0, 0x800, 0x99af4b30u, "6a0939ff2fa7ae39a960dd4d9f9b7c01f57647c5",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x800, 0x1800 },
    { "82s123.7f", 0, 0x20, 0x2fc650bdu, "8d0268dee78e47c712202b0ec4f1f51109b1f2a5",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x20, 0x0 },
    { "82s129.4a", 0, 0x100, 0xd8d78829u, "19820d1651423210083a087fb70ebea73ad34951",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x100, 0x20 },
    { "82s126.3m", 0, 0x100, 0x77245b66u, "0c4d0bee858b97632411c440bea6948a74759746",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x100 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1982", eyes,     NULL,   pac_maquina, 2, 1, 0, "Techstar (Rock-Ola license)", "Eyes (US, set 1)",                 0),
    GAME("1982", eyes2,    "eyes", pac_maquina, 2, 1, 0, "Techstar (Rock-Ola license)", "Eyes (US, set 2)",                 0),
    GAME("1982", eyesb,    "eyes", pac_maquina, 2, 1, 0, "bootleg",                     "Eyes (bootleg, set 1)",            0),
    GAME("1982", eyeszac,  "eyes", pac_maquina, 2, 1, 0, "Techstar (Zaccaria license)", "Eyes (Italy)",                     0),
    GAME("1982", eyeszacb, "eyes", pac_maquina, 2, 1, 0, "bootleg",                     "Eyes (bootleg, set 2, decrypted)", 0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "2 mon = 1 créd", "1 mon = 1 créd", "1 mon = 2 créd", "Juego libre" };
static const uint8_t b0[] = { 0x01, 0x03, 0x02, 0x00 };
static const char *const v1[] = { "2", "3", "4", "5" };
static const uint8_t b1[] = { 0x0C, 0x08, 0x04, 0x00 };
static const char *const v2[] = { "50000", "75000", "100000", "125000" };
static const uint8_t b2[] = { 0x30, 0x20, 0x10, 0x00 };
static const char *const v3[] = { "Vertical", "Mesa" };
static const uint8_t b3[] = { 0x40, 0x00 };

static const ArcadeDip dips0[] = {
    { "monedas", "Monedas", 0, 0x03, 0x03, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "vidas", "Vidas", 0, 0x0C, 0x08, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "vida_extra", "Vida extra", 0, 0x30, 0x30, 0, 0x00, 0x00, ROM_N(b2), v2, b2 },
    { "mueble", "Mueble", 0, 0x40, 0x40, 0, 0x00, 0x00, ROM_N(b3), v3, b3 },
};

static const ArcadeDips dips[] = {
    { "eyes eyes2 eyesb eyeszac eyeszacb", dips0, ROM_N(dips0) },
};
static const char *const bancos[] = { "DSW1" };

const ArcadeSets pac_roms = { "eyes", sets, 5, comunes, ROM_N(comunes), bancos, ROM_N(bancos), dips, ROM_N(dips) };
