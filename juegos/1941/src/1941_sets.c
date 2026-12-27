/*
 * Tabla de sets de 1941. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/1941/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "cps1_load.h"

static const RomTrozo t_1941[] = {
    { "41em_30.11f", 0, 0x20000, 0x4249ec61u, "5323cfa6938e6d95db8469f09b2fb5b5c5068bfc",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "41em_35.11h", 0, 0x20000, 0xddbee5ebu, "0fef53398f4e2cd6ccc7bc122dd893e0a4e2e052",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "41em_31.12f", 0, 0x20000, 0x584e88e5u, "af254408d939cc439b5653e60afbccdf59777085",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "41em_36.12h", 0, 0x20000, 0x3cfc31d0u, "7c0614e4e25502ff2d18aa4a97c91bf05ead875f",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "41-32m.8h", 0, 0x80000, 0x4e9648cau, "d8e67e6e3a6dc79053e4f56cfd83431385ea7611",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "41-5m.7a", 0, 0x80000, 0x01d1cb11u, "621e5377d1aaa9f7270d85bea1bdeef6721cdd05",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "41-7m.9a", 0, 0x80000, 0xaeaa3509u, "6124ef06d9dfdd879181856bd49853f1800c3b87",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "41-1m.3a", 0, 0x80000, 0xff77985au, "7e08df3a829bf9617470a46c79b713d4d9ebacae",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "41-3m.5a", 0, 0x80000, 0x983be58fu, "83a4decdd775f859240771269b8af3a5981b244c",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "41_9.12b", 0, 0x10000, 0x0f9d8527u, "3a00dd5772f38081fde11d8d61ba467379e2a636",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "41_9.12b", 0, 0x10000, 0x0f9d8527u, "3a00dd5772f38081fde11d8d61ba467379e2a636",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "41_18.11c", 0, 0x20000, 0xd1f15aebu, "88089383f2d54fc97026a67f067d448eee5bd0c2",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "41_19.12c", 0, 0x20000, 0x15aec3a6u, "8153c03aba005bab62bf0e8b3d15ec1c346326fd",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_1941j[] = {
    { "41_36.12f", 0, 0x20000, 0x7fbd42abu, "4e52a599e3099bf3cccabb89152c69f216fde79e",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "41_42.12h", 0, 0x20000, 0xc7781f89u, "7e99c433de0c903791ae153a3cc8632042b0a90d",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "41_37.13f", 0, 0x20000, 0xc6464b0bu, "abef422d891d32334a858d49599f1ef7cf0db45d",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "41_43.13h", 0, 0x20000, 0x440fc0b5u, "e725535533c25a2c80a45a2200bbfd0dcda5ed97",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "41_34.10f", 0, 0x20000, 0xb5f341ecu, "95c740332e9e05250979a098e951600ca89cfde4",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80000 },
    { "41_40.10h", 0, 0x20000, 0x3979837du, "e35bca5cd6f7559447c553c7866a3934080ca018",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x80001 },
    { "41_35.11f", 0, 0x20000, 0x95cc979au, "96a22d2accdcd1ed3829ab0e1f17c1615f8bb2a9",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0xc0000 },
    { "41_41.11h", 0, 0x20000, 0x57496819u, "fe705a25a2c6523c3bc0105f4b183931c5ffcc81",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0xc0001 },
    { "41_09.4b", 0, 0x20000, 0xbe1b6bc2u, "0b11efb7adf6bb9c5fdef702171edd38c149e338",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x0 },
    { "41_01.4a", 0, 0x20000, 0xd8946fc1u, "e18d2bd5517a9a74973f5a505e59e400db3843e2",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x1 },
    { "41_13.9b", 0, 0x20000, 0x2e06d0ecu, "b7c886dce6bc5eefa34e39faec658dd9df34f82c",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x2 },
    { "41_05.9a", 0, 0x20000, 0xd8ba28e0u, "dd1908166b32cf3bb3222f6d3febc21371463395",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x3 },
    { "41_24.5e", 0, 0x20000, 0x5aa43ceeu, "15e1aa2fee8deb25eefba067395961fee3e4c84d",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x4 },
    { "41_17.5c", 0, 0x20000, 0xbbeff902u, "1bf421072387ab7d59b57ecd33cb5ae6fd8ecd06",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x5 },
    { "41_38.8h", 0, 0x20000, 0x8889c0aau, "23b74cc78fe1057c1776ea1f7371801441125a85",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x6 },
    { "41_32.8f", 0, 0x20000, 0xf0168249u, "1ce2330ea4460e7e72f16a1f7edbfa8abba6b5a0",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x7 },
    { "41_10.5b", 0, 0x20000, 0xb7eb6a6du, "444b49e81cd46e90a9e1dfcf465f19c38189b2d7",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100000 },
    { "41_02.5a", 0, 0x20000, 0x802e8153u, "baf19220c53949dac0d0b75368d5f1ee6c32b619",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100001 },
    { "41_14.10b", 0, 0x20000, 0x5a33f676u, "96794463ddfae7ce4a7d7e6b65ff1b8da7b3dd74",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100002 },
    { "41_06.10a", 0, 0x20000, 0x4e53650bu, "a5b19b1ce38f04296dee38d35015869607ecc260",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100003 },
    { "41_25.7e", 0, 0x20000, 0x94add360u, "6f3542f028bdc453d0254de599b124240ea98259",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100004 },
    { "41_18.7c", 0, 0x20000, 0xa5e1c1f3u, "1961ad3c8965c51da8a19a7283333f3a19bb2030",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100005 },
    { "41_39.9h", 0, 0x20000, 0x5b5c3949u, "485b1baecee6bb9a6667baf404375fc758bdfb76",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100006 },
    { "41_33.9f", 0, 0x20000, 0x7a31b0e2u, "f2eca12f4e89266d923a94d0837c555bc1c6cb29",
      CPS1_REG_GFX, ROM_BYTE64, 0, 0x0, 0x20000, 0x100007 },
    { "41_23.13b", "41_9.12b", 0x10000, 0x0f9d8527u, "3a00dd5772f38081fde11d8d61ba467379e2a636",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "41_23.13b", "41_9.12b", 0x10000, 0x0f9d8527u, "3a00dd5772f38081fde11d8d61ba467379e2a636",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "41_30.12c", "41_18.11c", 0x20000, 0xd1f15aebu, "88089383f2d54fc97026a67f067d448eee5bd0c2",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "41_31.13c", "41_19.12c", 0x20000, 0x15aec3a6u, "8153c03aba005bab62bf0e8b3d15ec1c346326fd",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_1941r1[] = {
    { "41e_30.11f", 0, 0x20000, 0x9deb1e75u, "68d9f91bef6a5c9e1bcbf286629aed6b37b4acb9",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "41e_35.11h", 0, 0x20000, 0xd63942b3u, "b4bc7d06dcefbc075d316f2d31abbd4c7a99dbae",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "41e_31.12f", 0, 0x20000, 0xdf201112u, "d84f63bffeb9255cbabc02f23d7511f9b3c6a96c",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "41e_36.12h", 0, 0x20000, 0x816a818fu, "3e491a30352b71ddd775142f3a80cdde480b669f",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "41-32m.8h", 0, 0x80000, 0x4e9648cau, "d8e67e6e3a6dc79053e4f56cfd83431385ea7611",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "41-5m.7a", 0, 0x80000, 0x01d1cb11u, "621e5377d1aaa9f7270d85bea1bdeef6721cdd05",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "41-7m.9a", 0, 0x80000, 0xaeaa3509u, "6124ef06d9dfdd879181856bd49853f1800c3b87",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "41-1m.3a", 0, 0x80000, 0xff77985au, "7e08df3a829bf9617470a46c79b713d4d9ebacae",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "41-3m.5a", 0, 0x80000, 0x983be58fu, "83a4decdd775f859240771269b8af3a5981b244c",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "41_9.12b", 0, 0x10000, 0x0f9d8527u, "3a00dd5772f38081fde11d8d61ba467379e2a636",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "41_9.12b", 0, 0x10000, 0x0f9d8527u, "3a00dd5772f38081fde11d8d61ba467379e2a636",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "41_18.11c", 0, 0x20000, 0xd1f15aebu, "88089383f2d54fc97026a67f067d448eee5bd0c2",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "41_19.12c", 0, 0x20000, 0x15aec3a6u, "8153c03aba005bab62bf0e8b3d15ec1c346326fd",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

static const RomTrozo t_1941u[] = {
    { "41u_30.11f", 0, 0x20000, 0xbe5439d0u, "a62e0aa4f13f504c0eded99d731f7c820c51cb3d",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x0 },
    { "41u_35.11h", 0, 0x20000, 0x6ac96595u, "efff8185fd1aee29d9b5164a9aac61f77f769ae4",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x1 },
    { "41u_31.12f", 0, 0x20000, 0x9811d6ebu, "6dda86a3a726a2b5459f0b90f58343966e9783cc",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40000 },
    { "41u_36.12h", 0, 0x20000, 0xa87e6137u, "d4b63a0c14a35ebd61cddd01cdc6fc955d521ae2",
      CPS1_REG_PROG, ROM_BYTE, 0, 0x0, 0x20000, 0x40001 },
    { "41-32m.8h", 0, 0x80000, 0x4e9648cau, "d8e67e6e3a6dc79053e4f56cfd83431385ea7611",
      CPS1_REG_PROG, ROM_INTERCAMBIO, 0, 0x0, 0x80000, 0x80000 },
    { "41-5m.7a", 0, 0x80000, 0x01d1cb11u, "621e5377d1aaa9f7270d85bea1bdeef6721cdd05",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x0 },
    { "41-7m.9a", 0, 0x80000, 0xaeaa3509u, "6124ef06d9dfdd879181856bd49853f1800c3b87",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x2 },
    { "41-1m.3a", 0, 0x80000, 0xff77985au, "7e08df3a829bf9617470a46c79b713d4d9ebacae",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x4 },
    { "41-3m.5a", 0, 0x80000, 0x983be58fu, "83a4decdd775f859240771269b8af3a5981b244c",
      CPS1_REG_GFX, ROM_PALABRA64, 0, 0x0, 0x80000, 0x6 },
    { "41_9.12b", 0, 0x10000, 0x0f9d8527u, "3a00dd5772f38081fde11d8d61ba467379e2a636",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x0, 0x8000, 0x0 },
    { "41_9.12b", 0, 0x10000, 0x0f9d8527u, "3a00dd5772f38081fde11d8d61ba467379e2a636",
      CPS1_REG_Z80, ROM_LINEAL, 0, 0x8000, 0x8000, 0x10000 },
    { "41e_18.11c", "41_18.11c", 0x20000, 0xd1f15aebu, "88089383f2d54fc97026a67f067d448eee5bd0c2",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x0 },
    { "41_19.12c", 0, 0x20000, 0x15aec3a6u, "8153c03aba005bab62bf0e8b3d15ec1c346326fd",
      CPS1_REG_OKI, ROM_LINEAL, 0, 0x0, 0x20000, 0x20000 },
};

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título y cuántas de sus ROM no tiene volcadas MAME */
static const ArcadeSet sets[] = {
    GAME("1990", 1941,   NULL,   cps1_10mhz_270, 2, 2, 0, "Capcom", "1941: Counter Attack (World 900227)", 0),
    GAME("1990", 1941j,  "1941", cps1_10mhz_270, 2, 2, 0, "Capcom", "1941: Counter Attack (Japan)",        0),
    GAME("1990", 1941r1, "1941", cps1_10mhz_270, 2, 2, 0, "Capcom", "1941: Counter Attack (World)",        0),
    GAME("1990", 1941u,  "1941", cps1_10mhz_270, 2, 2, 0, "Capcom", "1941: Counter Attack (USA 900227)",   0),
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
static const char *const v3[] = { "Muy lento", "Lento", "Rápido", "Muy rápido" };
static const uint8_t b4[] = { 0x18, 0x10, 0x08, 0x00 };
static const char *const v4[] = { "Muy lenta", "Lenta", "Rápida", "Muy rápida" };
static const uint8_t b5[] = { 0x60, 0x40, 0x20, 0x00 };
static const char *const v5[] = { "3 barras", "4 barras" };
static const uint8_t b6[] = { 0x80, 0x00 };
static const uint8_t b7[] = { 0x00, 0x01 };
static const uint8_t b8[] = { 0x04, 0x00 };
static const uint8_t b9[] = { 0x08, 0x00 };
static const uint8_t b10[] = { 0x10, 0x00 };
static const uint8_t b11[] = { 0x20, 0x00 };
static const char *const v6[] = { "Juego", "Prueba" };

static const ArcadeDip dips0[] = {
    { "monedas_a", "Monedas A", 0, 0x07, 0x07, 0, 0x00, 0x00, ROM_N(b0), v0, b0 },
    { "monedas_b", "Monedas B", 0, 0x38, 0x38, 0, 0x00, 0x00, ROM_N(b1), v0, b1 },
    { "inicio_2_mon_seguir_1", "Inicio 2 mon, seguir 1", 0, 0x40, 0x40, 0, 0x00, 0x00, ROM_N(b2), v1, b2 },
    { "dificultad", "Dificultad", 1, 0x07, 0x04, 0, 0x00, 0x00, ROM_N(b3), v2, b3 },
    { "sube_de_nivel", "Sube de nivel", 1, 0x18, 0x18, 0, 0x00, 0x00, ROM_N(b4), v3, b4 },
    { "velocidad_de_balas", "Velocidad de balas", 1, 0x60, 0x60, 0, 0x00, 0x00, ROM_N(b5), v4, b5 },
    { "vitalidad_inicial", "Vitalidad inicial", 1, 0x80, 0x80, 0, 0x00, 0x00, ROM_N(b6), v5, b6 },
    { "limitar_velocidad", "Limitar velocidad", 2, 0x01, 0x01, 0, 0x00, 0x00, ROM_N(b7), v1, b7 },
    { "juego_libre", "Juego libre", 2, 0x04, 0x04, 0, 0x00, 0x00, ROM_N(b8), v1, b8 },
    { "congelar_la_imagen", "Congelar la imagen", 2, 0x08, 0x08, 0, 0x00, 0x00, ROM_N(b9), v1, b9 },
    { "pantalla_volteada", "Pantalla volteada", 2, 0x10, 0x10, 0, 0x00, 0x00, ROM_N(b10), v1, b10 },
    { "sonido_en_atraccion", "Sonido en atracción", 2, 0x20, 0x00, 0, 0x00, 0x00, ROM_N(b11), v1, b11 },
    { "se_puede_continuar", "Se puede continuar", 2, 0x40, 0x00, 0, 0x00, 0x00, ROM_N(b2), v1, b2 },
    { "modo", "Modo", 2, 0x80, 0x80, 0, 0x00, 0x00, ROM_N(b6), v6, b6 },
};

static const ArcadeDips dips[] = {
    { "1941 1941j 1941r1 1941u", dips0, ROM_N(dips0) },
};
static const char *const bancos[] = { "DSWA", "DSWB", "DSWC" };

const ArcadeSets cps1_roms = { "1941", sets, 4, NULL, 0, bancos, ROM_N(bancos), dips, ROM_N(dips) };
