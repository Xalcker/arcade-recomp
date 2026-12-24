/*
 * Los sets de TMNT2 para la placa konami-tmnt2 (kt2_load.h). Los archivos del 68000 son cuatro mitades de la ROM: los de «02»
 * y «03» van a 0x000000-0x03FFFF y los de «04» y «05» a 0x040000-0x07FFFF; el primero de cada pareja aporta los bytes pares
 * y el segundo los impares (MAME: ROM_LOAD16_BYTE).
 */
#include "kt2_load.h"

#define NUM_SETS 7

/* Los 7 sets de MAME 0.289 (tmnt2.cpp). Mismos datos que juegos/tmnt2/ficha.md; la prueba los compara. */
static const Kt2Set sets[NUM_SETS] = {
    { "tmnt2",
      {
        { "063uaa02.8e", 0x20000, 0x58d5c93du, "6618678ec2da33d2ee6335cca7c9d49e9148b799" },
        { "063uaa03.8g", 0x20000, 0x0541fec9u, "985364616a95e7dd008b5be02c0f0bf5eef54b3d" },
        { "063uaa04.10e", 0x20000, 0x1d441a7du, "97ce51eaf1c7560c19d8453f93ce01b0f71fe36d" },
        { "063uaa05.10g", 0x20000, 0x9c428273u, "92202b6061313e464c2d9760926852b833994d28" } },
      { "tmnt2_uaa.nv", 0x80, 0x284357bdu, "4f1c78b7cc86379678b1b84bcf59f8599a8c3686" } },
    { "tmht22pe",
      {
        { "063eba02.8e", 0x20000, 0x99409094u, "18059da85c59eb6ce193111bb8c7bd6601b1e698" },
        { "063eba03.8g", 0x20000, 0x4d65650fu, "95c03b215f1db8377b2f6b4686055fcf0117f878" },
        { "063eba04.10e", 0x20000, 0xf6e3b9c7u, "1ad5cb30ad3ef6e2cd954c3e2f1b6775cbf7a676" },
        { "063eba05.10g", 0x20000, 0x1bad6696u, "8da436bce4cafd9e09e5272f0c1c37395c26ac02" } },
      { "tmnt2_eba.nv", 0x80, 0xc0a3ed50u, "6deec720c7f1c607740076cb8b5b5becd175aed0" } },
    { "tmht24pe",
      {
        { "063eaa02.8e", 0x20000, 0x665a68deu, "3cefc2cb0f0a42f1044ef04862669fc7893005da" },
        { "063eaa03.8g", 0x20000, 0x7b7fb3afu, "1c96283af8fc81c30136dfe2efbd113cb7dd3d66" },
        { "063eaa04.10e", 0x20000, 0x69f38e1du, "a63aa86a11f803fa3f07c5eb2fdbdb75bb850d55" },
        { "063eaa05.10g", 0x20000, 0x818032afu, "60d416a58696add58493c0f2297b3a4af5f46d6d" } },
      { "tmnt2_eaa.nv", 0x80, 0x124af18fu, "bbd0629663135fc6c08b000b886ea76a96592a9e" } },
    { "tmnt22pu",
      {
        { "063uda02.8e", 0x20000, 0xaadffe3au, "f20eaef64f81b91726675006aa45807b0841f046" },
        { "063uda03.8g", 0x20000, 0x125687a8u, "ab8eb954a56cbb18a26af3431aa8d60406ef23b5" },
        { "063uda04.10e", 0x20000, 0xfb5c7dedu, "322ec2a4a6a2ecea0865bc72b6c1d23e52da33da" },
        { "063uda05.10g", 0x20000, 0x3c40fe66u, "d2d1f24bf8ab44d24478f021f0b651095f623860" } },
      { "tmnt2_uda.nv", 0x80, 0x44928d33u, "44024927987f6bb8bdac3dbd1fdc81d7b55c0f5a" } },
    { "tmnt24pu",
      {
        { "063uea02.8e", 0x20000, 0x5eebc67fu, "dbfbe0bdd40cfb01824d59e9785759ffdfdcba55" },
        { "063uea03.8g", 0x20000, 0x1b956869u, "3cea77c8b6ca93899a044c28a45f5966937b7df7" },
        { "063uea04.10e", 0x20000, 0xe13d93a6u, "7297a4c19d1e338fa41a3983bb9179a6c3cd6ea4" },
        { "063uea05.10g", 0x20000, 0xa3a1f5eau, "6d869a8ba457c40928ca0bcf3e5b7a436faa185c" } },
      { "tmnt2_uea.nv", 0x80, 0x4f086faau, "de5395737173a6b12ab0cab33f42c44151ceff89" } },
    { "tmnt2a",
      {
        { "063ada02.8e", 0x20000, 0x4f11b587u, "111051da23ce7035405b4d12c0f18dcc1d6c8ddc" },
        { "063ada03.8g", 0x20000, 0x82a1b9acu, "161e8fd33e0e5c9349fec98b02225ed37578e488" },
        { "063ada04.10e", 0x20000, 0x05ad187au, "27a36a02ef792d87ffa2364537c42b6c50d6e4f0" },
        { "063ada05.10g", 0x20000, 0xd4826547u, "ffee07be64469fa386a0979352b4fe20c352fee4" } },
      { "tmnt2_ada.nv", 0x80, 0x063068a0u, "c1da5319428fd8fb60305a2d7cc166596b2fe5a4" } },
    { "tmnt2o",
      {
        { "063oaa02.8e", 0x20000, 0x07067dbfu, "3ffd6f09b24dfd9a403097cbba19ae7b51110dc5" },
        { "063oaa03.8g", 0x20000, 0xb0fadf6bu, "8dde410d323dd6dd5b08b32b5363875782b45191" },
        { "063oaa04.10e", 0x20000, 0xb5eb7c49u, "72193d8a334f22cf7a617e42eaebce45b8eb83f2" },
        { "063oaa05.10g", 0x20000, 0xbd4dcca4u, "3b47c086fccefe172746c00af88e1f98914c6567" } },
      { "tmnt2_oaa.nv", 0x80, 0xe3858340u, "6bac93b5485d68dfd2e15615fa7e95d631e9bf67" } }
};

/* Lo que los 7 sets tienen en común (los clones lo toman del padre: «merge» en MAME) */
enum { C_AUDIO, C_TILE0, C_TILE1, C_SPR0, C_SPR1, C_SPR2, C_SPR3, C_MUESTRAS, COMUNES };
static const Kt2Archivo comunes[COMUNES] = {
    { "063b01.2f", 0x10000, 0x364f548au, "e0636e27d4fc48b2ccb1417b63d2b68d9e272c06" },   /* audiocpu, 0 */
    { "063b12.16k", 0x80000, 0xd3283d19u, "49e4daa9cbe4d99bf71fcee6237cb434a0d55312" },   /* k052109, 0 */
    { "063b11.12k", 0x80000, 0x6ebc0c15u, "e6848405076937fbf8ec6d318293a0ff922725f4" },   /* k052109, 2 */
    { "063b09.7l", 0x100000, 0x2d7a9d2au, "a26f9c1a07152bc8c7bcd797d4485bf848f5e2a0" },   /* k053245, 0 */
    { "063b07.3l", 0x100000, 0xd9bee7bfu, "7bbb65138fbd216b80412783e6f0072742101440" },   /* k053245, 2 */
    { "063b10.7k", 0x80000, 0xf2dd296eu, "a2aad10bfb0904dd73c2ee11049648c94de7f4d5" },   /* k053245, 200000 */
    { "063b08.3k", 0x80000, 0x3b1ae36fu, "9e69cae8b517497ac77c4d148f56f2bb6a23de89" },   /* k053245, 200002 */
    { "063b06.1d", 0x200000, 0x1e510aa5u, "02b9bd6bb6b098026a620e4d671c40a31ad9e318" }    /* k053260, 0 */
};

/* Medido en MAME 0.289 (los campos de los puertos de cada set): sin Start, `tmnt2` y `tmht24pe` (`ssridr4p`); con Start,
 * `tmnt2a`, `tmnt2o` y `tmnt24pu` (`ssrid4ps`, 4 jugadores) y `tmht22pe` y `tmnt22pu` (`ssriders`, 2 jugadores) */
static const Kt2Controles controles[NUM_SETS] = {
    { "tmnt2", 4, 0 }, { "tmht22pe", 2, 1 }, { "tmht24pe", 4, 0 }, { "tmnt22pu", 2, 1 },
    { "tmnt24pu", 4, 1 }, { "tmnt2a", 4, 1 }, { "tmnt2o", 4, 1 },
};

/* El programa del Z80 es el mismo en los 7 sets */
static const Kt2Archivo *audio(int set)
{
    (void)set;
    return &comunes[C_AUDIO];
}

const Kt2Tablas kt2_tablas = {
    sets, controles, NUM_SETS, audio, &comunes[C_MUESTRAS], &comunes[C_TILE0], &comunes[C_SPR0], 4
};
