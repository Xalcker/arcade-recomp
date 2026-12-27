/*
 * Tabla de sets de nemo. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/nemo/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "cps1_load.h"

static const RomTrozo t_nemo[] = {
    { "nme_30a.11f", 0, 0x20000, 0xd2c03e56u, "df468e3b5deba01a6825b742f1cc87bfb26c1981",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "nme_35a.11h", 0, 0x20000, 0x5fd31661u, "12f92a7255e8cae6975452db956670cf72d51768",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "nme_31a.12f", 0, 0x20000, 0xb2bd4f6fu, "82a59b5f36cb4c23dca05297e2a643842fc12609",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "nme_36a.12h", 0, 0x20000, 0xee9450e3u, "a5454268ef58533e71fe07167b4c3fd263363f77",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "nm-32m.8h", 0, 0x80000, 0xd6d1add3u, "61c3013d322dbb7622cca032adcd020ba318e885",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "nm-5m.7a", 0, 0x80000, 0x487b8747u, "f14339b02b8f7ec2002632349e88fed4afc30050",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "nm-7m.9a", 0, 0x80000, 0x203dc8c6u, "d52577500e822b89904d1510d559f8575c2aaa78",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "nm-1m.3a", 0, 0x80000, 0x9e878024u, "9a5ce3a6a7952a8954d0709b9473db9253793d70",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "nm-3m.5a", 0, 0x80000, 0xbb01e6b6u, "3883e28f721d0278b2f4f877a804e95ee14f53e4",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "nme_09.12b", 0, 0x10000, 0x0f4b0581u, "2e5a2885149c632abfaf4292a1bf032c13c8da6c",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "nme_09.12b", 0, 0x10000, 0x0f4b0581u, "2e5a2885149c632abfaf4292a1bf032c13c8da6c",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "nme_18.11c", 0, 0x20000, 0xbab333d4u, "c1d0fb61ec46f17eb7edf69e1ad5ac91b5d51daa",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "nme_19.12c", 0, 0x20000, 0x2650a0a8u, "e9e8cc1b27a2cb3e87124061fabcf42982f0611f",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_nemoj[] = {
    { "nmj_36a.12f", 0, 0x20000, 0xdaeceabbu, "ebd44922be9d07a3d3411af52edee8a60cb11dad",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "nmj_42a.12h", 0, 0x20000, 0x55024740u, "4bacbd191bb435de5dc548ac7fa16ed286bd2d3b",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "nmj_37a.13f", 0, 0x20000, 0x619068b6u, "2507c6f77a06a80f913c848dcb6816bcbf4bba8a",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "nmj_43a.13h", 0, 0x20000, 0xa948a53bu, "65c2abf321cf8b171bbfbb51ed57bc99eb552ca9",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "nmj_34.10f", 0, 0x20000, 0x5737feedu, "2635715cc21381e9f0a4ae4227eb5896886ee3e2",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "nmj_40.10h", 0, 0x20000, 0x8a4099f3u, "d1af73d8992aa9ef6dcd729675a2fbea8c290311",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "nmj_35.11f", 0, 0x20000, 0xbd11a7f8u, "1c09db7cbd132866d4f08720cdd60707069f8580",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0xc0000 },
    { "nmj_41.11h", 0, 0x20000, 0x6309603du, "51bee785ddb87340ad56960ad816c0513bc93eb8",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0xc0001 },
    { "nmj_09.4b", 0, 0x20000, 0x9d60d286u, "69ea9d584d735c3629e1c017cbd966df264e4324",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x0 },
    { "nmj_01.4a", 0, 0x20000, 0x8a83f7c4u, "ef24f47517d22dfecd3e6b5ef76e38073f6b81ba",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x1 },
    { "nmj_13.9b", 0, 0x20000, 0xa4909fe0u, "6b1a0e8c2bd2979f7fcc363a86de28d3e365709c",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x2 },
    { "nmj_05.9a", 0, 0x20000, 0x16db1e61u, "76ff93edd4d40a2527744585a87052a3fc0c77f6",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x3 },
    { "nmj_24.5e", 0, 0x20000, 0x3312c648u, "9e4f584fa360de16d42d65619dbe9426d4322c00",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x4 },
    { "nmj_17.5c", 0, 0x20000, 0xccfc50e2u, "a238f050d11e925b1c0037bb860289ab746b7039",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x5 },
    { "nmj_38.8h", 0, 0x20000, 0xae98a997u, "d2d499395e43aa85d9098966d04fde6bd055900b",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x6 },
    { "nmj_32.8f", 0, 0x20000, 0xb3704ddeu, "d107fecb45f34e877faabffcdaba437935754906",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x7 },
    { "nmj_10.5b", 0, 0x20000, 0x33c1388cu, "cd1ec3e8d6d2b5a65648c749426ec4e254f93d8c",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100000 },
    { "nmj_02.5a", 0, 0x20000, 0x84c69469u, "700cf7be644056b1dbc5d8bed37caf6383a81cfe",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100001 },
    { "nmj_14.10b", 0, 0x20000, 0x66612270u, "0c996571459ac44d5ca5683bdcb6a6f08dd83480",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100002 },
    { "nmj_06.10a", 0, 0x20000, 0x8b9bcf95u, "e03c6dc4946a37bdab68d929722b1e10a2aca31a",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100003 },
    { "nmj_25.7e", 0, 0x20000, 0xacfc84d2u, "4cd9f3bc32ef62cb3b414de68db34f950d10f406",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100004 },
    { "nmj_18.7c", 0, 0x20000, 0x4347deedu, "fdd9b3f1ddad42464dcc7298e5b740ffe1622343",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100005 },
    { "nmj_39.9h", 0, 0x20000, 0x6a274ecdu, "66259fd6e71cfdb618c189b7f18749a996aacfdf",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100006 },
    { "nmj_33.9f", 0, 0x20000, 0xc469dc74u, "d06956eef5f9b31779f218d597a1a504c1e16bad",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100007 },
    { "nmj_23.13b", 0, 0x10000, 0x8d3c5a42u, "cc7477da80f3d08cf014379318e39cb75b5d3205",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "nmj_23.13b", 0, 0x10000, 0x8d3c5a42u, "cc7477da80f3d08cf014379318e39cb75b5d3205",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "nmj_30.12c", "nme_18.11c", 0x20000, 0xbab333d4u, "c1d0fb61ec46f17eb7edf69e1ad5ac91b5d51daa",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "nmj_31.13c", "nme_19.12c", 0x20000, 0x2650a0a8u, "e9e8cc1b27a2cb3e87124061fabcf42982f0611f",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_nemoja[] = {
    { "nmj_36a.12f", 0, 0x20000, 0xdaeceabbu, "ebd44922be9d07a3d3411af52edee8a60cb11dad",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "nmj_42a.12h", 0, 0x20000, 0x55024740u, "4bacbd191bb435de5dc548ac7fa16ed286bd2d3b",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "nmj_37a.13f", 0, 0x20000, 0x619068b6u, "2507c6f77a06a80f913c848dcb6816bcbf4bba8a",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "nmj_43a.13h", 0, 0x20000, 0xa948a53bu, "65c2abf321cf8b171bbfbb51ed57bc99eb552ca9",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "nm_34.10f", 0, 0x20000, 0x5737feedu, "2635715cc21381e9f0a4ae4227eb5896886ee3e2",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "nm_40.10h", 0, 0x20000, 0x8a4099f3u, "d1af73d8992aa9ef6dcd729675a2fbea8c290311",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "nm_35.11f", 0, 0x20000, 0xbd11a7f8u, "1c09db7cbd132866d4f08720cdd60707069f8580",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0xc0000 },
    { "nm_41.11h", 0, 0x20000, 0x6309603du, "51bee785ddb87340ad56960ad816c0513bc93eb8",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0xc0001 },
    { "nm_09.4b", 0, 0x20000, 0x9d60d286u, "69ea9d584d735c3629e1c017cbd966df264e4324",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x0 },
    { "nm_01.4a", 0, 0x20000, 0x8a83f7c4u, "ef24f47517d22dfecd3e6b5ef76e38073f6b81ba",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x1 },
    { "nm_13.9b", 0, 0x20000, 0xa4909fe0u, "6b1a0e8c2bd2979f7fcc363a86de28d3e365709c",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x2 },
    { "nm_05.9a", 0, 0x20000, 0x16db1e61u, "76ff93edd4d40a2527744585a87052a3fc0c77f6",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x3 },
    { "nm_24.5e", 0, 0x20000, 0x3312c648u, "9e4f584fa360de16d42d65619dbe9426d4322c00",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x4 },
    { "nm_17.5c", 0, 0x20000, 0xccfc50e2u, "a238f050d11e925b1c0037bb860289ab746b7039",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x5 },
    { "nm_38.8h", 0, 0x20000, 0xae98a997u, "d2d499395e43aa85d9098966d04fde6bd055900b",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x6 },
    { "nm_32.8f", 0, 0x20000, 0xb3704ddeu, "d107fecb45f34e877faabffcdaba437935754906",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x7 },
    { "nm_10.5b", 0, 0x20000, 0x33c1388cu, "cd1ec3e8d6d2b5a65648c749426ec4e254f93d8c",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100000 },
    { "nm_02.5a", 0, 0x20000, 0x84c69469u, "700cf7be644056b1dbc5d8bed37caf6383a81cfe",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100001 },
    { "nm_14.10b", 0, 0x20000, 0x66612270u, "0c996571459ac44d5ca5683bdcb6a6f08dd83480",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100002 },
    { "nm_06.10a", 0, 0x20000, 0x8b9bcf95u, "e03c6dc4946a37bdab68d929722b1e10a2aca31a",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100003 },
    { "nm_25.7e", 0, 0x20000, 0xacfc84d2u, "4cd9f3bc32ef62cb3b414de68db34f950d10f406",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100004 },
    { "nm_18.7c", 0, 0x20000, 0x4347deedu, "fdd9b3f1ddad42464dcc7298e5b740ffe1622343",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100005 },
    { "nm_39.9h", 0, 0x20000, 0x6a274ecdu, "66259fd6e71cfdb618c189b7f18749a996aacfdf",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100006 },
    { "nm_33.9f", 0, 0x20000, 0xc469dc74u, "d06956eef5f9b31779f218d597a1a504c1e16bad",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100007 },
    { "nm_23.13b", 0, 0x10000, 0x8d3c5a42u, "cc7477da80f3d08cf014379318e39cb75b5d3205",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "nm_23.13b", 0, 0x10000, 0x8d3c5a42u, "cc7477da80f3d08cf014379318e39cb75b5d3205",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "nm_30.12c", "nme_18.11c", 0x20000, 0xbab333d4u, "c1d0fb61ec46f17eb7edf69e1ad5ac91b5d51daa",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "nm_31.13c", "nme_19.12c", 0x20000, 0x2650a0a8u, "e9e8cc1b27a2cb3e87124061fabcf42982f0611f",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_nemor1[] = {
    { "nme_30.11f", 0, 0x20000, 0x71b333dbu, "8bd8b62d8fef2ad9d2788ccf46e89da953e5817c",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "nme_35.11h", 0, 0x20000, 0xd153bc18u, "2b4a9a50081d403a6485b7311e179a31b659b74d",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "nme_31.12f", 0, 0x20000, 0x7e83dbd2u, "d4c7e3786faab4dd9ded3c1a8f6fea114d423e64",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "nme_36.12h", 0, 0x20000, 0x6aeeec81u, "d7dce52d0f2225d844d852d2c3e81a48cb53a43d",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "nm-32m.8h", 0, 0x80000, 0xd6d1add3u, "61c3013d322dbb7622cca032adcd020ba318e885",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "nm-5m.7a", 0, 0x80000, 0x487b8747u, "f14339b02b8f7ec2002632349e88fed4afc30050",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "nm-7m.9a", 0, 0x80000, 0x203dc8c6u, "d52577500e822b89904d1510d559f8575c2aaa78",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "nm-1m.3a", 0, 0x80000, 0x9e878024u, "9a5ce3a6a7952a8954d0709b9473db9253793d70",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "nm-3m.5a", 0, 0x80000, 0xbb01e6b6u, "3883e28f721d0278b2f4f877a804e95ee14f53e4",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "nme_09.12b", 0, 0x10000, 0x0f4b0581u, "2e5a2885149c632abfaf4292a1bf032c13c8da6c",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "nme_09.12b", 0, 0x10000, 0x0f4b0581u, "2e5a2885149c632abfaf4292a1bf032c13c8da6c",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "nme_18.11c", 0, 0x20000, 0xbab333d4u, "c1d0fb61ec46f17eb7edf69e1ad5ac91b5d51daa",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "nme_19.12c", 0, 0x20000, 0x2650a0a8u, "e9e8cc1b27a2cb3e87124061fabcf42982f0611f",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1990", nemo,   NULL,   cps1_10mhz, 2, 3, 0, "Capcom", "Nemo (World 901130)",                     0),
    GAME("1990", nemoj,  "nemo", cps1_10mhz, 2, 3, 0, "Capcom", "Nemo (Japan 901120, 88622B-3 ROM board)", 0),
    GAME("1990", nemoja, "nemo", cps1_10mhz, 2, 3, 0, "Capcom", "Nemo (Japan 901120, 89625B-1 ROM board)", 0),
    GAME("1990", nemor1, "nemo", cps1_10mhz, 2, 3, 0, "Capcom", "Nemo (World 901109)",                     0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "4 mon = 1 créd", "3 mon = 1 créd", "2 mon = 1 créd", "1 mon = 1 créd", "1 mon = 2 créd", "1 mon = 3 créd", "1 mon = 4 créd", "1 mon = 6 créd" };
static const uint8_t b0[] = { 0x00, 0x01, 0x02, 0x07, 0x06, 0x05, 0x04, 0x03 };
static const uint8_t b1[] = { 0x00, 0x08, 0x10, 0x38, 0x30, 0x28, 0x20, 0x18 };
static const char *const v1[] = { "No", "Sí" };
static const uint8_t b2[] = { 0x40, 0x00 };
static const char *const v2[] = { "0 (fácil)", "1", "2", "3 (normal)", "4", "5", "6", "7 (difícil)" };
static const uint8_t b3[] = { 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01, 0x00 };
static const char *const v3[] = { "Mínima", "Media", "Máxima" };
static const uint8_t b4[] = { 0x00, 0x18, 0x08 };
static const char *const v4[] = { "1", "2", "3", "4" };
static const uint8_t b5[] = { 0x02, 0x03, 0x01, 0x00 };
static const uint8_t b6[] = { 0x04, 0x00 };
static const uint8_t b7[] = { 0x08, 0x00 };
static const uint8_t b8[] = { 0x10, 0x00 };
static const uint8_t b9[] = { 0x20, 0x00 };
static const char *const v5[] = { "Juego", "Prueba" };
static const uint8_t b10[] = { 0x80, 0x00 };

static const ArcadeDip dips0[] = {
    { "monedas_a", "Monedas A", 0, 0x07, 0x07, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "monedas_b", "Monedas B", 0, 0x38, 0x38, 0, 0x00, 0x00, ROM_N(b1), v0, b1 },
    { "inicio_2_mon_seguir_1", "Inicio 2 mon, seguir 1", 0, 0x40, 0x40, 0, 0x00, 0x00, ROM_N(b2), v1, b2 },
    { "dificultad", "Dificultad", 1, 0x07, 0x04, 0, 0x00, 0x00, ROM_N(b3), v2, b3 },
    { "barra_de_vida", "Barra de vida", 1, 0x18, 0x18, 0, 0x00, 0x00, ROM_N(b4), v3, b4 },
    { "vidas", "Vidas", 2, 0x03, 0x03, 0, 0x00, 0x00, ROM_N(b5), v4, b5 },
    { "juego_libre", "Juego libre", 2, 0x04, 0x04, 0, 0x00, 0x00, ROM_N(b6), v1, b6 },
    { "congelar_la_imagen", "Congelar la imagen", 2, 0x08, 0x08, 0, 0x00, 0x00, ROM_N(b7), v1, b7 },
    { "pantalla_volteada", "Pantalla volteada", 2, 0x10, 0x10, 0, 0x00, 0x00, ROM_N(b8), v1, b8 },
    { "sonido_en_atraccion", "Sonido en atracción", 2, 0x20, 0x00, 0, 0x00, 0x00, ROM_N(b9), v1, b9 },
    { "se_puede_continuar", "Se puede continuar", 2, 0x40, 0x00, 0, 0x00, 0x00, ROM_N(b2), v1, b2 },
    { "modo", "Modo", 2, 0x80, 0x80, 0, 0x00, 0x00, ROM_N(b10), v5, b10 },
};

static const ArcadeDips dips[] = {
    { "nemo nemoj nemoja nemor1", dips0, ROM_N(dips0) },
};
static const char *const bancos[] = { "DSWA", "DSWB", "DSWC" };

const ArcadeSets cps1_roms = { "nemo", sets, 4, NULL, 0, bancos, ROM_N(bancos), dips, ROM_N(dips) };
