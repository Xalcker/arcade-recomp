/*
 * Tabla de sets de knights. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/knights/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "cps1_load.h"

static const RomTrozo t_knights[] = {
    { "kr_23e.8f", 0, 0x80000, 0x1b3997ebu, "724b68eff319fcdf0dd3bc1eb6662996c1f6ecd9",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x0 },
    { "kr_22.7f", 0, 0x80000, 0xd0b671a9u, "9865472c5fc3f617345e23b5de5a9ba177945b5a",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "kr-5m.3a", 0, 0x80000, 0x9e36c1a4u, "772daae74e119371dfb76fde9775bda78a8ba125",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "kr-7m.5a", 0, 0x80000, 0xc5832caeu, "a188cf401cd3a2909b377d3059f14d22ec3b0643",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "kr-1m.4a", 0, 0x80000, 0xf095be2du, "0427d1574062f277a9d04440019d5638b05de561",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "kr-3m.6a", 0, 0x80000, 0x179dfd96u, "b1844e69da7ab13474da569978d5b47deb8eb2be",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "kr-6m.7a", 0, 0x80000, 0x1f4298d2u, "4b162a7f649b0bcd676f8ca0c5eee9a1250d6452",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200000 },
    { "kr-8m.9a", 0, 0x80000, 0x37fa8751u, "b88b39d1f08621f15a5620095aef998346fa9891",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200002 },
    { "kr-2m.8a", 0, 0x80000, 0x0200bc3du, "c900b1be2b4e49b951e5c1e3fd1e19d21b82986e",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200004 },
    { "kr-4m.10a", 0, 0x80000, 0x0bb2b4e7u, "983b800925d58e4aeb4e5105f93ed5faf66d009c",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200006 },
    { "kr_09.11a", 0, 0x10000, 0x5e44d9eeu, "47a7503321be8d52b5c44af838e3bb82ee15a415",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "kr_09.11a", 0, 0x10000, 0x5e44d9eeu, "47a7503321be8d52b5c44af838e3bb82ee15a415",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "kr_18.11c", 0, 0x20000, 0xda69d15fu, "9616207e693bae85705f786cef60b9f6951b5067",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "kr_19.12c", 0, 0x20000, 0xbfc654e9u, "01b3d92e4dedf55ea3933d387c7ddb9ba2549773",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_knightsj[] = {
    { "kr_23j.8f", 0, 0x80000, 0xeae7417fu, "2ec808265a9a231922e2397d7e8f3c3841a90859",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x0 },
    { "kr_22.7f", 0, 0x80000, 0xd0b671a9u, "9865472c5fc3f617345e23b5de5a9ba177945b5a",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "kr_01.3a", "kr-5m.3a", 0x80000, 0x9e36c1a4u, "772daae74e119371dfb76fde9775bda78a8ba125",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "kr_02.4a", "kr-7m.5a", 0x80000, 0xc5832caeu, "a188cf401cd3a2909b377d3059f14d22ec3b0643",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "kr_03.5a", "kr-1m.4a", 0x80000, 0xf095be2du, "0427d1574062f277a9d04440019d5638b05de561",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "kr_04.6a", "kr-3m.6a", 0x80000, 0x179dfd96u, "b1844e69da7ab13474da569978d5b47deb8eb2be",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "kr_05.7a", "kr-6m.7a", 0x80000, 0x1f4298d2u, "4b162a7f649b0bcd676f8ca0c5eee9a1250d6452",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200000 },
    { "kr_06.8a", "kr-8m.9a", 0x80000, 0x37fa8751u, "b88b39d1f08621f15a5620095aef998346fa9891",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200002 },
    { "kr_07.9a", "kr-2m.8a", 0x80000, 0x0200bc3du, "c900b1be2b4e49b951e5c1e3fd1e19d21b82986e",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200004 },
    { "kr_08.10a", "kr-4m.10a", 0x80000, 0x0bb2b4e7u, "983b800925d58e4aeb4e5105f93ed5faf66d009c",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200006 },
    { "kr_09.12a", "kr_09.11a", 0x10000, 0x5e44d9eeu, "47a7503321be8d52b5c44af838e3bb82ee15a415",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "kr_09.12a", "kr_09.11a", 0x10000, 0x5e44d9eeu, "47a7503321be8d52b5c44af838e3bb82ee15a415",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "kr_18.11c", 0, 0x20000, 0xda69d15fu, "9616207e693bae85705f786cef60b9f6951b5067",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "kr_19.12c", 0, 0x20000, 0xbfc654e9u, "01b3d92e4dedf55ea3933d387c7ddb9ba2549773",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_knightsja[] = {
    { "krj_36.12f", 0, 0x20000, 0xad3d1a8eu, "327f9e818f1500836fc549afeffbb2a3c5aafe8c",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "krj_42.12h", 0, 0x20000, 0xe694a491u, "5a4d27c879c10032c49880019501de3e45ab1b35",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "krj_37.13f", 0, 0x20000, 0x85596094u, "74ad294de63aa6b60aa8b885c45c3d41a07ce19a",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "krj_43.13h", 0, 0x20000, 0x9198bf8fu, "aa3610600286ab25ce81705ea1319d42e7cc7f6c",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "kr_34.10f", 0, 0x20000, 0xfe6eb08du, "a67ca33895ff7f41e8521ff7b39e629048d04d30",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "kr_40.10h", 0, 0x20000, 0x1172806du, "5ad08bf9bada036d89a55f5a542ee1db22df45b2",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "kr_35.11f", 0, 0x20000, 0xf854b020u, "3d8bd0ab5e0fa2da3c868b591edff5c66f1f08ed",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0xc0000 },
    { "kr_41.11h", 0, 0x20000, 0xeb52e78du, "b9462c9d97848a6dc4d55475053824df8c9e7f02",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0xc0001 },
    { "kr_09.4b", 0, 0x20000, 0x08b76e10u, "b18833c4794ef59f8eaf7aef4d62790c3fec9d4d",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x0 },
    { "kr_01.4a", 0, 0x20000, 0x40cecf5cu, "a628199e1808664c403d0de183d1c6ae01670c57",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x1 },
    { "kr_13.9b", 0, 0x20000, 0x435aaa03u, "60af266dccab12220d7efce68887b64826aba37d",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x2 },
    { "kr_05.9a", 0, 0x20000, 0x5b8a615bu, "42aebdb7f338eac9a29380cb0b7553f0d3eaac04",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x3 },
    { "kr_24.5e", 0, 0x20000, 0xde65153eu, "f28fcde0d08634d036d07c2a699026007d19718f",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x4 },
    { "kr_17.5c", 0, 0x20000, 0xb171c968u, "cdbd7b0dc9fd2f3f027796d8f5cabf0a92a11941",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x5 },
    { "kr_38.8h", 0, 0x20000, 0xf4466bf4u, "86e1ffc354b189504ca8f96143a62344a530d267",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x6 },
    { "kr_32.8f", 0, 0x20000, 0x87380dddu, "01e864060adcdafad987c5758db593525faed589",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x7 },
    { "kr_10.5b", 0, 0x20000, 0x37006d66u, "0efec364ed5b0e121023bc3424d51241a4b208e0",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100000 },
    { "kr_02.5a", 0, 0x20000, 0xb54612e3u, "1d33cf99fdaf3bf5c8d212d1a7c71f085c6c2cd4",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100001 },
    { "kr_14.10b", 0, 0x20000, 0x0ae88766u, "5e3954b51b030d6e7cabd8f94cb849e963cc7d52",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100002 },
    { "kr_06.10a", 0, 0x20000, 0xecb1a09au, "bbd96260774f52e50377ad020fc94d1b120f0a37",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100003 },
    { "kr_25.7e", 0, 0x20000, 0x9aace189u, "95332a14dbe9d24a7e294a26530913b8cb5237f2",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100004 },
    { "kr_18.7c", 0, 0x20000, 0x09fa14a5u, "36e7412a317d5f8b528d914d7e6c3c1872eb8533",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100005 },
    { "kr_39.9h", 0, 0x20000, 0xfd8a9aebu, "a38ea74de95a78fc72c6ad165157e4c22aaa5aed",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100006 },
    { "kr_33.9f", 0, 0x20000, 0x11803e95u, "71603ba4a85967dd434d8499738014a9227d1d26",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100007 },
    { "kr_11.7b", 0, 0x20000, 0xa967ceb3u, "43cdc0e0114f7ccedc7db5cd49b9041ed1a2614f",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200000 },
    { "kr_03.7a", 0, 0x20000, 0xea10db07u, "e537f3983ac32abcef06fa45afe51f82c87bfa86",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200001 },
    { "kr_15.11b", 0, 0x20000, 0x8140b83bu, "e9cec517d84aa688d60f4201bcee00dbcdd44798",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200002 },
    { "kr_07.11a", 0, 0x20000, 0x6af10648u, "b1d6c908496b1197e23571f5230f017502d5018c",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200003 },
    { "kr_26.8e", 0, 0x20000, 0x8865d86bu, "a79b528d2f94ee350a39eb59860189809267cfad",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200004 },
    { "kr_19.8c", 0, 0x20000, 0x029f4abeu, "e0f02d18e2a51eb02cabe507fbe77031ee3e67e7",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200005 },
    { "kr_28.10e", 0, 0x20000, 0x5f84f92fu, "77b254e8159024490497533073fe302a82531835",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200006 },
    { "kr_21.10c", 0, 0x20000, 0x01b35065u, "8a98860ec453ac88a3c0fc19c117bd4131d0c97c",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x200007 },
    { "kr_12.8b", 0, 0x20000, 0x03d945b1u, "88588891422247e6ab42f35a1b91a5801b8fd5b0",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300000 },
    { "kr_04.8a", 0, 0x20000, 0xe30c8388u, "aa519f298f4156b339eb81767ca585e62dc9f4b5",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300001 },
    { "kr_16.12b", 0, 0x20000, 0x40c39d1bu, "578d081f5e1bbfdc30b286cdd5165474b3ed79f7",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300002 },
    { "kr_08.12a", 0, 0x20000, 0xd310c9e8u, "e23a4b318e7d3d6ea3bc6dd4509f49cd656d3d63",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300003 },
    { "kr_27.9e", 0, 0x20000, 0x3e041444u, "7f84158bf2466625ff50befed7e3008b8fe09f70",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300004 },
    { "kr_20.9c", 0, 0x20000, 0xbd4bffb8u, "b8f1162427a46ca9d2833390edc5723d28817a08",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300005 },
    { "kr_29.11e", 0, 0x20000, 0x1387a076u, "5fe32ee8e8557c5bc6c865b2054f3c6c2a1eae7d",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300006 },
    { "kr_22.11c", 0, 0x20000, 0xfd351922u, "7e08a9b23bf524d5fd566d81745aee1cd3a0f026",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x300007 },
    { "kr_23.13b", "kr_09.11a", 0x10000, 0x5e44d9eeu, "47a7503321be8d52b5c44af838e3bb82ee15a415",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "kr_23.13b", "kr_09.11a", 0x10000, 0x5e44d9eeu, "47a7503321be8d52b5c44af838e3bb82ee15a415",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "kr_30.12c", "kr_18.11c", 0x20000, 0xda69d15fu, "9616207e693bae85705f786cef60b9f6951b5067",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "kr_31.13c", "kr_19.12c", 0x20000, 0xbfc654e9u, "01b3d92e4dedf55ea3933d387c7ddb9ba2549773",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_knightsu[] = {
    { "kr_23u.8f", 0, 0x80000, 0x252bc2bau, "4f4901c253bd64bbe68ea01994ae663fe2ccd056",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x0 },
    { "kr_22.7f", 0, 0x80000, 0xd0b671a9u, "9865472c5fc3f617345e23b5de5a9ba177945b5a",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "kr-5m.3a", 0, 0x80000, 0x9e36c1a4u, "772daae74e119371dfb76fde9775bda78a8ba125",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "kr-7m.5a", 0, 0x80000, 0xc5832caeu, "a188cf401cd3a2909b377d3059f14d22ec3b0643",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "kr-1m.4a", 0, 0x80000, 0xf095be2du, "0427d1574062f277a9d04440019d5638b05de561",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "kr-3m.6a", 0, 0x80000, 0x179dfd96u, "b1844e69da7ab13474da569978d5b47deb8eb2be",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "kr-6m.7a", 0, 0x80000, 0x1f4298d2u, "4b162a7f649b0bcd676f8ca0c5eee9a1250d6452",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200000 },
    { "kr-8m.9a", 0, 0x80000, 0x37fa8751u, "b88b39d1f08621f15a5620095aef998346fa9891",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200002 },
    { "kr-2m.8a", 0, 0x80000, 0x0200bc3du, "c900b1be2b4e49b951e5c1e3fd1e19d21b82986e",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200004 },
    { "kr-4m.10a", 0, 0x80000, 0x0bb2b4e7u, "983b800925d58e4aeb4e5105f93ed5faf66d009c",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x200006 },
    { "kr_09.11a", 0, 0x10000, 0x5e44d9eeu, "47a7503321be8d52b5c44af838e3bb82ee15a415",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "kr_09.11a", 0, 0x10000, 0x5e44d9eeu, "47a7503321be8d52b5c44af838e3bb82ee15a415",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "kr_18.11c", 0, 0x20000, 0xda69d15fu, "9616207e693bae85705f786cef60b9f6951b5067",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "kr_19.12c", 0, 0x20000, 0xbfc654e9u, "01b3d92e4dedf55ea3933d387c7ddb9ba2549773",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1991", knights,   NULL,      cps1_10mhz, 3, 2, 0, "Capcom", "Knights of the Round (World 911127)",                   0),
    GAME("1991", knightsj,  "knights", cps1_10mhz, 3, 2, 0, "Capcom", "Knights of the Round (Japan 911127, B-Board 91634B-2)", 0),
    GAME("1991", knightsja, "knights", cps1_10mhz, 3, 2, 0, "Capcom", "Knights of the Round (Japan 911127, B-Board 89625B-1)", 0),
    GAME("1991", knightsu,  "knights", cps1_10mhz, 3, 2, 0, "Capcom", "Knights of the Round (USA 911127)",                     0),
};

/* Los interruptores del menú (placas/comun/tools/dips_menu.py dice cuáles): clave, nombre, banco, máscara, bits de fábrica, condición (banco,
 * máscara y bits) y valores */
static const char *const v0[] = { "4 mon = 1 créd", "3 mon = 1 créd", "2 mon = 1 créd", "1 mon = 1 créd", "1 mon = 2 créd", "1 mon = 3 créd", "1 mon = 4 créd", "1 mon = 6 créd" };
static const uint8_t b0[] = { 0x00, 0x01, 0x02, 0x07, 0x06, 0x05, 0x04, 0x03 };
static const char *const v1[] = { "No", "Sí" };
static const uint8_t b1[] = { 0x40, 0x00 };
static const char *const v2[] = { "1 (fácil)", "2", "3", "4 (normal)", "5", "6", "7", "8 (difícil)" };
static const uint8_t b2[] = { 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01, 0x00 };
static const uint8_t b3[] = { 0x00, 0x08, 0x10, 0x38, 0x30, 0x28, 0x20, 0x18 };
static const char *const v3[] = { "1", "3" };
static const uint8_t b4[] = { 0x00, 0x40 };
static const char *const v4[] = { "2", "3" };
static const uint8_t b5[] = { 0x00, 0x80 };
static const char *const v5[] = { "1", "2", "3", "4" };
static const uint8_t b6[] = { 0x00, 0x03, 0x02, 0x01 };
static const uint8_t b7[] = { 0x04, 0x00 };
static const uint8_t b8[] = { 0x08, 0x00 };
static const uint8_t b9[] = { 0x10, 0x00 };
static const uint8_t b10[] = { 0x20, 0x00 };
static const char *const v6[] = { "Juego", "Prueba" };
static const uint8_t b11[] = { 0x80, 0x00 };

static const ArcadeDip dips0[] = {
    { "monedas", "Monedas", 0, 0x07, 0x07, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "inicio_2_mon_seguir_1", "Inicio 2 mon, seguir 1", 0, 0x40, 0x40, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "ataques_enemigos", "Ataques enemigos", 1, 0x07, 0x04, 0, 0x00, 0x00, ROM_N(b2), v2, b2 },
    { "fuerza_enemiga", "Fuerza enemiga", 1, 0x38, 0x38, 0, 0x00, 0x00, ROM_N(b3), v2, b3 },
    { "ranuras_de_moneda", "Ranuras de moneda", 1, 0x40, 0x40, 0, 0x00, 0x00, ROM_N(b4), v3, b4 },
    { "jugadores", "Jugadores", 1, 0x80, 0x80, 0, 0x00, 0x00, ROM_N(b5), v4, b5 },
    { "vidas", "Vidas", 2, 0x03, 0x03, 0, 0x00, 0x00, ROM_N(b6), v5, b6 },
    { "juego_libre", "Juego libre", 2, 0x04, 0x04, 0, 0x00, 0x00, ROM_N(b7), v1, b7 },
    { "congelar_la_imagen", "Congelar la imagen", 2, 0x08, 0x08, 0, 0x00, 0x00, ROM_N(b8), v1, b8 },
    { "pantalla_volteada", "Pantalla volteada", 2, 0x10, 0x10, 0, 0x00, 0x00, ROM_N(b9), v1, b9 },
    { "sonido_en_atraccion", "Sonido en atracción", 2, 0x20, 0x00, 0, 0x00, 0x00, ROM_N(b10), v1, b10 },
    { "se_puede_continuar", "Se puede continuar", 2, 0x40, 0x00, 0, 0x00, 0x00, ROM_N(b1), v1, b1 },
    { "modo", "Modo", 2, 0x80, 0x80, 0, 0x00, 0x00, ROM_N(b11), v6, b11 },
};

static const ArcadeDips dips[] = {
    { "knights knightsj knightsja knightsu", dips0, ROM_N(dips0) },
};
static const char *const bancos[] = { "DSWA", "DSWB", "DSWC" };

const ArcadeSets cps1_roms = { "knights", sets, 4, NULL, 0, bancos, ROM_N(bancos), dips, ROM_N(dips) };
