/*
 * Los sets de Sunset Riders para la placa konami-tmnt2 (kt2_load.h). Cada archivo del 68000 es una mitad de la ROM: los de
 * «02» y «03» van a 0x000000-0x07FFFF y los de «04» y «05» a 0x080000-0x0BFFFF; el primero de cada pareja aporta los bytes
 * pares y el segundo los impares (MAME: ROM_LOAD16_BYTE).
 */
#include <string.h>

#include "kt2_load.h"

#define SS_NUM_SETS 13

/* Los 13 sets de MAME (tmnt2.cpp). Cada uno cambia los archivos del programa del 68000 y la EEPROM de fábrica; los
 * gráficos y las muestras son comunes y el programa del Z80 también, salvo en ssriderseaa. Los archivos propios del set
 * están en la carpeta del set (ssriders/<set>/) y los comunes en la carpeta padre (ssriders/); ssriders y
 * ssriderseaa los tienen todos en la carpeta padre. */
static const Kt2Set sets[SS_NUM_SETS] = {
    { "ssriders",
      {
        { "064eac02.8e", 0x40000, 0x5a5425f4u, "213226558d772f3ae573ee851b881536ce2faa2a" },
        { "064eac03.8g", 0x40000, 0x093c00fbu, "208a3688504bad3bc23135ceb0f15226dd98558e" },
        { "064eab04.10e", 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
        { "064eab05.10g", 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" } },
      { "ssriders_eac.nv", 0x80, 0xf6d641a7u, "6c680d49e1b07a47b29ff263a6009d226bd120cf" } },
    { "ssriderseaa",
      {
        { "064eaa02.8e", 0x40000, 0x4844660fu, "d2ef7a1b20f09cb63564e62dfe09bfed098a0faa" },
        { "064eaa03.8g", 0x40000, 0x0b9bcc7cu, "d291da7f1eaa79ab1dfa402b862ba69061c83bdb" },
        { "064eaa04.10e", 0x20000, 0x5d917c1cu, "3a8b410b27bf5e37f9263945abf85ac69f217350" },
        { "064eaa05.10g", 0x20000, 0xf4647b74u, "653ecbf1f3fc8d304e1c7683b2a1a20bed0aefe0" } },
      { "ssriders_eaa.nv", 0x80, 0x74a45ef5u, "da01f14684315bfb5c180f0c64a14350c34ae945" } },
    { "ssridersebd",
      {
        { "064ebd02.8e", 0x40000, 0x8deef9acu, "406ef2b022a59ed958674f432ed50f6ed37fd3c4" },
        { "064ebd03.8g", 0x40000, 0x2370c107u, "85d2bd8dde928f647a5d34ac98d2df2ed559f7a2" },
        { "064eab04.10e", 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
        { "064eab05.10g", 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" } },
      { "ssriders_ebd.nv", 0x80, 0xcbc903f6u, "43cb8e7f9b1da05da93878bd236f63036e32e379" } },
    { "ssridersebc",
      {
        { "064ebc02.8e", 0x40000, 0x9bd7d164u, "492abdaf62fe7cb72b7e53076a05c987503c738a" },
        { "064ebc03.8g", 0x40000, 0x40fd4165u, "c30d7560aae6e9f0bebe2d6d3e0e11b56634de0c" },
        { "064eab04.10e", 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
        { "064eab05.10g", 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" } },
      { "ssriders_ebc.nv", 0x80, 0x1918e90fu, "edddbe80a5c9dd64411596b1aa4d7fce7b7090ae" } },
    { "ssridersuda",
      {
        { "064uda02.8e", 0x40000, 0x5129a6b7u, "8892d7043e7b0aee9eaffde9fa9bfd9bbfb7f15f" },
        { "064uda03.8g", 0x40000, 0x9f887214u, "f5e22230b7dca42242f3f244e45e67a4bbbdb65f" },
        { "064eab04.10e", 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
        { "064eab05.10g", 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" } },
      { "ssriders_uda.nv", 0x80, 0x148c6d64u, "38016ba7e29f821a4c0de67a7ddc686d307e4659" } },
    { "ssridersuac",
      {
        { "064uac02.8e", 0x40000, 0x870473b6u, "2e2fd5c6df3fa8da6655699043e08a8f918ef63c" },
        { "064uac03.8g", 0x40000, 0xeadf289au, "824230714ae0c1d065e83719bb344e76a5ca1fba" },
        { "064eab04.10e", 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
        { "064eab05.10g", 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" } },
      { "ssriders_uac.nv", 0x80, 0x26c8f1a0u, "56b933d61fb3a3da787db8e6714b53178f3c98db" } },
    { "ssridersuab",
      {
        { "064uab02.8e", 0x40000, 0xf1a3c548u, "8977d919f1d0fc3ab6801dd89a81a79e86abca69" },
        { "064uab03.8g", 0x40000, 0x66a61287u, "a3defe361a7528ef8c88743355fb4983e3523564" },
        { "064eab04.10e", 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
        { "064eab05.10g", 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" } },
      { "ssriders_uab.nv", 0x80, 0xfe08b210u, "151eecde7c3200b6df660502d06e872e5c1d14b0" } },
    { "ssridersubc",
      {
        { "064ubc02.8e", 0x40000, 0xaca7fda5u, "318fdefbea70724e95f2537b1915bc3a7abbb644" },
        { "064ubc03.8g", 0x40000, 0xbb1fdeffu, "1b74954258e3e8fdc80dd3c27785c945e57d36f8" },
        { "064eab04.10e", 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
        { "064eab05.10g", 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" } },
      { "ssriders_ubc.nv", 0x80, 0x31c5504fu, "fa6ed1860122552e94abb27a6ea75f4cb8054e76" } },
    { "ssridersadd",
      {
        { "064add02.8e", 0x40000, 0x06b0138eu, "6d8e00a62faae1b87fafed288a920edd5456b660" },
        { "064add03.8g", 0x40000, 0x03eb8b91u, "e12f5e5eb89e59277d027f9942fdc38f67cb1066" },
        { "064eab04.10e", 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
        { "064eab05.10g", 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" } },
      { "ssriders_add.nv", 0x80, 0xf06242d5u, "181732b07c74c3f5cfa7838ec029ed42d5216b17" } },
    { "ssridersabd",
      {
        { "064abd02.8e", 0x40000, 0x713406cbu, "23769413bfce6cf7039437d0fa25a7b4b9c86387" },
        { "064abd03.8g", 0x40000, 0x680feb3cu, "379082cccdbc579a88afcf771f6deb64e4baf4d6" },
        { "064eab04.10e", 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
        { "064eab05.10g", 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" } },
      { "ssriders_abd.nv", 0x80, 0xbfdafedfu, "bc786d4fb3495a6baf2ae13c19392c6740a2be6d" } },
    { "ssridersjad",
      {
        { "064jad02.8e", 0x40000, 0x13709ee6u, "89f047711c2d978382fa8259d5dba9223a9c96db" },
        { "064jad03.8g", 0x40000, 0x2fa32229u, "15027f8903389ddc57ada3f79ee5595520b06936" },
        { "064eab04.10e", 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
        { "064eab05.10g", 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" } },
      { "ssriders_jad.nv", 0x80, 0x8962058cu, "2aa470d02c7047c637d216690c281a144b70b4c3" } },
    { "ssridersjac",
      {
        { "064jac02.8e", 0x40000, 0x64a35f6fu, "161127360e68054898cbe4d90382cf1682c8870b" },
        { "064jac03.8g", 0x40000, 0xb5957946u, "432b4bfd93e15f71c910b48deb76d65f30b7ce03" },
        { "064eab04.10e", 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
        { "064eab05.10g", 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" } },
      { "ssriders_jac.nv", 0x80, 0xeeb0c55fu, "659524bc31eb3568d251c98a554edbea898c1b45" } },
    { "ssridersjbd",
      {
        { "064jbd02.8e", 0x40000, 0x7acdc1e3u, "09679403abe695758d01fb0161168bc93888f915" },
        { "064jbd03.8g", 0x40000, 0x6a424918u, "3e7a66adc934b1ed4ecd75a36d5a1c133916ac66" },
        { "064eab04.10e", 0x20000, 0xef2315bdu, "2c8b11321cb5fdb78d760fabca666c0d8cc5b298" },
        { "064eab05.10g", 0x20000, 0x51d6fbc4u, "e80de7d155b7f263c48ef4ae2702059be3c18e76" } },
      { "ssriders_jbd.nv", 0x80, 0x006200e3u, "a6a0640c1a6d69a41db90f1fc935e97f2fa68553" } }
};

static const Kt2Archivo audio_comun = { "064e01.2f", 0x10000u, 0x44b9bc52u, "4654d6e14c6956c40a19cb41155accb63f0da338" };
static const Kt2Archivo audio_eaa = { "064eaa01.2f", 0x10000u, 0xbce45d82u, "7f6d17fad0b556243c59d25a94925d259d98d81a" };
static const Kt2Archivo muestras_k053260 = { "064e06.1d", 0x100000u, 0x59810df9u, "a0affc6330bdbfab1447dc0cf13c20ff708c2c71" };

/* ROM_LOAD32_WORD de MAME: el primer archivo da las palabras 0 y 2 de cada 4 bytes, el segundo las 1 y 3 */
static const Kt2Archivo rom_tiles[2] = {
    { "064e12.16k", 0x80000u,  0xe2bdc619u, "04449deb267b0beacfa33640b593eb16194aa0d9" },
    { "064e11.12k", 0x80000u,  0x2d8ca8b0u, "7c882f79c2402cf75979c681071007d76e4db9ae" },
};
static const Kt2Archivo rom_sprites[2] = {
    { "064e09.7l",  0x100000u, 0x4160c372u, "0b36181e5ccd785c7fb89b9f41e458066a42c3b0" },
    { "064e07.3l",  0x100000u, 0x64dd673cu, "bea4d17a71dd21c635866ee69b4892dc9d0ab455" },
};

/* Los campos de los puertos P1-P4 de cada set en MAME 0.289: con Start, el bit 7 */
static const Kt2Controles controles[SS_NUM_SETS] = {
    { "ssriders", 4, 0 },    { "ssriderseaa", 4, 0 }, { "ssridersebd", 2, 1 }, { "ssridersebc", 2, 1 },
    { "ssridersuda", 4, 1 }, { "ssridersuac", 4, 0 }, { "ssridersuab", 4, 0 }, { "ssridersubc", 2, 1 },
    { "ssridersadd", 4, 1 }, { "ssridersabd", 2, 1 }, { "ssridersjad", 4, 0 }, { "ssridersjac", 4, 0 },
    { "ssridersjbd", 2, 1 },
};

/* El programa del Z80 es el común, salvo en ssriderseaa */
static const Kt2Archivo *audio(int set)
{
    return strcmp(sets[set].set, "ssriderseaa") == 0 ? &audio_eaa : &audio_comun;
}

const Kt2Tablas kt2_tablas = {
    sets, controles, SS_NUM_SETS, audio, &muestras_k053260, rom_tiles, rom_sprites, 2
};

/* Dónde está en la ROM del 68000 lo que necesita la imagen de fábrica (direcciones del bus, verificadas
 * con el juego): la tabla de valores por defecto y la firma que el juego compara en 0x78-0x7D. */
#define EEPROM_TABLA 0x019A52u
#define EEPROM_FIRMA 0x001DC6u

int ss_eeprom_de_fabrica(const Kt2 *g, u8 out[128])
{
    static const u8 firma[6] = { 0x90, 0x64, 0x45, 0x41, 0x43, 0x00 };   /* «dEAC» con el cero final */
    if (memcmp(&g->rom[EEPROM_FIRMA], firma, sizeof firma) != 0) return 1;

    memcpy(out, &g->rom[EEPROM_TABLA], 0x76);
    out[0x76] = 0;
    out[0x77] = 0xFF;                    /* el juego no lo comprueba al arrancar */
    memcpy(&out[0x78], firma, sizeof firma);

    /* El juego pide que la suma de los 128 bytes sea igual a la palabra BE de 0x7E-0x7F. Con h = suma / 255
     * y l = 0 se cumple si la suma de 0x00-0x7D es múltiplo de 255 (255h + h = 256h). El ajuste va en 0x76. */
    unsigned suma = 0;
    for (unsigned i = 0; i < 0x7Eu; i++) suma += out[i];
    unsigned c = (255u - suma % 255u) % 255u;
    out[0x76] = (u8)c;
    suma += c;
    out[0x7E] = (u8)(suma / 255u);
    out[0x7F] = 0;
    return 0;
}
