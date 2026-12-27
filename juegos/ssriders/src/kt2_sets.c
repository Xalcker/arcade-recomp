/*
 * Tabla de sets de ssriders. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/ssriders/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "kt2_load.h"

/* Los que llevan todos los sets */
static const RomTrozo comunes[] = {
    { "064e12.16k", 0, 0x80000, 0xe2bdc619u, "04449deb267b0beacfa33640b593eb16194aa0d9",
      KT2_REG_TILES, ROM_PALABRA32, 0, 0x0, 0x80000, 0x0 },
    { "064e11.12k", 0, 0x80000, 0x2d8ca8b0u, "7c882f79c2402cf75979c681071007d76e4db9ae",
      KT2_REG_TILES, ROM_PALABRA32, 0, 0x0, 0x80000, 0x2 },
    { "064e09.7l", 0, 0x100000, 0x4160c372u, "0b36181e5ccd785c7fb89b9f41e458066a42c3b0",
      KT2_REG_SPRITES, ROM_PALABRA32, 0, 0x0, 0x100000, 0x0 },
    { "064e07.3l", 0, 0x100000, 0x64dd673cu, "bea4d17a71dd21c635866ee69b4892dc9d0ab455",
      KT2_REG_SPRITES, ROM_PALABRA32, 0, 0x0, 0x100000, 0x2 },
    { "064e06.1d", 0, 0x100000, 0x59810df9u, "a0affc6330bdbfab1447dc0cf13c20ff708c2c71",
      KT2_REG_MUESTRAS, ROM_LINEAL, 0, 0x0, 0x100000, 0x0 },
};

static const RomTrozo t_ssriders[] = {
    { "064eac02.8e", 0, 0x40000, 0x5a5425f4u, "213226558d772f3ae573ee851b881536ce2faa2a",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064eac03.8g", 0, 0x40000, 0x093c00fbu, "208a3688504bad3bc23135ceb0f15226dd98558e",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eab04.10e", 0, 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eab05.10g", 0, 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064e01.2f", 0, 0x10000, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_eac.nv", 0, 0x80, 0xf6d641a7u, "6c680d49e1b07a47b29ff263a6009d226bd120cf",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_ssridersabd[] = {
    { "064abd02.8e", 0, 0x40000, 0x713406cbu, "23769413bfce6cf7039437d0fa25a7b4b9c86387",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064abd03.8g", 0, 0x40000, 0x680feb3cu, "379082cccdbc579a88afcf771f6deb64e4baf4d6",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eab04.10e", 0, 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eab05.10g", 0, 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064e01.2f", 0, 0x10000, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_abd.nv", 0, 0x80, 0xbfdafedfu, "bc786d4fb3495a6baf2ae13c19392c6740a2be6d",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_ssridersadd[] = {
    { "064add02.8e", 0, 0x40000, 0x06b0138eu, "6d8e00a62faae1b87fafed288a920edd5456b660",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064add03.8g", 0, 0x40000, 0x03eb8b91u, "e12f5e5eb89e59277d027f9942fdc38f67cb1066",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eab04.10e", 0, 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eab05.10g", 0, 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064e01.2f", 0, 0x10000, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_add.nv", 0, 0x80, 0xf06242d5u, "181732b07c74c3f5cfa7838ec029ed42d5216b17",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_ssriderseaa[] = {
    { "064eaa02.8e", 0, 0x40000, 0x4844660fu, "d2ef7a1b20f09cb63564e62dfe09bfed098a0faa",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064eaa03.8g", 0, 0x40000, 0x0b9bcc7cu, "d291da7f1eaa79ab1dfa402b862ba69061c83bdb",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eaa04.10e", 0, 0x20000, 0x5d917c1cu, "3a8b410b27bf5e37f9263945abf85ac69f217350",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eaa05.10g", 0, 0x20000, 0xf4647b74u, "653ecbf1f3fc8d304e1c7683b2a1a20bed0aefe0",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064eaa01.2f", 0, 0x10000, 0xbce45d82u, "7f6d17fad0b556243c59d25a94925d259d98d81a",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_eaa.nv", 0, 0x80, 0x74a45ef5u, "da01f14684315bfb5c180f0c64a14350c34ae945",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_ssridersebc[] = {
    { "064ebc02.8e", 0, 0x40000, 0x9bd7d164u, "492abdaf62fe7cb72b7e53076a05c987503c738a",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064ebc03.8g", 0, 0x40000, 0x40fd4165u, "c30d7560aae6e9f0bebe2d6d3e0e11b56634de0c",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eab04.10e", 0, 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eab05.10g", 0, 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064e01.2f", 0, 0x10000, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_ebc.nv", 0, 0x80, 0x1918e90fu, "edddbe80a5c9dd64411596b1aa4d7fce7b7090ae",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_ssridersebd[] = {
    { "064ebd02.8e", 0, 0x40000, 0x8deef9acu, "406ef2b022a59ed958674f432ed50f6ed37fd3c4",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064ebd03.8g", 0, 0x40000, 0x2370c107u, "85d2bd8dde928f647a5d34ac98d2df2ed559f7a2",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eab04.10e", 0, 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eab05.10g", 0, 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064e01.2f", 0, 0x10000, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_ebd.nv", 0, 0x80, 0xcbc903f6u, "43cb8e7f9b1da05da93878bd236f63036e32e379",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_ssridersjac[] = {
    { "064jac02.8e", 0, 0x40000, 0x64a35f6fu, "161127360e68054898cbe4d90382cf1682c8870b",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064jac03.8g", 0, 0x40000, 0xb5957946u, "432b4bfd93e15f71c910b48deb76d65f30b7ce03",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eab04.10e", 0, 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eab05.10g", 0, 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064e01.2f", 0, 0x10000, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_jac.nv", 0, 0x80, 0xeeb0c55fu, "659524bc31eb3568d251c98a554edbea898c1b45",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_ssridersjad[] = {
    { "064jad02.8e", 0, 0x40000, 0x13709ee6u, "89f047711c2d978382fa8259d5dba9223a9c96db",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064jad03.8g", 0, 0x40000, 0x2fa32229u, "15027f8903389ddc57ada3f79ee5595520b06936",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eab04.10e", 0, 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eab05.10g", 0, 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064e01.2f", 0, 0x10000, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_jad.nv", 0, 0x80, 0x8962058cu, "2aa470d02c7047c637d216690c281a144b70b4c3",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_ssridersjbd[] = {
    { "064jbd02.8e", 0, 0x40000, 0x7acdc1e3u, "09679403abe695758d01fb0161168bc93888f915",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064jbd03.8g", 0, 0x40000, 0x6a424918u, "3e7a66adc934b1ed4ecd75a36d5a1c133916ac66",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eab04.10e", 0, 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eab05.10g", 0, 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064e01.2f", 0, 0x10000, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_jbd.nv", 0, 0x80, 0x006200e3u, "a6a0640c1a6d69a41db90f1fc935e97f2fa68553",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_ssridersuab[] = {
    { "064uab02.8e", 0, 0x40000, 0xf1a3c548u, "8977d919f1d0fc3ab6801dd89a81a79e86abca69",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064uab03.8g", 0, 0x40000, 0x66a61287u, "a3defe361a7528ef8c88743355fb4983e3523564",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eab04.10e", 0, 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eab05.10g", 0, 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064e01.2f", 0, 0x10000, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_uab.nv", 0, 0x80, 0xfe08b210u, "151eecde7c3200b6df660502d06e872e5c1d14b0",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_ssridersuac[] = {
    { "064uac02.8e", 0, 0x40000, 0x870473b6u, "2e2fd5c6df3fa8da6655699043e08a8f918ef63c",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064uac03.8g", 0, 0x40000, 0xeadf289au, "824230714ae0c1d065e83719bb344e76a5ca1fba",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eab04.10e", 0, 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eab05.10g", 0, 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064e01.2f", 0, 0x10000, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_uac.nv", 0, 0x80, 0x26c8f1a0u, "56b933d61fb3a3da787db8e6714b53178f3c98db",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_ssridersubc[] = {
    { "064ubc02.8e", 0, 0x40000, 0xaca7fda5u, "318fdefbea70724e95f2537b1915bc3a7abbb644",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064ubc03.8g", 0, 0x40000, 0xbb1fdeffu, "1b74954258e3e8fdc80dd3c27785c945e57d36f8",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eab04.10e", 0, 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eab05.10g", 0, 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064e01.2f", 0, 0x10000, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_ubc.nv", 0, 0x80, 0x31c5504fu, "fa6ed1860122552e94abb27a6ea75f4cb8054e76",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

static const RomTrozo t_ssridersuda[] = {
    { "064uda02.8e", 0, 0x40000, 0x5129a6b7u, "8892d7043e7b0aee9eaffde9fa9bfd9bbfb7f15f",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x0 },
    { "064uda03.8g", 0, 0x40000, 0x9f887214u, "f5e22230b7dca42242f3f244e45e67a4bbbdb65f",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x40000, 0x1 },
    { "064eab04.10e", 0, 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "064eab05.10g", 0, 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76",
      KT2_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "064e01.2f", 0, 0x10000, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338",
      KT2_REG_Z80, ROM_LINEAL, 0, 0x0, 0x10000, 0x0 },
    { "ssriders_uda.nv", 0, 0x80, 0x148c6d64u, "38016ba7e29f821a4c0de67a7ddc686d307e4659",
      KT2_REG_EEPROM, ROM_LINEAL, 0, 0x0, 0x80, 0x0 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1991", ssriders,    NULL,       kt2_maquina, 4, 2, 0,             "Konami", "Sunset Riders (4 Players ver EAC)", 0),
    GAME("1991", ssridersabd, "ssriders", kt2_maquina, 2, 2, KT2_CON_START, "Konami", "Sunset Riders (2 Players ver ABD)", 0),
    GAME("1991", ssridersadd, "ssriders", kt2_maquina, 4, 2, KT2_CON_START, "Konami", "Sunset Riders (4 Players ver ADD)", 0),
    GAME("1991", ssriderseaa, "ssriders", kt2_maquina, 4, 2, 0,             "Konami", "Sunset Riders (4 Players ver EAA)", 0),
    GAME("1991", ssridersebc, "ssriders", kt2_maquina, 2, 2, KT2_CON_START, "Konami", "Sunset Riders (2 Players ver EBC)", 0),
    GAME("1991", ssridersebd, "ssriders", kt2_maquina, 2, 2, KT2_CON_START, "Konami", "Sunset Riders (2 Players ver EBD)", 0),
    GAME("1991", ssridersjac, "ssriders", kt2_maquina, 4, 2, 0,             "Konami", "Sunset Riders (4 Players ver JAC)", 0),
    GAME("1991", ssridersjad, "ssriders", kt2_maquina, 4, 2, 0,             "Konami", "Sunset Riders (4 Players ver JAD)", 0),
    GAME("1991", ssridersjbd, "ssriders", kt2_maquina, 2, 2, KT2_CON_START, "Konami", "Sunset Riders (2 Players ver JBD)", 0),
    GAME("1991", ssridersuab, "ssriders", kt2_maquina, 4, 2, 0,             "Konami", "Sunset Riders (4 Players ver UAB)", 0),
    GAME("1991", ssridersuac, "ssriders", kt2_maquina, 4, 2, 0,             "Konami", "Sunset Riders (4 Players ver UAC)", 0),
    GAME("1991", ssridersubc, "ssriders", kt2_maquina, 2, 2, KT2_CON_START, "Konami", "Sunset Riders (2 Players ver UBC)", 0),
    GAME("1991", ssridersuda, "ssriders", kt2_maquina, 4, 2, KT2_CON_START, "Konami", "Sunset Riders (4 Players ver UDA)", 0),
};

const ArcadeSets kt2_roms = { "ssriders", sets, 13, comunes, ROM_N(comunes), NULL, 0, NULL, 0 };
