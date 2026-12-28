/*
 * Lo que cada juego de CPS1 dice de sí mismo, en juegos/<id>/src/<id>_juego.c: el tamaño de sus gráficos y el perfil de cada set
 * (dónde está su E/S, qué CPS-B y qué mapeador lleva y qué tiene de más). La placa no nombra a ningún juego: agregar uno no toca
 * placas/cps1, salvo que traiga un chip o una rareza que aquí no estén.
 *
 * Un perfil es una fila por hardware, con los sets que lo comparten:
 *
 *   static const Cps1Perfil PERFILES[] = {
 *       { .sets = "mijuego mijuegoj",
 *         .es = { CPS1_ES_3_BOTONES(0x20, 0x0004), .dip = { 0xFF, 0xF4, 0x9F } },
 *         .video = { .cpsb = &cps1_b04, .mapa = &MIPAL } },
 *   };
 *   const Cps1Juego cps1_juego = { &cps1_roms, 0x200000, PERFILES, ROM_N(PERFILES) };
 *
 * La E/S de un set se mide en MAME con placas/cps1/mame/perfil_es.lua. La tabla de sets (cps1_roms) se genera desde la ficha y
 * dice con qué máquina corre cada uno: con el 68000 a 10 o a 12 MHz, o con la placa de sonido QSound (cps1_maquina.c).
 */
#ifndef CPS1_JUEGO_H
#define CPS1_JUEGO_H

#include "cps1_es.h"
#include "cps1_video.h"
#include "kabuki.h"
#include "roms.h"

typedef struct {
    const char *sets;           /* separados por espacios */
    Cps1Placa es;               /* la E/S */
    Cps1VideoCfg video;         /* el dibujo */
    int ram_extra;              /* 1: la placa tiene además la RAM de 0xE00000 y 0xFEFF00 */
    /* Solo con la placa QSound (cps1_qsound.h) */
    const KabukiClave *kabuki;  /* la clave de su Z80 (cps1_kabuki_1...), o NULL si no va cifrado */
    int z80_abierto;            /* 1: el 68000 puede leer la ROM del Z80 */
} Cps1Perfil;

typedef struct {
    const ArcadeSets *roms;     /* la tabla de sets */
    uint32_t gfx_tam;           /* tamaño de la región de gráficos */
    const Cps1Perfil *perfiles;
    int n_perfiles;
} Cps1Juego;

extern const ArcadeMaquina cps1_10mhz, cps1_12mhz, cps1_10mhz_270, cps1_12mhz_270, cps1_qsound;
extern const ArcadeSets cps1_roms;      /* juegos/<id>/src/<id>_sets.c, generado */
extern const Cps1Juego cps1_juego;      /* juegos/<id>/src/<id>_juego.c */

/* Las claves de los Kabuki que llevaron las placas QSound (cps1_qsound.c) */
extern const KabukiClave cps1_kabuki_1, cps1_kabuki_2, cps1_kabuki_3, cps1_kabuki_4;

/* El perfil de un set, o NULL si el juego no lo tiene */
const Cps1Perfil *cps1_perfil(const Cps1Juego *j, const char *set);

/*
 * La E/S que se repite entre juegos, para ponerla entre las llaves de `.es`. Detrás van los campos que cada macro no pone (los
 * interruptores, siempre) y, si el set lo tiene, lo suyo (cpsb_espejo, fijas...). `reg` e `id_` son el registro de identificación
 * del CPS-B y lo que contesta.
 */
#define CPS1_MUL            { 0x00, 0x02, 0x04, 0x06 }      /* el multiplicador del CPS-B-21 */
#define CPS1_SIN_MUL        { CPS1_SIN, CPS1_SIN, CPS1_SIN, CPS1_SIN }
/* Sin multiplicador, MAME contesta en el registro 0 el cuadrado de lo escrito en él. Se imita para que la comparación sea
 * limpia */
#define CPS1_CUADRADO       { 0x00, 0x00, 0x00, CPS1_SIN }

/* Las placas de Capcom con todos sus botones en IN1 (hasta tres por jugador) */
#define CPS1_ES_3_BOTONES(reg, id_) \
    .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = (reg), .id = (id_), .in2_forma = CPS1_IN2_NADA, .in0 = 0x18, .latch = 0x180
/* Con seis: del 4 al 6 van en el CPS-B; IN0 y los interruptores, solo en el byte alto */
#define CPS1_ES_6_BOTONES(reg, id_) \
    .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = (reg), .id = (id_), .in2 = 0x176, .in2_forma = CPS1_IN2_BAJO, .in0 = 0x18, \
    .latch = 0x180
/* Con seis y el CPS-B-21: multiplicador y sin identificación */
#define CPS1_ES_6_BOTONES_B21 \
    .cpsb = 0x140, .mul = CPS1_MUL, .id_reg = CPS1_SIN, .in2 = 0x176, .in2_forma = CPS1_IN2_BAJO, .in0 = 0x18, .latch = 0x180
/* Los piratas de Street Fighter II con las patadas en el byte alto de IN2 y las entradas repetidas en los dos bytes. Detrás van
 * también .mul, .id_reg y .id */
#define CPS1_ES_PIRATA \
    .cpsb = 0x140, .in2 = 0x176, .in2_forma = CPS1_IN2_ALTO, .in0 = 0x18, .doble = 1, .latch = 0x180

#endif
