/*
 * Tabla de sets de strider. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/strider/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "cps1_load.h"

static const RomTrozo t_strider[] = {
    { "30.11f", 0, 0x20000, 0xda997474u, "3e4ac98f9a6967d61899281b31c7de779723397b",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "35.11h", 0, 0x20000, 0x5463aaa3u, "e2d07ec2d818e9a2e2d7a77ff0309ae4011c0083",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "31.12f", 0, 0x20000, 0xd20786dbu, "c9c75488e6bb37cfd0d56073faf87ff5713bc9a0",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "36.12h", 0, 0x20000, 0x21aa2863u, "446dc9280630318deb423531210a4eedfb4adfa6",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "st-14.8h", 0, 0x80000, 0x9b3cfc08u, "a7d7f270a097437affa845d80bed82a1fa874878",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "st-2.8a", 0, 0x80000, 0x4eee9aeau, "5e619fd5f3f1181e32a8fd9dbb4661d74ff8a484",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "st-11.10a", 0, 0x80000, 0x2d7f21e4u, "593cec513de40ff802084d54313bb25a4561e25d",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "st-5.4a", 0, 0x80000, 0x7705aa46u, "6cbfa30b2852fd117d117beefba434ce41d24c2f",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "st-9.6a", 0, 0x80000, 0x5b18b722u, "cf71c62348ca6b404279e87a6686cb3a842eb381",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "st-1.7a", 0, 0x80000, 0x005f000bu, "e6f65af7cc3295be9efaaded352e7ae6320b4133",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200000 },
    { "st-10.9a", 0, 0x80000, 0xb9441519u, "bb0926dc484dae4f64c5e5a6bce20afdc7aeba55",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200002 },
    { "st-4.3a", 0, 0x80000, 0xb7d04e8bu, "5c5a079baa694927c33d0e0c23e5ff09d6c9d985",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200004 },
    { "st-8.5a", 0, 0x80000, 0x6b4713b4u, "759b8b1fc7a5c4b00d74a27c2dd11667db44b09e",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200006 },
    { "09.12b", 0, 0x10000, 0x2ed403bcu, "4ce863ea40d789db5a7cfce91d2c7c720deb9be5",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "09.12b", 0, 0x10000, 0x2ed403bcu, "4ce863ea40d789db5a7cfce91d2c7c720deb9be5",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "18.11c", 0, 0x20000, 0x4386bc80u, "fb2b261995aeacfa13e7ee40b1a973dfb178f015",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "19.12c", 0, 0x20000, 0x444536d7u, "a14f5de2f6b5b29ae5161dca1f8c08c566301a91",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_striderj[] = {
    { "sth_36.12f", 0, 0x20000, 0x53c7b006u, "30daa256a32b209b907e5d916a82068017862a01",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "sth_42.12h", 0, 0x20000, 0x4037f65fu, "490b9fb15f80772316101ea15e61ab32f42feaec",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "sth_37.13f", 0, 0x20000, 0x80e8877du, "806a62c03007efe6d58fb24dac467d4fc39bb96a",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "sth_43.13h", 0, 0x20000, 0x6b3fa466u, "6a3c9bd491eecf864971f7fdf02d01112d5ef7dd",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "sth_34.10f", 0, 0x20000, 0xbea770b5u, "b1d3111c8878708b6d0589d6bdfd3b380842d98b",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "sth_40.10h", 0, 0x20000, 0x43b922dcu, "441c932080ae2b19e3834e7173d46be2e8762119",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "sth_35.11f", 0, 0x20000, 0x5cc429dau, "1d3593444d556fcb7b209ef254b7733cb32dc502",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0xc0000 },
    { "sth_41.11h", 0, 0x20000, 0x50af457fu, "fb7248e41c09f137c929a2bd9ef17591f48b7009",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0xc0001 },
    { "sth_09.4b", 0, 0x20000, 0x1ef6bfbdu, "5e66168e2526b4b4569d9dabacd5602181b23874",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x0 },
    { "sth_01.4a", 0, 0x20000, 0x1e21b0c1u, "2ac543dccefa7e2438d7eb53cdf2e6aff09c735b",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x1 },
    { "sth_13.9b", 0, 0x20000, 0x063263aeu, "38ea256f9a0f3fd6786d21c8b540030b73742971",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x2 },
    { "sth_05.9a", 0, 0x20000, 0xec9f8714u, "8eb2b92ad576849b8049f9c90b850f74c2a5cba2",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x3 },
    { "sth_24.5e", 0, 0x20000, 0x6356f4d2u, "8d6786e07dba3e59a609c1a13be8685e4fdb8879",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x4 },
    { "sth_17.5c", 0, 0x20000, 0xb4f73d86u, "0ffbcc93ce7eadfd29255a15bc5cbd6e24f98759",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x5 },
    { "sth_38.8h", 0, 0x20000, 0xee5abfc2u, "1c162bc09991f1082b4d9d22fbce13f2c08e0ceb",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x6 },
    { "sth_32.8f", 0, 0x20000, 0x44a206a3u, "67ec4b9cf3ff181c8c4c4751a1d2e8ee8e56278a",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x7 },
    { "sth_10.5b", 0, 0x20000, 0xdf3dd3bcu, "648218f94ecda25873103ac4e2d7132c79f1c5b2",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100000 },
    { "sth_02.5a", 0, 0x20000, 0xc75f9ea0u, "e9268bfa6f5254935fda726ab4b5d9acb0f1942a",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100001 },
    { "sth_14.10b", 0, 0x20000, 0x6c03e19du, "83f892df551ea79534288643b07613a3c595d526",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100002 },
    { "sth_06.10a", 0, 0x20000, 0xd84f5478u, "c3812056ff2563a43d11746ec8327700f370a053",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100003 },
    { "sth_25.7e", 0, 0x20000, 0x921e506au, "fd2b5e2121c2adedcb0325b4159273506dab27e8",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100004 },
    { "sth_18.7c", 0, 0x20000, 0x5b318956u, "b1415472bf45787219b3b7680057910b210d57f5",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100005 },
    { "sth_39.9h", 0, 0x20000, 0x9321d6aau, "acec3c880d29692cf010540c120b9092d7dd8ce9",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100006 },
    { "sth_33.9f", 0, 0x20000, 0xb47ddfc7u, "12388c37abdde85d63305f86244fc3c07f8b6b0c",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100007 },
    { "sth_11.7b", 0, 0x20000, 0x2484f241u, "28c48526ec2577119cc3207e92138749124b5959",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200000 },
    { "sth_03.7a", 0, 0x20000, 0xaaa07245u, "64a1b75b7613c1949eee6f9ba865dbdd7ec34413",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200001 },
    { "sth_15.11b", 0, 0x20000, 0xe415d943u, "12069d02d3a6afa9241222b48420daaf97874271",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200002 },
    { "sth_07.11a", 0, 0x20000, 0x97d072d2u, "fb0e10464a878ec6c0f3e6c6ddb0ea542bfb87a8",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200003 },
    { "sth_26.8e", 0, 0x20000, 0x0ebfcb02u, "a7238e1c76dbc2de1b7ae0d2cc532170cd1ab6c2",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200004 },
    { "sth_19.8c", 0, 0x20000, 0x257ce683u, "762f22b5ba24864d69dda303310a310d8dbfcc1c",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200005 },
    { "sth_28.10e", 0, 0x20000, 0x98ac8cd1u, "53dbe418d5cb7af5ef4be91e5e6bcd4474d2fdfe",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200006 },
    { "sth_21.10c", 0, 0x20000, 0x538d9423u, "418ea54d6582723d3e568364787862a6df2d1523",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200007 },
    { "sth_12.8b", 0, 0x20000, 0xf670a477u, "de5154ca093a9e5f9adb836d9a933d14e939180d",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300000 },
    { "sth_04.8a", 0, 0x20000, 0x853d3e01u, "422cc9f539e79c2a9b3bda47eb1fc714d79838d1",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300001 },
    { "sth_16.12b", 0, 0x20000, 0x4092019fu, "2173e72a8325d12da70666bdc279409b23fb7024",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300002 },
    { "sth_08.12a", 0, 0x20000, 0x2ce9b4c7u, "f267d323c9310433852e3308b36100440bee33d7",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300003 },
    { "sth_27.9e", 0, 0x20000, 0xf82c88d9u, "200bd025800eb20c4a15af17e7c3effbfa6f00fa",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300004 },
    { "sth_20.9c", 0, 0x20000, 0xeb584dd4u, "aeee39c0fc9f234249253b14de88a8da494b18d0",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300005 },
    { "sth_29.11e", 0, 0x20000, 0x34ae2997u, "9449eb9c85b7cb4a12aa06cb65a9d849a528e633",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300006 },
    { "sth_22.11c", 0, 0x20000, 0x78dd9c48u, "35fbf3ca21f56c9899283ba08c89c0faf7a8f717",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300007 },
    { "sth_23.13c", "09.12b", 0x10000, 0x2ed403bcu, "4ce863ea40d789db5a7cfce91d2c7c720deb9be5",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "sth_23.13c", "09.12b", 0x10000, 0x2ed403bcu, "4ce863ea40d789db5a7cfce91d2c7c720deb9be5",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "sth_30.12e", "18.11c", 0x20000, 0x4386bc80u, "fb2b261995aeacfa13e7ee40b1a973dfb178f015",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "sth_31.13e", "19.12c", 0x20000, 0x444536d7u, "a14f5de2f6b5b29ae5161dca1f8c08c566301a91",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_striderua[] = {
    { "30.11f", 0, 0x20000, 0x66aec273u, "576b1e9062874e68d68f8725949c151509eb6d56",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "35.11h", 0, 0x20000, 0x50e0e865u, "201ef385c228c124ed9412002233a501ea514efd",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "31.12f", 0, 0x20000, 0xeae93bd1u, "b320a00b67ea3c7fffc6c37d57863163975f7b80",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "36.12h", 0, 0x20000, 0xb904a31du, "5509d1024151eb8548fd1b29e6c0c95775c61364",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "st-14.8h", 0, 0x80000, 0x9b3cfc08u, "a7d7f270a097437affa845d80bed82a1fa874878",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "st-2.8a", 0, 0x80000, 0x4eee9aeau, "5e619fd5f3f1181e32a8fd9dbb4661d74ff8a484",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "st-11.10a", 0, 0x80000, 0x2d7f21e4u, "593cec513de40ff802084d54313bb25a4561e25d",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "st-5.4a", 0, 0x80000, 0x7705aa46u, "6cbfa30b2852fd117d117beefba434ce41d24c2f",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "st-9.6a", 0, 0x80000, 0x5b18b722u, "cf71c62348ca6b404279e87a6686cb3a842eb381",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "st-1.7a", 0, 0x80000, 0x005f000bu, "e6f65af7cc3295be9efaaded352e7ae6320b4133",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200000 },
    { "st-10.9a", 0, 0x80000, 0xb9441519u, "bb0926dc484dae4f64c5e5a6bce20afdc7aeba55",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200002 },
    { "st-4.3a", 0, 0x80000, 0xb7d04e8bu, "5c5a079baa694927c33d0e0c23e5ff09d6c9d985",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200004 },
    { "st-8.5a", 0, 0x80000, 0x6b4713b4u, "759b8b1fc7a5c4b00d74a27c2dd11667db44b09e",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200006 },
    { "09.12b", 0, 0x10000, 0x08d63519u, "c120ecfe25c3c50bc51bc7d5a9ef1c8ca6591240",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "09.12b", 0, 0x10000, 0x08d63519u, "c120ecfe25c3c50bc51bc7d5a9ef1c8ca6591240",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "18.11c", 0, 0x20000, 0x4386bc80u, "fb2b261995aeacfa13e7ee40b1a973dfb178f015",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "19.12c", 0, 0x20000, 0x444536d7u, "a14f5de2f6b5b29ae5161dca1f8c08c566301a91",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_strideruc[] = {
    { "34.8f", 0, 0x80000, 0xe0fb5657u, "6c7f668220de80169feea35371aff363f67f7b0c",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x0 },
    { "33.6f", "st-14.8h", 0x80000, 0x9b3cfc08u, "a7d7f270a097437affa845d80bed82a1fa874878",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "6.8a", "st-2.8a", 0x80000, 0x4eee9aeau, "5e619fd5f3f1181e32a8fd9dbb4661d74ff8a484",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "8.10a", "st-11.10a", 0x80000, 0x2d7f21e4u, "593cec513de40ff802084d54313bb25a4561e25d",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "5.7a", "st-5.4a", 0x80000, 0x7705aa46u, "6cbfa30b2852fd117d117beefba434ce41d24c2f",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "7.9a", "st-9.6a", 0x80000, 0x5b18b722u, "cf71c62348ca6b404279e87a6686cb3a842eb381",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "15.8c", "st-1.7a", 0x80000, 0x005f000bu, "e6f65af7cc3295be9efaaded352e7ae6320b4133",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200000 },
    { "17.10c", "st-10.9a", 0x80000, 0xb9441519u, "bb0926dc484dae4f64c5e5a6bce20afdc7aeba55",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200002 },
    { "14.7c", "st-4.3a", 0x80000, 0xb7d04e8bu, "5c5a079baa694927c33d0e0c23e5ff09d6c9d985",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200004 },
    { "16.9c", "st-8.5a", 0x80000, 0x6b4713b4u, "759b8b1fc7a5c4b00d74a27c2dd11667db44b09e",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200006 },
    { "9.12a", 0, 0x10000, 0x08d63519u, "c120ecfe25c3c50bc51bc7d5a9ef1c8ca6591240",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "9.12a", 0, 0x10000, 0x08d63519u, "c120ecfe25c3c50bc51bc7d5a9ef1c8ca6591240",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "18.11c", 0, 0x20000, 0x4386bc80u, "fb2b261995aeacfa13e7ee40b1a973dfb178f015",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "19.12c", 0, 0x20000, 0x444536d7u, "a14f5de2f6b5b29ae5161dca1f8c08c566301a91",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1989", strider,   NULL,      cps1_10mhz, 2, 3, 0, "Capcom",           "Strider (USA, B-Board 89624B-2)",                                     0),
    GAME("1989", striderj,  "strider", cps1_10mhz, 2, 3, 0, "Capcom",           "Strider Hiryu (Japan)",                                               0),
    GAME("1989", striderua, "strider", cps1_10mhz, 2, 3, 0, "Capcom",           "Strider (USA, B-Board 89624B-3)",                                     0),
    GAME("1989", strideruc, "strider", cps1_10mhz, 2, 3, 0, "bootleg (Capcom)", "Strider (USA, B-Board 90629B-3, buggy Street Fighter II conversion)", 0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "4 mon = 1 créd", "3 mon = 1 créd", "2 mon = 1 créd", "1 mon = 1 créd", "1 mon = 2 créd", "1 mon = 3 créd", "1 mon = 4 créd", "1 mon = 6 créd" };
static const uint8_t b0[] = { 0x00, 0x01, 0x02, 0x07, 0x06, 0x05, 0x04, 0x03 };
static const uint8_t b1[] = { 0x00, 0x08, 0x10, 0x38, 0x30, 0x28, 0x20, 0x18 };
static const char *const v1[] = { "De un jugador", "De dos jugadores", "Mesa" };
static const uint8_t b2[] = { 0xC0, 0x80, 0x00 };
static const char *const v2[] = { "1 (fácil)", "2", "3", "4 (normal)", "5", "6", "7", "8 (difícil)" };
static const uint8_t b3[] = { 0x04, 0x05, 0x06, 0x07, 0x03, 0x02, 0x01, 0x00 };
static const char *const v3[] = { "20K, 40K, cada 60K", "30K, 50K, cada 70K", "20K y 60K", "30K y 60K" };
static const uint8_t b4[] = { 0x30, 0x20, 0x10, 0x00 };
static const char *const v4[] = { "-3", "-1", "Normal" };
static const uint8_t b5[] = { 0xC0, 0x00, 0x80 };
static const char *const v5[] = { "2", "3", "4", "5" };
static const uint8_t b6[] = { 0x00, 0x03, 0x02, 0x01 };
static const char *const v6[] = { "No", "Sí" };
static const uint8_t b7[] = { 0x04, 0x00 };
static const uint8_t b8[] = { 0x08, 0x00 };
static const uint8_t b9[] = { 0x10, 0x00 };
static const uint8_t b10[] = { 0x00, 0x20 };
static const uint8_t b11[] = { 0x00, 0x40 };
static const char *const v7[] = { "Juego", "Prueba" };
static const uint8_t b12[] = { 0x80, 0x00 };

static const ArcadeDip dips0[] = {
    { "monedas_a", "Monedas A", 0, 0x07, 0x07, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "monedas_b", "Monedas B", 0, 0x38, 0x38, 0, 0x00, 0x00, ROM_N(b1), v0, b1 },
    { "mueble", "Mueble", 0, 0xC0, 0xC0, 0, 0x00, 0x00, ROM_N(b2), v1, b2 },
    { "dificultad", "Dificultad", 1, 0x07, 0x05, 0, 0x00, 0x00, ROM_N(b3), v2, b3 },
    { "vida_extra", "Vida extra", 1, 0x30, 0x00, 0, 0x00, 0x00, ROM_N(b4), v3, b4 },
    { "dificultad_al_morir", "Dificultad al morir", 1, 0xC0, 0x80, 0, 0x00, 0x00, ROM_N(b5), v4, b5 },
    { "vidas", "Vidas", 2, 0x03, 0x03, 0, 0x00, 0x00, ROM_N(b6), v5, b6 },
    { "congelar_la_imagen", "Congelar la imagen", 2, 0x04, 0x04, 0, 0x00, 0x00, ROM_N(b7), v6, b7 },
    { "juego_libre", "Juego libre", 2, 0x08, 0x08, 0, 0x00, 0x00, ROM_N(b8), v6, b8 },
    { "pantalla_volteada", "Pantalla volteada", 2, 0x10, 0x10, 0, 0x00, 0x00, ROM_N(b9), v6, b9 },
    { "sonido_en_atraccion", "Sonido en atracción", 2, 0x20, 0x20, 0, 0x00, 0x00, ROM_N(b10), v6, b10 },
    { "se_puede_continuar", "Se puede continuar", 2, 0x40, 0x40, 0, 0x00, 0x00, ROM_N(b11), v6, b11 },
    { "modo", "Modo", 2, 0x80, 0x80, 0, 0x00, 0x00, ROM_N(b12), v7, b12 },
};

static const ArcadeDip dips1[] = {
    { "monedas_a", "Monedas A", 0, 0x07, 0x07, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "monedas_b", "Monedas B", 0, 0x38, 0x38, 0, 0x00, 0x00, ROM_N(b1), v0, b1 },
    { "mueble", "Mueble", 0, 0xC0, 0xC0, 0, 0x00, 0x00, ROM_N(b2), v1, b2 },
    { "dificultad", "Dificultad", 1, 0x07, 0x05, 0, 0x00, 0x00, ROM_N(b3), v2, b3 },
    { "inicio_2_mon_seguir_1", "Inicio 2 mon, seguir 1", 1, 0x08, 0x08, 0, 0x00, 0x00, ROM_N(b8), v6, b8 },
    { "vida_extra", "Vida extra", 1, 0x30, 0x00, 0, 0x00, 0x00, ROM_N(b4), v3, b4 },
    { "dificultad_al_morir", "Dificultad al morir", 1, 0xC0, 0x80, 0, 0x00, 0x00, ROM_N(b5), v4, b5 },
    { "vidas", "Vidas", 2, 0x03, 0x03, 0, 0x00, 0x00, ROM_N(b6), v5, b6 },
    { "congelar_la_imagen", "Congelar la imagen", 2, 0x04, 0x04, 0, 0x00, 0x00, ROM_N(b7), v6, b7 },
    { "juego_libre", "Juego libre", 2, 0x08, 0x08, 0, 0x00, 0x00, ROM_N(b8), v6, b8 },
    { "pantalla_volteada", "Pantalla volteada", 2, 0x10, 0x10, 0, 0x00, 0x00, ROM_N(b9), v6, b9 },
    { "sonido_en_atraccion", "Sonido en atracción", 2, 0x20, 0x20, 0, 0x00, 0x00, ROM_N(b10), v6, b10 },
    { "se_puede_continuar", "Se puede continuar", 2, 0x40, 0x40, 0, 0x00, 0x00, ROM_N(b11), v6, b11 },
    { "modo", "Modo", 2, 0x80, 0x80, 0, 0x00, 0x00, ROM_N(b12), v7, b12 },
};

static const ArcadeDips dips[] = {
    { "strider striderj", dips0, ROM_N(dips0) },
    { "striderua strideruc", dips1, ROM_N(dips1) },
};
static const char *const bancos[] = { "DSWA", "DSWB", "DSWC" };

const ArcadeSets cps1_roms = { "strider", sets, 4, NULL, 0, bancos, ROM_N(bancos), dips, ROM_N(dips) };
