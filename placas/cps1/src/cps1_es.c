/*
 * E/S de CPS1 y los perfiles de cada set (ver cps1_es.h).
 */
#include <string.h>

#include "cps1_es.h"
#include "cps1_sonido.h"
#include "cps1_video.h"

/* --- Perfiles --- */

#define SIN_MUL     { CPS1_SIN, CPS1_SIN, CPS1_SIN, CPS1_SIN }
/* Sin multiplicador, MAME contesta en el registro 0 el cuadrado de lo escrito en él. Se imita para que la comparación sea
 * limpia */
#define CUADRADO    { 0x00, 0x00, 0x00, CPS1_SIN }
#define MUL         { 0x00, 0x02, 0x04, 0x06 }

#define DIP(a, b, c)    { a, b, c }
#define NORMAL          DIP(0xFF, 0xFC, 0x9F)
#define JAPON           DIP(0xFF, 0xF4, 0x9F)
#define FINAL_FIGHT     DIP(0xFF, 0xF4, 0x9F)

/* Final Fight: los tres botones van en IN1, así que no hay IN2. El registro de identificación cambia con la tirada del CPS-B */
#define FF(reg, id)     { 0x140, 0, CUADRADO, reg, id, 0, CPS1_IN2_NADA, 0x18, 0x00, 0, 0, FINAL_FIGHT, 0x180 }

/* Las placas de Capcom: botones 4 a 6 en el CPS-B, IN0 y los DIP solo en el byte alto */
#define CAPCOM(reg, id, dips)   { 0x140, 0, CUADRADO, reg, id, 0x176, CPS1_IN2_BAJO, 0x18, 0x00, 0, 0, dips, 0x180 }
#define CAPCOM_CE(dips)         { 0x140, 0, MUL, CPS1_SIN, 0, 0x176, CPS1_IN2_BAJO, 0x18, 0x00, 0, 0, dips, 0x180 }
/* Los piratas con las patadas en el byte alto de IN2 y las entradas repetidas en los dos bytes */
#define PIRATA(mul, reg, id, dips)  { 0x140, 0, mul, reg, id, 0x176, CPS1_IN2_ALTO, 0x18, 0x00, 1, 0, dips, 0x180 }

typedef struct {
    const char *sets;       /* separados por espacios */
    Cps1Placa placa;
} Fila;

static const Fila FILAS[] = {
    /* sf2: el CPS-B de cada tirada de Capcom */
    { "sf2ea sf2eb sf2em sf2en sf2qp1 sf2ua sf2ub sf2uk sf2um", CAPCOM(0x08, 0x0407, NORMAL) },
    { "sf2j17 sf2ja sf2jl", CAPCOM(0x08, 0x0407, JAPON) },
    { "sf2ef sf2uf", CAPCOM(0x0E, 0x0405, NORMAL) },
    { "sf2jf", CAPCOM(0x0E, 0x0405, JAPON) },
    { "sf2qp2 sf2ui", CAPCOM(0x1E, 0x0404, NORMAL) },
    { "sf2ed sf2ud", CAPCOM(0x20, 0x0005, NORMAL) },
    { "sf2uc", CAPCOM(0x20, 0x0402, NORMAL) },
    { "sf2jc", CAPCOM(0x20, 0x0402, JAPON) },
    { "sf2uh", CAPCOM(0x2E, 0x0403, NORMAL) },
    { "sf2j sf2jh", CAPCOM(0x2E, 0x0403, JAPON) },
    { "sf2 sf2ug", CAPCOM(0x32, 0x0401, NORMAL) },
    /* Con el CPS-B en 0x8001C0 */
    { "sf2ee sf2ue", { 0x1C0, 0, CUADRADO, 0x10, 0x0408, 0x1FC, CPS1_IN2_BAJO, 0x18, 0x00, 0, 0, NORMAL, 0x180 } },
    /* Pirata de sf2 con una segunda ventana al CPS-B */
    { "sf2thndr sf2thndr2", { 0x140, 0x1C0, CUADRADO, 0x08, 0x0407, 0x176, CPS1_IN2_BAJO, 0x18, 0x00, 0, 0, NORMAL, 0x180 } },

    /* sf2ce y sf2hf: CPS-B-21, con multiplicador y sin identificación */
    { "sf2ce sf2acc sf2acca sf2bhh sf2cebltw sf2ceea sf2ceec sf2ceja sf2cejb sf2cejc sf2cet sf2ceua sf2ceub sf2ceuc "
      "sf2dkot2 sf2dongb sf2rb sf2rb2 sf2rb3 sf2red sf2reda sf2redp2 sf2v004 sf2hf sf2hfj sf2hfu", CAPCOM_CE(NORMAL) },
    { "sf2accp2", CAPCOM_CE(DIP(0x7F, 0xE4, 0x9D)) },

    /* Piratas con las patadas en el byte alto */
    { "sf2ebbl sf2ebbl2 sf2ebbl3 sf2rk sf2stt", PIRATA(CUADRADO, 0x08, 0x0407, NORMAL) },
    { "sf2rules sf2ceupl sf2m10", PIRATA(SIN_MUL, CPS1_SIN, 0, NORMAL) },
    { "sf2m4", PIRATA(SIN_MUL, CPS1_SIN, 0, DIP(0xFF, 0xF4, 0x9F)) },
    { "sf2amf sf2amf2 sf2koryu sf2m5 sf2m6 sf2m7 sf2yyc", PIRATA(MUL, CPS1_SIN, 0, NORMAL) },
    { "sf2m2", PIRATA(MUL, CPS1_SIN, 0, DIP(0xFF, 0xEC, 0x9F)) },

    /* Piratas que mueven las entradas y los latches de sonido y no tienen CPS-B legible */
    { "sf2level sf2m3 sf2m8 sf2re",
      { 0x140, 0, SIN_MUL, CPS1_SIN, 0, 0x186, CPS1_IN2_DOBLE, 0x28, 0x10, 1, 0, NORMAL, 0x190 } },

    /* CPS Changer */
    { "sfzch sfach sfzbch", { 0x140, 0, MUL, CPS1_SIN, 0, 0, CPS1_IN2_NADA, 0x18, 0x00, 0, 1, DIP(0xFF, 0xFF, 0xFF), 0x180 } },

    /* ffight: la identificación del CPS-B de cada tirada (CPS-B-01 a CPS-B-05) */
    { "ffight ffighta ffightu ffightu1 ffightj", FF(0x20, 0x0004) },
    /* CPS-B-01 no tiene identificación: MAME contesta 0 en el registro 0 */
    { "ffightua ffightj1 ffightjh", FF(0x00, 0x0000) },
    { "ffightj2", FF(0x20, 0x0002) },
    { "ffightub ffightj3", FF(0x24, 0x0003) },
    { "ffightuc ffightj4", FF(0x20, 0x0005) },
};

/* 1 si `nombre` es uno de los de la lista separada por espacios */
static int esta(const char *lista, const char *nombre)
{
    size_t n = strlen(nombre);
    while (*lista) {
        size_t k = strcspn(lista, " ");
        if (k == n && memcmp(lista, nombre, n) == 0) return 1;
        lista += k;
        lista += strspn(lista, " ");
    }
    return 0;
}

const Cps1Placa *cps1_es_placa(const char *set)
{
    for (size_t i = 0; i < sizeof FILAS / sizeof FILAS[0]; i++)
        if (esta(FILAS[i].sets, set)) return &FILAS[i].placa;
    return NULL;
}

/* Chips de protección de algunos piratas: devuelven un valor fijo en direcciones de la ventana de ROM donde no hay programa
 * (lo que difiere de la región de ROM, medido en MAME) */
static const struct { const char *sets; u32 dir; u8 valor; } PROTECCION[] = {
    { "sf2bhh sf2rb",        0x201201, 0x02 },
    { "sf2bhh sf2rb sf2rb2", 0x281201, 0x40 },
    { "sf2dongb",            0x180000, 0x02 }, { "sf2dongb", 0x180001, 0x10 },
    { "sf2dongb",            0x1F7040, 0x02 }, { "sf2dongb", 0x1F7041, 0x10 },
};

void cps1_es_proteger(Cps1 *g, const char *set)
{
    for (size_t i = 0; i < sizeof PROTECCION / sizeof PROTECCION[0]; i++)
        if (esta(PROTECCION[i].sets, set)) g->rom[PROTECCION[i].dir] = PROTECCION[i].valor;
}

/* --- Entradas --- */

void cps1_pulsar(Cps1 *g, int jugador, u16 botones, int pulsado)
{
    if (jugador < 0 || jugador >= CPS1_JUGADORES) return;
    if (pulsado) g->pulsado[jugador] |= botones;
    else g->pulsado[jugador] &= (u16)~botones;
}

void cps1_pulsar_monedas(Cps1 *g, u8 monedas, int pulsado)
{
    if (pulsado) g->monedas |= monedas;
    else g->monedas &= (u8)~monedas;
}

void cps1_es_vblank(Cps1 *g) { g->monedas_abiertas = g->ctl_monedas; }

/* Las palabras de entradas son activas en bajo */
static u16 palabra(const Cps1Placa *p, u8 v) { return (u16)(v << 8 | (p->doble ? v : 0xFF)); }

static u16 in0(const Cps1 *g)
{
    const Cps1Placa *p = g->placa;
    unsigned v = 0;
    for (int j = 0; j < CPS1_JUGADORES; j++) {
        if (g->pulsado[j] & CPS1_START) v |= 0x10u << j;
        if (p->changer) {
            if (g->pulsado[j] & CPS1_B5) v |= 0x01u << j;
            if (g->pulsado[j] & CPS1_B6) v |= 0x40u << j;
            if (g->monedas & (1u << j)) v |= 0x04u << j;            /* Select */
        } else if ((g->monedas & (1u << j)) && (g->monedas_abiertas & (0x04u << j))) {
            v |= 0x01u << j;                                        /* con la entrada cerrada la moneda no se ve */
        }
    }
    if (!p->changer) {
        if (g->servicio) v |= 0x04u;
        if (g->prueba) v |= 0x40u;
    }
    return palabra(p, (u8)~v);
}

static u16 in1(const Cps1 *g)
{
    unsigned visibles = g->placa->changer ? 0xFFu : 0x7Fu;
    unsigned v = (g->pulsado[0] & visibles) | (g->pulsado[1] & visibles) << 8;
    return (u16)~v;
}

static u16 in2(const Cps1 *g)
{
    unsigned v = 0;
    for (int j = 0; j < CPS1_JUGADORES; j++) v |= ((g->pulsado[j] >> 7) & 7u) << (4 * j);      /* B4, B5 y B6 */
    switch (g->placa->in2_forma) {
    case CPS1_IN2_BAJO:  return (u8)~v;
    case CPS1_IN2_ALTO:  return (u16)((u8)~v << 8 | 0xFF);
    case CPS1_IN2_DOBLE: return (u16)((u8)~v << 8 | (u8)~v);
    default:             return 0xFFFF;
    }
}

/* --- Bus --- */

/* Si `desp` cae en una ventana del CPS-B, su desplazamiento dentro de él; si no, -1 */
static int en_cpsb(const Cps1Placa *p, u32 desp)
{
    if (desp >= p->cpsb && desp < p->cpsb + 0x40u) return (int)(desp - p->cpsb);
    if (p->cpsb_espejo && desp >= p->cpsb_espejo && desp < p->cpsb_espejo + 0x40u) return (int)(desp - p->cpsb_espejo);
    return -1;
}

static u16 cpsb_leer(const Cps1 *g, int reg)
{
    const Cps1Placa *p = g->placa;
    if (p->in2_forma != CPS1_IN2_NADA && p->cpsb + reg == p->in2) return in2(g);
    if (reg == p->id_reg) return p->id;
    if (reg == p->mul[2] || reg == p->mul[3]) {
        u32 producto = (u32)g->cps_b[p->mul[0] / 2] * g->cps_b[p->mul[1] / 2];
        return (u16)(reg == p->mul[2] ? producto : producto >> 16);
    }
    return 0xFFFF;
}

u16 cps1_es_leer(const Cps1 *g, u32 desp)
{
    const Cps1Placa *p = g->placa;
    if (!p) return 0;
    if (desp >= p->in1 && desp < p->in1 + (p->in1 ? 2u : 8u)) return in1(g);
    if (desp == p->in0) return in0(g);
    if (desp > p->in0 && desp <= p->in0 + 6u) return palabra(p, p->dip[(desp - p->in0) / 2 - 1]);
    int reg = en_cpsb(p, desp);
    if (reg >= 0) return cpsb_leer(g, reg);
    if (p->in2_forma != CPS1_IN2_NADA && desp == p->in2) return in2(g);      /* IN2 fuera del CPS-B */
    return 0;
}

static void combinar(u16 *reg, u16 dato, u16 mascara) { *reg = (u16)((*reg & ~mascara) | (dato & mascara)); }

/* Escribir la base de la paleta hace que el CPS-B la copie en ese momento */
static void cps_a_escribir(Cps1 *g, u32 reg, u16 dato, u16 mascara)
{
    combinar(&g->cps_a[reg], dato, mascara);
    if (reg == CPSA_PALETA) cps1_video_paleta(g);
}

/* Como en MAME: el latch 1 toma el byte bajo si se accede y si no el alto; el 2, solo el bajo */
static void latch_escribir(Cps1 *g, int cual, u16 dato, u16 mascara)
{
    if (cual && !(mascara & 0x00FF)) return;
    g->latch[cual] = (u8)(mascara & 0x00FF ? dato : dato >> 8);
    cps1_sonido_latch(g, cual, g->latch[cual]);
}

void cps1_es_escribir(Cps1 *g, u32 desp, u16 dato, u16 mascara)
{
    const Cps1Placa *p = g->placa;
    if (!p) return;
    int reg = en_cpsb(p, desp);
    const Cps1VideoCfg *v = g->video;
    if (reg >= 0) combinar(&g->cps_b[reg / 2], dato, mascara);
    else if (desp >= 0x30 && desp < 0x38) { if (mascara & 0xFF00) g->ctl_monedas = (u8)(dato >> 8); }
    else if (desp >= 0x100 && desp < 0x140) cps_a_escribir(g, (desp - 0x100) / 2, dato, mascara);
    else if (desp >= p->latch && desp < p->latch + 0x10u) latch_escribir(g, desp >= p->latch + 8u, dato, mascara);
    /* algunos piratas escriben los registros de vídeo en otras direcciones */
    else if (v && desp >= v->cpsa2 && desp < (u32)v->cpsa2 + v->cpsa2_tam)
        cps_a_escribir(g, (desp - v->cpsa2) / 2, dato, mascara);
    else if (v && v->capas2 && desp == v->capas2) combinar(&g->cps_b[0x14 / 2], dato, mascara);
}
