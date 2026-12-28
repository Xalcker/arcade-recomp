/*
 * Tabla de sets de woodpeck. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/woodpeck/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "pac_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "pr.8h", 0, 0x20, 0x2fc650bdu, "8d0268dee78e47c712202b0ec4f1f51109b1f2a5",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x20, 0x0 },
    { "pr.4a", 0, 0x100, 0xd8772167u, "782fa53f0de7262924a92d75f12a42bc4e44c812",
      PAC_REG_PROMS, ROM_LINEAL, 0, 0x0, 0x100, 0x20 },
    { "pr.1k", 0, 0x100, 0xa9cc86bfu, "bbcec0570aeceb582ff8238a4bc8546a23430081",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x0 },
    { "pr.3k", 0, 0x100, 0x77245b66u, "0c4d0bee858b97632411c440bea6948a74759746",
      PAC_REG_ONDAS, ROM_LINEAL, 0, 0x0, 0x100, 0x100 },
};

static const RomTrozo t_woodpeck[] = {
    { "f.bin", 0, 0x1000, 0x37ea66cau, "1779e2af8ffc72ec454a401cf6fa93e77e28576a",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "i.bin", 0, 0x1000, 0xcd115dbau, "51dfa1966fa391654622cd4ffdd09007ec38ea02",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x8000 },
    { "e.bin", 0, 0x1000, 0xd40b2321u, "0418cb772e24b67fd1d04e06daed33e766c8bc3d",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x9000 },
    { "g.bin", 0, 0x1000, 0x024092f4u, "4b16a3ff101397af64fc89d9f93bbdb939c8e699",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0xa000 },
    { "h.bin", 0, 0x1000, 0x18ef0fc8u, "4cf3854adbcdd4ca2d855c48acff39fce5be48f7",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0xb000 },
    { "a.5e", 0, 0x800, 0x15a87f62u, "df6a6594ea8c6957e420b95e25ca33a9add13c09",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x800, 0x0 },
    { "c.5h", 0, 0x800, 0xab4abd88u, "04199a127556159878d719599d57a3548eb14a3c",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x800, 0x800 },
    { "b.5f", 0, 0x800, 0x5b9ba95bu, "6d963da936c26830a614b69c663fc1e20b70f9dc",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x800, 0x1000 },
    { "d.5j", 0, 0x800, 0xd7b80a45u, "8f4ef319b960ae0e2cb30910b7efe6c0691df2bb",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x800, 0x1800 },
};

static const RomTrozo t_woodpeca[] = {
    { "0", 0, 0x1000, 0xb5ee8bcau, "b9a07dafa1b5ac26e28fd6520506c22b12881bc4",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "1", 0, 0x1000, 0xc5ec2de6u, "4014c99761c184466f586848ed3685c0e4bc272c",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x8000 },
    { "2", 0, 0x1000, 0x07ea534eu, "d93a9c35be21558b553ae8234b7d7e6e7e7e07f0",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0x9000 },
    { "3", 0, 0x1000, 0xa3a3253au, "e623bf11063570b7a8617a4590a6050cb73f61a2",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0xa000 },
    { "4", 0, 0x1000, 0x6c50546bu, "1ca1c70a1722172036b30f99d7f6bf005dca9b79",
      PAC_REG_PROG, ROM_LINEAL, 0, 0x0, 0x1000, 0xb000 },
    { "10.5f", 0, 0x1000, 0x0bf52102u, "dfd8bb56e25b5599a7fdc9d7db8f9f5f2d7c4b03",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x0 },
    { "11.5h", 0, 0x1000, 0x0ed8def8u, "542a6615b45776104f3731a34a899850bb40b5e0",
      PAC_REG_GFX, ROM_LINEAL, 0, 0x0, 0x1000, 0x1000 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1981", woodpeck, NULL,       pac_maquina, 2, 1, 0, "Amenip (Palcom Queen River)", "Woodpecker (set 1)", 0),
    GAME("1981", woodpeca, "woodpeck", pac_maquina, 2, 1, 0, "Amenip",                      "Woodpecker (set 2)", 0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "2 mon = 1 créd", "1 mon = 1 créd", "1 mon = 2 créd", "Juego libre" };
static const uint8_t b0[] = { 0x03, 0x01, 0x02, 0x00 };
static const char *const v1[] = { "1", "2", "3", "5" };
static const uint8_t b1[] = { 0x00, 0x04, 0x08, 0x0C };
static const char *const v2[] = { "5000", "10000", "15000", "Ninguna" };
static const uint8_t b2[] = { 0x00, 0x10, 0x20, 0x30 };
static const char *const v3[] = { "Vertical", "Mesa" };
static const uint8_t b3[] = { 0x40, 0x00 };
static const char *const v4[] = { "No", "Sí" };
static const uint8_t b4[] = { 0x80, 0x00 };

static const ArcadeDip dips0[] = {
    { "monedas", "Monedas", 0, 0x03, 0x01, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "vidas", "Vidas", 0, 0x0C, 0x08, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "vida_extra", "Vida extra", 0, 0x30, 0x00, 0, 0x00, 0x00, ROM_N(b2), v2, b2 },
    { "mueble", "Mueble", 0, 0x40, 0x40, 0, 0x00, 0x00, ROM_N(b3), v3, b3 },
    { "modo_de_prueba", "Modo de prueba", 0, 0x80, 0x80, 0, 0x00, 0x00, ROM_N(b4), v4, b4 },
};

static const ArcadeDips dips[] = {
    { "woodpeck woodpeca", dips0, ROM_N(dips0) },
};
static const char *const bancos[] = { "DSW1" };

const ArcadeSets pac_roms = { "woodpeck", sets, 2, comunes, ROM_N(comunes), bancos, ROM_N(bancos), dips, ROM_N(dips) };
