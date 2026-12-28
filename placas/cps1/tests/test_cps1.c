/*
 * Comprobaciones de la placa CPS1 sin las ROM de ningún juego: el cargador con un set inventado, el bus y el 68000 sobre ese
 * bus, y la E/S y el dibujo con los perfiles de los juegos. Recibe una carpeta vacía donde puede escribir.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bus.h"
#include "cps1_es.h"
#include "cps1_estado.h"
#include "cps1_load.h"
#include "cps1_oraculo.h"
#include "cps1_placa.h"
#include "cps1_qsound.h"
#include "cps1_sonido.h"
#include "cps1_video.h"
#include "crc32.h"
#include "png.h"
#include "sha1.h"

/* Los perfiles de los juegos, juntos: cada archivo define los mismos nombres, así que aquí se le cambian. La tabla de sets no hace
 * falta */
const ArcadeSets cps1_roms = { "", 0, 0, 0, 0, 0, 0, 0, 0 };
#define cps1_juego juego_ffight
#define PERFILES PERFILES_FFIGHT
#include "../../../juegos/ffight/src/ffight_juego.c"
#undef cps1_juego
#undef PERFILES
#define cps1_juego juego_sf2
#define PERFILES PERFILES_SF2
#include "../../../juegos/sf2/src/sf2_juego.c"
#undef cps1_juego
#undef PERFILES
#define cps1_juego juego_sf2ce
#define PERFILES PERFILES_SF2CE
#include "../../../juegos/sf2ce/src/sf2ce_juego.c"
#undef cps1_juego
#undef PERFILES
#define cps1_juego juego_sfzch
#define PERFILES PERFILES_SFZCH
#include "../../../juegos/sfzch/src/sfzch_juego.c"
#undef cps1_juego
#undef PERFILES

static int fallos, hechas;
#define OK(c) do { hechas++; if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static Cps1 g;

/* El perfil de un set de cualquiera de esos juegos */
static const Cps1Perfil *perfil_de(const char *set)
{
    static const Cps1Juego *const JUEGOS[] = { &juego_ffight, &juego_sf2, &juego_sf2ce, &juego_sfzch };
    for (int i = 0; i < ROM_N(JUEGOS); i++) {
        const Cps1Perfil *p = cps1_perfil(JUEGOS[i], set);
        if (p) return p;
    }
    return NULL;
}

/* --- Cargador: lo que la placa pone sobre el común (placas/comun/tests), con un juego inventado de tres sets --- */

#define TAM 16
static u8 bytes_a[TAM], bytes_b[TAM];
static char sha_a[41], sha_b[41];

static void escribir(const char *ruta, const u8 *d, size_t n)
{
    FILE *f = fopen(ruta, "wb");
    OK(f != NULL);
    if (!f) return;
    OK(fwrite(d, 1, n, f) == n);
    fclose(f);
}

static void cargador(const char *dir)
{
    for (int i = 0; i < TAM; i++) { bytes_a[i] = (u8)(i + 1); bytes_b[i] = (u8)(0x80 + i); }
    sha1_hex(bytes_a, TAM, sha_a);
    sha1_hex(bytes_b, TAM, sha_b);

    const RomTrozo todas[] = {
        { "p.bin", 0, TAM, crc32_calcular(bytes_a, TAM), sha_a, CPS1_REG_PROG, ROM_LINEAL, 0, 0, TAM, 0 },
        { "g.bin", 0, TAM, crc32_calcular(bytes_b, TAM), sha_b, CPS1_REG_GFX, ROM_LINEAL, 0, 0, TAM, 0 },
    };
    /* `nuevo` está en la ficha y nadie le ha puesto perfil */
    const ArcadeSet sets[] = {
        GAME_SIN_ROMS("1990", juego,  NULL,    cps1_12mhz, 2, 6, 0, "Nadie", "Un juego"),
        GAME_SIN_ROMS("1990", juegob, "juego", cps1_10mhz, 2, 6, 0, "Nadie", "Un clon"),
        GAME_SIN_ROMS("1990", nuevo,  "juego", cps1_12mhz, 2, 6, 0, "Nadie", "Otro clon"),
    };
    const ArcadeSets roms = { "juego", sets, ROM_N(sets), todas, ROM_N(todas), NULL, 0, NULL, 0 };
    const Cps1Perfil perfiles[] = {
        { .sets = "juegoa juego", .es = { CPS1_ES_6_BOTONES_B21 }, .video = { .cpsb = &cps1_b21, .mapa = &cps1_stf29 } },
        { .sets = "juegob", .es = { CPS1_ES_3_BOTONES(0x20, 4) }, .video = { .cpsb = &cps1_b04, .mapa = &cps1_stf29 }, .ram_extra = 1 },
    };
    const Cps1Juego juego = { &roms, 64, perfiles, ROM_N(perfiles) };

    /* El nombre tiene que ser el de un set entero */
    OK(cps1_perfil(&juego, "juego") == &perfiles[0] && cps1_perfil(&juego, "juegoa") == &perfiles[0]);
    OK(cps1_perfil(&juego, "juegob") == &perfiles[1]);
    OK(cps1_perfil(&juego, "jueg") == NULL && cps1_perfil(&juego, "juego ") == NULL && cps1_perfil(&juego, "") == NULL);
    OK(cps1_perfil(&juego, "juegoa juego") == NULL && cps1_perfil(&juego, "a") == NULL);

    /* No hay nada: dice qué archivo falta y no deja reservada la memoria de gráficos */
    char ruta[1024], err[1200];
    OK(cps1_cargar_set(&g, &juego, dir, "juego", err, sizeof err) == 1 && strstr(err, "p.bin") != NULL);
    OK(g.gfx == NULL && g.gfx_tam == 0);

    snprintf(ruta, sizeof ruta, "%s/p.bin", dir);
    escribir(ruta, bytes_a, TAM);
    snprintf(ruta, sizeof ruta, "%s/g.bin", dir);
    escribir(ruta, bytes_b, TAM);
    OK(cps1_cargar_set(&g, &juego, dir, "juego", err, sizeof err) == 0);
    OK(g.gfx != NULL && g.gfx_tam == 64 && memcmp(g.rom, bytes_a, TAM) == 0 && memcmp(g.gfx, bytes_b, TAM) == 0);
    OK(g.gfx && g.gfx[TAM] == 0 && g.gfx[63] == 0);
    OK(g.ext == NULL);                          /* la RAM extra es solo de los sets que la piden */
    OK(g.placa == &perfiles[0].es && g.video == &perfiles[0].video && g.maquina == &cps1_12mhz);
    OK(g.oki[0] == 0xFF && g.oki[CPS1_OKI_TAM - 1] == 0xFF && g.zrom[0] == 0);          /* no trae voces */
    OK(cps1_cargar_set(&g, &juego, dir, "nuevo", err, sizeof err) == 1);
    OK(strstr(err, "perfil") != NULL && strstr(err, "juegos/juego/src/juego_juego.c") != NULL);
    OK(cps1_cargar_set(&g, &juego, dir, "juegob", err, sizeof err) == 0 && g.ext != NULL && g.placa == &perfiles[1].es);
    OK(g.maquina == &cps1_10mhz);               /* cada set, con la suya */
    OK(cps1_cargar_set(&g, &juego, dir, "nada", err, sizeof err) == 1 && strstr(err, "no es un set") != NULL);
    cps1_liberar(&g);
}

/* --- Bus y 68000 --- */

static void poner32(u32 a, u32 v)
{
    g.rom[a] = (u8)(v >> 24); g.rom[a + 1] = (u8)(v >> 16); g.rom[a + 2] = (u8)(v >> 8); g.rom[a + 3] = (u8)v;
}

static int cuantas, tope;
static int hasta(Cps1 *p) { (void)p; return ++cuantas >= tope; }

static void bus(void)
{
    OK(bus_error(&m68k_mapa) == NULL);
    memset(&g, 0, sizeof g);
    g.rom[0x1000] = 0x12; g.rom[0x1001] = 0x34;
    u64 c = g.cyc;
    OK(m68k_rd16(&g, 0x1000) == 0x1234 && m68k_rd8(&g, 0x1001) == 0x34 && g.cyc == c + 8);

    m68k_wr16(&g, 0xFF0000, 0xBEEF);
    m68k_wr8(&g, 0xFFFFFF, 0x5A);
    OK(g.ram[0] == 0xBE && g.ram[1] == 0xEF && g.ram[0xFFFF] == 0x5A && m68k_rd16(&g, 0xFFFFFE) == 0x005A);
    m68k_wr16(&g, 0x900000, 0xCAFE);
    m68k_wr16(&g, 0x92FFFE, 0x0102);
    OK(g.vram[0] == 0xCA && g.vram[0x2FFFF] == 0x02 && m68k_rd16(&g, 0x900000) == 0xCAFE);
    OK(g.unmapped == 0);

    m68k_wr16(&g, 0x1000, 0xFFFF);              /* la ROM no se escribe */
    OK(m68k_rd16(&g, 0x1000) == 0x1234 && g.unmapped == 1 && g.ult_sin_dispositivo == 0x1000);
    OK(m68k_rd16(&g, 0x930000) == 0 && m68k_rd8(&g, 0x800000) == 0 && g.unmapped == 3);
    OK(m68k_peek16(&g, 0x930000) == 0 && g.unmapped == 3);
    /* La placa se asoma con el PC entero, que puede traer la mitad alta de un salto: el bus tiene 24 bits */
    OK(m68k_peek16(&g, 0xFFFF0000) == 0xBEEF && m68k_peek16(&g, 0x01001000) == 0x1234 && g.unmapped == 3);

    /* La RAM extra de algunos piratas: sin ella ahí no hay nada; con ella, un bloque de 1 MiB y 256 bytes aparte */
    memset(&g, 0, sizeof g);
    m68k_wr16(&g, 0xE00000, 0x55AA);
    m68k_wr16(&g, 0xFEFF00, 0x55AA);
    OK(m68k_rd16(&g, 0xE00000) == 0 && m68k_rd16(&g, 0xFEFF00) == 0 && g.unmapped == 4);
    static u8 extra[CPS1_EXT_TAM + CPS1_EXT2_TAM];
    g.ext = extra;
    m68k_wr16(&g, 0xE00000, 0x1122);
    m68k_wr16(&g, 0xEFFFFE, 0x3344);
    m68k_wr16(&g, 0xFEFF00, 0x5566);
    m68k_wr16(&g, 0xFEFFFE, 0x7788);
    OK(m68k_rd16(&g, 0xE00000) == 0x1122 && m68k_rd16(&g, 0xEFFFFE) == 0x3344 && m68k_rd16(&g, 0xFEFF00) == 0x5566 &&
       m68k_rd16(&g, 0xFEFFFE) == 0x7788 && extra[0] == 0x11 && extra[CPS1_EXT_TAM] == 0x55 && g.ram[0] == 0);
    OK(g.unmapped == 4);
    OK(m68k_rd16(&g, 0xDFFFFE) == 0 && m68k_rd16(&g, 0xF00000) == 0 && m68k_rd16(&g, 0xFEFEFE) == 0 && g.unmapped == 7);
    g.ext = NULL;

    /* Un programa: MOVE.W #$1234,$FF0000.l ; ADDQ.W #1,$FF0000.l ; BRA.S al final */
    memset(&g, 0, sizeof g);
    poner32(0, 0x00FF8000);                     /* SSP */
    poner32(4, 0x00000400);                     /* PC */
    static const u8 prog[] = { 0x33, 0xFC, 0x12, 0x34, 0x00, 0xFF, 0x00, 0x00,
                               0x52, 0x79, 0x00, 0xFF, 0x00, 0x00,
                               0x60, 0xFE };
    memcpy(g.rom + 0x400, prog, sizeof prog);
    m68k_reset(&g);
    OK(g.cpu.a[7] == 0x00FF8000 && g.cpu.pc == 0x400);
    c = g.cyc;
    cuantas = 0; tope = 2;
    m68k_run(&g, hasta);
    OK(g.ram[0] == 0x12 && g.ram[1] == 0x35 && g.cpu.pc == 0x40E);
    OK(g.cyc - c == 20 + 20);                   /* manual del 68000: MOVE.W #,abs.l 20; ADDQ.W #,abs.l 20 */
    c = g.cyc;
    cuantas = 0; tope = 1;
    m68k_run(&g, hasta);
    OK(g.cyc - c == 10 && g.cpu.pc == 0x40E);   /* BRA.S tomado */
}

/* --- E/S (cps1_es.h): valores medidos en MAME, puestos a mano --- */

static void placa_de(const char *set)
{
    const Cps1Perfil *p = perfil_de(set);
    memset(&g, 0, sizeof g);
    g.maquina = &cps1_10mhz;
    OK(p != NULL);
    if (!p) return;
    g.placa = &p->es;
    memcpy(g.dip, p->es.dip, sizeof g.dip);
    g.video = &p->video;
}

static u16 es(u32 desp) { return m68k_rd16(&g, 0x800000 + desp); }

static int cruces;
static void al_cruzar(Cps1 *p) { cruces++; cps1_pulsar(p, 0, CPS1_B1, 1); }
static void al_cruzar_con_moneda(Cps1 *p) { cps1_pulsar_monedas(p, 1, 1); }

/* Una lectura de la E/S que empieza pasado el fin del cuadro ya ve las entradas del siguiente */
static void entradas_al_cruzar_el_cuadro(void)
{
    placa_de("sf2");
    g.plan.fijo.al_cruzar = al_cruzar;
    g.plan.cruzado = 0;
    g.plan.fin = 167680;
    g.cyc = 167676;                   /* el ciclo de bus empieza 4 antes del fin */
    OK(m68k_rd8(&g, 0x800001) == 0xFF && cruces == 0);
    g.cyc = 167680;                             /* empieza justo en el fin */
    OK(m68k_rd8(&g, 0x800001) == 0xEF && cruces == 1);
    OK(m68k_rd16(&g, 0x800000) == 0xFFEF && cruces == 1);           /* se ponen una vez */
    cps1_pulsar(&g, 0, CPS1_B1, 0);
    g.plan.cruzado = 0;

    /* la moneda que entra justo ahí se ve según cómo esté abierta su entrada en el vblank */
    g.plan.fijo.al_cruzar = al_cruzar_con_moneda;
    g.ctl_monedas = 0x04;
    g.monedas_abiertas = 0;
    OK(es(0x18) == 0xFEFF);
    g.ctl_monedas = 0;
    OK(es(0x18) == 0xFFFF);
    g.plan.fijo.al_cruzar = NULL;
}

static void entradas_y_registros(void)
{
    placa_de("sf2");
    OK(es(0x00) == 0xFFFF && es(0x06) == 0xFFFF && es(0x18) == 0xFFFF);
    cps1_pulsar(&g, 0, CPS1_B1, 1);
    cps1_pulsar(&g, 1, CPS1_DER, 1);
    OK(es(0x00) == 0xFEEF && es(0x06) == 0xFEEF);
    cps1_pulsar(&g, 0, CPS1_B1, 0);
    cps1_pulsar(&g, 1, CPS1_DER, 0);
    cps1_pulsar(&g, 0, CPS1_START, 1);
    cps1_pulsar(&g, 1, CPS1_START, 1);
    OK(es(0x18) == 0xCFFF);
    cps1_pulsar(&g, 0, CPS1_START, 0);
    cps1_pulsar(&g, 1, CPS1_START, 0);
    cps1_pulsar_monedas(&g, 1, 1);
    OK(es(0x18) == 0xFFFF);                     /* con la entrada de monedas cerrada no se ve */
    m68k_wr8(&g, 0x800030, 0x04);
    OK(es(0x18) == 0xFFFF && g.ctl_monedas == 0x04);    /* abrirla se nota a partir del vblank siguiente */
    cps1_es_vblank(&g);
    OK(es(0x18) == 0xFEFF);
    m68k_wr8(&g, 0x800030, 0x00);
    OK(es(0x18) == 0xFEFF);                             /* y cerrarla, igual */
    cps1_es_vblank(&g);
    OK(es(0x18) == 0xFFFF);
    m68k_wr8(&g, 0x800030, 0x04);
    cps1_es_vblank(&g);
    cps1_pulsar_monedas(&g, 1, 0);
    g.servicio = 1;
    OK(es(0x18) == 0xFBFF);
    g.servicio = 0;
    g.prueba = 1;
    OK(es(0x18) == 0xBFFF);
    g.prueba = 0;
    OK(es(0x1A) == 0xFFFF && es(0x1C) == 0xFCFF && es(0x1E) == 0x9FFF);      /* interruptores A, B y C */
    *cps1_interruptor(&g, 1) = 0x3C;
    OK(es(0x1A) == 0xFFFF && es(0x1C) == 0x3CFF && es(0x1E) == 0x9FFF);
    *cps1_interruptor(&g, 1) = 0xFC;
    OK(es(0x172) == 0x0401);                    /* identificación del CPS-B de sf2 */
    m68k_wr16(&g, 0x800140, 7);
    OK(es(0x140) == 49);                        /* sin multiplicador, MAME contesta el cuadrado */

    /* Botones 4 a 6, en el CPS-B */
    OK(es(0x176) == 0x00FF);
    cps1_pulsar(&g, 0, CPS1_B4, 1);
    cps1_pulsar(&g, 1, CPS1_B6, 1);
    OK(es(0x176) == 0x00BE);

    /* Registros del CPS-A y latches de sonido */
    m68k_wr16(&g, 0x800100, 0x1234);
    m68k_wr8(&g, 0x800100, 0x99);
    OK(g.cps_a[0] == 0x9934);
    m68k_wr8(&g, 0x800101, 0x77);
    OK(g.cps_a[0] == 0x9977);
    m68k_wr8(&g, 0x800181, 0x5A);
    m68k_wr8(&g, 0x800189, 0xA5);
    OK(g.latch[0] == 0x5A && g.latch[1] == 0xA5);
    OK(g.unmapped == 0);

    /* sf2ce: multiplicador en los registros 0 a 6 */
    placa_de("sf2ce");
    m68k_wr16(&g, 0x800140, 0x8000);
    m68k_wr16(&g, 0x800142, 0x0003);
    OK(es(0x144) == 0x8000 && es(0x146) == 0x0001);

    /* CPS Changer: Select en vez de monedas, sin bloqueo; B4 en IN1 y B5 y B6 en IN0 */
    placa_de("sfzch");
    cps1_pulsar(&g, 0, CPS1_B4 | CPS1_B5, 1);
    cps1_pulsar(&g, 1, CPS1_B6, 1);
    cps1_pulsar_monedas(&g, 2, 1);
    OK(es(0x00) == 0xFF7F && es(0x18) == 0x76FF);

    /* Las protecciones de algunos piratas: valores fijos en la ventana de ROM */
    placa_de("sf2bhh");
    cps1_encender(&g);
    OK(m68k_rd8(&g, 0x201201) == 0x02 && m68k_rd8(&g, 0x281201) == 0x40);

    /* ffight: la identificación de cada tirada del CPS-B, tres botones, sin IN2 y sus interruptores */
    static const struct { const char *set; u32 reg; u16 id; } FFIGHT[] = {
        { "ffight", 0x20, 0x0004 },   { "ffighta", 0x20, 0x0004 },  { "ffightu", 0x20, 0x0004 },
        { "ffightu1", 0x20, 0x0004 }, { "ffightua", 0x00, 0x0000 }, { "ffightub", 0x24, 0x0003 },
        { "ffightuc", 0x20, 0x0005 }, { "ffightj", 0x20, 0x0004 },  { "ffightj1", 0x00, 0x0000 },
        { "ffightj2", 0x20, 0x0002 }, { "ffightj3", 0x24, 0x0003 }, { "ffightj4", 0x20, 0x0005 },
        { "ffightjh", 0x00, 0x0000 },
    };
    for (size_t i = 0; i < sizeof FFIGHT / sizeof FFIGHT[0]; i++) {
        placa_de(FFIGHT[i].set);
        OK(es(0x140 + FFIGHT[i].reg) == FFIGHT[i].id);
        OK(es(0x1A) == 0xFFFF && es(0x1C) == 0xF4FF && es(0x1E) == 0x9FFF);
        cps1_pulsar(&g, 0, CPS1_B3 | CPS1_B4, 1);
        OK(es(0x00) == 0xFFBF && es(0x176) == 0xFFFF);
        cps1_pulsar(&g, 0, CPS1_B3 | CPS1_B4, 0);
    }
}

/* --- IRQ de vblank y tiempo --- */

/* Placa de sf2 encendida con SSP y PC 0x400, el vector de la IRQ 2 en 0x600 */
static void arrancar(u32 ssp, const u8 *programa, size_t n, const u8 *manejador, size_t m)
{
    placa_de("sf2");
    poner32(0, ssp);
    poner32(4, 0x400);
    poner32(0x68, 0x600);
    memcpy(g.rom + 0x400, programa, n);
    memcpy(g.rom + 0x600, manejador, m);
    cps1_encender(&g);
}

static int una(Cps1 *p) { plan_despues(p); return ++cuantas >= tope; }
static void pasos(int n) { cuantas = 0; tope = n; m68k_run(&g, una); }

static const u8 EN_BUCLE[] = { 0x46, 0xFC, 0x20, 0x00, 0x60, 0xFE };      /* MOVE #$2000,SR ; BRA.S al mismo sitio */
static const u8 PARADO[] = { 0x60, 0xFE };                                 /* BRA.S al mismo sitio */

/* Deja la IRQ del vblank pedida en ese ciclo */
static void pedida(u64 ciclo)
{
    g.plan.irq_pend = 1u << 2;
    g.plan.irq_ciclo[2] = ciclo;
}

/* El PC que apila la IRQ cuando el vblank llega en el ciclo `vblank` de una ristra de NOP */
static u32 pc_apilado(u64 vblank)
{
    static const u8 NOPS[] = { 0x46, 0xFC, 0x20, 0x00, 0x4E, 0x71, 0x4E, 0x71, 0x4E, 0x71, 0x4E, 0x71, 0x4E, 0x71,
                               0x4E, 0x71, 0x60, 0xFE };
    arrancar(0x00FF8000, NOPS, sizeof NOPS, PARADO, sizeof PARADO);
    pedida(vblank);
    for (int i = 0; i < 8 && !g.plan.atendidas[2]; i++) pasos(1);
    return (u32)g.ram[0x7FFC] << 24 | (u32)g.ram[0x7FFD] << 16 | (u32)g.ram[0x7FFE] << 8 | g.ram[0x7FFF];
}

static void irq_y_tiempo(void)
{
    arrancar(0x00FF8000, EN_BUCLE, sizeof EN_BUCLE, PARADO, sizeof PARADO);
    OK(g.cyc == 34);                            /* la primera instrucción empieza donde en MAME */
    pasos(1);
    OK(g.cyc == 50);

    /* NOP1 va de 50 a 54, NOP2 de 54 a 58, NOP3 de 58 a 62. Un NOP decide con lo que había al empezar: un vblank que llega
     * a mitad de él espera al siguiente */
    OK(pc_apilado(54) == 0x408);
    OK(pc_apilado(55) == 0x40A);
    OK(pc_apilado(58) == 0x40A);
    OK(pc_apilado(59) == 0x40C);

    /* La entrada a la IRQ espera al reloj E: el manejador empieza 35 ciclos después del primer múltiplo de 10 que haya a partir
     * de inicio + 14 */
    static const struct { u64 inicio, dura; } E[] = { { 1000, 55 }, { 1006, 49 }, { 1007, 58 } };
    for (int i = 0; i < 3; i++) {
        arrancar(0x00FF8000, EN_BUCLE, sizeof EN_BUCLE, PARADO, sizeof PARADO);
        pasos(1);
        g.cyc = E[i].inicio;
        g.cpu.ipl = 2;
        pasos(1);
        OK(g.plan.atendidas[2] == 1 && g.cyc - E[i].inicio == E[i].dura && g.cpu.pc == 0x600 && g.cpu.ipl == 0);
    }

    /* ADDQ.L y SUBQ.L #,An duran 8 ciclos; los demás ADDQ quedan como los cuenta el núcleo */
    static const u8 ADDQ[] = { 0x54, 0x88, 0x55, 0x88, 0x51, 0x8F, 0x52, 0x80, 0x52, 0x40, 0x60, 0xFE };
    static const u32 DURAN[] = { 8, 8, 8, 8, 4, 10 };
    arrancar(0x00FF8000, ADDQ, sizeof ADDQ, PARADO, sizeof PARADO);
    for (int i = 0; i < 6; i++) {
        u64 c = g.cyc;
        pasos(1);
        OK(g.cyc - c == DURAN[i]);
    }

    /* Parado en STOP, el vblank se ve al momento */
    static const u8 STOP[] = { 0x4E, 0x72, 0x20, 0x00, 0x60, 0xFE };
    arrancar(0x00FF8000, STOP, sizeof STOP, PARADO, sizeof PARADO);
    pasos(1);
    OK(g.cpu.stopped == 1 && g.cpu.ipl == 0);
    pedida(g.cyc + 1000);
    pasos(1);
    OK(g.cpu.ipl == 2);
    pasos(1);
    OK(g.plan.atendidas[2] == 1 && g.cpu.stopped == 0 && g.cpu.pc == 0x600);
}

/* --- Cuadros y volcado del oráculo --- */

/* ADDQ.W #1,$FF0000.l ; RTE */
static const u8 CUENTA[] = { 0x52, 0x79, 0x00, 0xFF, 0x00, 0x00, 0x4E, 0x73 };

static char volcado[8192];

/* Corre tres cuadros volcando dos muestras y deja el archivo en `volcado` */
static void volcar(const char *dir, u32 ssp)
{
    /* MOVE.W $800000,D0 ; MOVE.W #$1234,$800100 ; MOVE.B #$04,$800030 ; MOVE.B #$05,$800181 ; MOVE #$2000,SR ; BRA.S */
    static const u8 P[] = { 0x30, 0x39, 0x00, 0x80, 0x00, 0x00, 0x33, 0xFC, 0x12, 0x34, 0x00, 0x80, 0x01, 0x00,
                            0x13, 0xFC, 0x00, 0x04, 0x00, 0x80, 0x00, 0x30, 0x13, 0xFC, 0x00, 0x05, 0x00, 0x80, 0x01, 0x81,
                            0x46, 0xFC, 0x20, 0x00, 0x60, 0xFE };
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/volcado.txt", dir);
    arrancar(ssp, P, sizeof P, CUENTA, sizeof CUENTA);
    OK(cps1_oraculo_abrir(&g, ruta, "sf2", "sf2", 2) == 0);
    for (int i = 0; i < 4; i++) plan_cuadro(&g);
    OK(oraculo_hecho());
    oraculo_cerrar(g.cuadros);
    FILE *f = fopen(ruta, "rb");
    OK(f != NULL);
    size_t n = f ? fread(volcado, 1, sizeof volcado - 1, f) : 0;
    volcado[n] = 0;
    if (f) fclose(f);
}

static void cuadros_y_volcado(const char *dir)
{
    /* Un vblank por cuadro salvo en el primero, que empieza en el reset */
    arrancar(0x00FF8000, EN_BUCLE, sizeof EN_BUCLE, CUENTA, sizeof CUENTA);
    for (int i = 0; i < 3; i++) plan_cuadro(&g);
    OK(g.cuadros == 3 && g.plan.pedidas[2] == 2 && g.plan.atendidas[2] == 2 && g.ram[0] == 0 && g.ram[1] == 2);
    OK(g.cyc >= 3 * 167680u && g.cyc < 3 * 167680u + 200);

    /* Los hashes son los de la RAM y la RAM de vídeo a ceros: adler32 de n ceros = (n mod 65521) << 16 | 1 */
    volcar(dir, 0x00FF8000);
    OK(strstr(volcado, "# oraculo 1\n# juego sf2\n# set sf2\n") == volcado);
    OK(strstr(volcado, "# region ram_baja_sin_pila main ff0000 7f00\n# region ram_alta_sin_pila main ff8000 8000\n") != NULL);
    OK(strstr(volcado, "R 0 main 800000 ffff\nW 0 main 800100 1234\nW 0 main 800030 04\nW 0 main 800181 05\n") != NULL);
    char *h1 = strstr(volcado, "\nH 1 "), *h2 = strstr(volcado, "\nH 2 ");
    OK(h1 != NULL && h2 != NULL && strstr(volcado, "\nH 3 ") == NULL);
    OK(h1 != NULL && strncmp(h1 + 14, "002d0001 7f000001 80000001\n", 27) == 0);
    OK(h2 != NULL && strncmp(h2 + 14, "002d0001 ", 9) == 0 && strncmp(h2 + 23, "7f000001", 8) != 0);
    OK(strstr(volcado, "# fin cuadros 2 ") != NULL);

    /* Con la pila arriba del todo (SSP 0, como sf2) queda un solo tramo */
    volcar(dir, 0);
    OK(strstr(volcado, "# region ram_baja_sin_pila main ff0000 ff00\n") != NULL);
    OK(strstr(volcado, "ram_alta_sin_pila") == NULL);
}

/* --- Sonido (cps1_sonido.h): programas inventados para el Z80 --- */

static int16_t muestras[2 * 16384];

/* Una placa de 10 MHz con sonido y `programa` en la ROM del Z80 */
static void sonar(const u8 *programa, size_t n)
{
    placa_de("sf2");
    OK(cps1_sonido_crear(&g) == 0);
    memcpy(g.zrom, programa, n);
    cps1_sonido_encender(&g);
}

static void sonido_latches_y_bancos(void)
{
    /* DI ; LD SP,$D800 ; IM 1 ; LD A,1 ; LD ($F004),A ; LD A,($8000) ; LD ($D002),A
     * bucle: LD A,($F008) ; LD ($D000),A ; LD A,($F00A) ; LD ($D001),A ; JR bucle */
    static const u8 P[] = { 0xF3, 0x31, 0x00, 0xD8, 0xED, 0x56, 0x3E, 0x01, 0x32, 0x04, 0xF0, 0x3A, 0x00, 0x80, 0x32, 0x02, 0xD0,
                            0x3A, 0x08, 0xF0, 0x32, 0x00, 0xD0, 0x3A, 0x0A, 0xF0, 0x32, 0x01, 0xD0, 0x18, 0xF2 };
    sonar(P, sizeof P);
    g.zrom[0x10000] = 0x11;                     /* banco 0 */
    g.zrom[0x14000] = 0x5A;                     /* banco 1 */
    cps1_sonido_hasta(&g, 100000);
    OK(g.son->zram[2] == 0x5A && g.son->zram[0] == 0);

    /* Lo que el 68000 escribe llega al Z80 en su instante, ni antes */
    g.cyc = 200000;
    cps1_sonido_latch(&g, 0, 0x12);
    cps1_sonido_latch(&g, 1, 0x34);
    /* La escritura cuenta desde que empieza su ciclo de bus, como en MAME: 4 ciclos del 68000 antes. 199 996 del 68000 son el
     * 71 589 del Z80 (200 000 serían el 71 590) */
    OK(g.son->cola[g.son->cola_ini].t == 71589u);
    cps1_sonido_hasta(&g, 199000);
    OK(g.son->zram[0] == 0 && g.son->zram[1] == 0);
    cps1_sonido_hasta(&g, 201000);
    OK(g.son->zram[0] == 0x12 && g.son->zram[1] == 0x34);

    /* Por el bus: 0x800180 y 0x800188, el byte bajo de una palabra o de un byte impar */
    g.cyc = 300000;
    m68k_wr16(&g, 0x800180, 0xAB77);
    m68k_wr8(&g, 0x800189, 0x55);
    cps1_sonido_hasta(&g, 301000);
    OK(g.son->zram[0] == 0x77 && g.son->zram[1] == 0x55);
    OK(g.latch[0] == 0x77 && g.latch[1] == 0x55);
    OK(g.son->est_sin_dispositivo == 0);
    g.cyc = 400000;
    m68k_wr8(&g, 0x800188, 0x99);               /* el latch 2 no toma el byte alto */
    m68k_wr8(&g, 0x800180, 0x44);               /* el 1 sí */
    OK(g.latch[0] == 0x44 && g.latch[1] == 0x55);
    cps1_sonido_destruir(&g);

    /* Cuatro piratas los tienen 0x10 más arriba, y en el sitio de siempre no hay nada */
    placa_de("sf2m3");
    m68k_wr16(&g, 0x800190, 0x00F0);
    m68k_wr16(&g, 0x800198, 0x0021);
    m68k_wr16(&g, 0x800180, 0x0012);
    m68k_wr16(&g, 0x800188, 0x0034);
    OK(g.latch[0] == 0xF0 && g.latch[1] == 0x21);
}

/* El instante del latch es el del inicio del ciclo de bus, 4 ciclos antes de g->cyc (como MAME) */
static void sonido_instante_del_latch(void)
{
    /* LD A,($F008) ; LD ($D000),A ; JR al mismo sitio. La lectura del latch cae en el ciclo 10 del Z80 */
    static const u8 P[] = { 0x3A, 0x08, 0xF0, 0x32, 0x00, 0xD0, 0x18, 0xFE };
    sonar(P, sizeof P);
    g.cyc = 32;                                 /* el bus empieza en el 28 del 68000, el 10 del Z80: la lectura ya lo ve */
    cps1_sonido_latch(&g, 0, 0x5C);
    cps1_sonido_hasta(&g, 1000);
    OK(g.son->zram[0] == 0x5C);
    cps1_sonido_encender(&g);
    g.cyc = 35;                                 /* empieza en el 31, el 11 del Z80: todavía no */
    cps1_sonido_latch(&g, 0, 0x5C);
    cps1_sonido_hasta(&g, 1000);
    OK(g.son->zram[0] == 0);
    cps1_sonido_destruir(&g);
}

/* Con el set solo cargado, sin encender la placa (como sf2check), lo que el 68000 escribe en los latches no rompe nada */
static void sonido_sin_encender(void)
{
    placa_de("sf2");
    OK(cps1_sonido_crear(&g) == 0);
    m68k_wr16(&g, 0x800180, 0x0001);
    OK(g.latch[0] == 0x01);
    cps1_sonido_destruir(&g);
}

static void sonido_foto(void)
{
    /* LD A,$AA ; LD ($D000),A ; JR al mismo sitio. La escritura empieza en el ciclo 17 del Z80 (el 48 del 68000) */
    static const u8 P[] = { 0x3E, 0xAA, 0x32, 0x00, 0xD0, 0x18, 0xFE };
    sonar(P, sizeof P);
    cps1_sonido_foto(&g, 48);                   /* antes de la escritura: la instrucción está a medias */
    OK(g.son->zram[0] == 0xAA && g.son->zram_foto[0] == 0);
    cps1_sonido_encender(&g);
    cps1_sonido_foto(&g, 51);
    OK(g.son->zram_foto[0] == 0xAA);
    cps1_sonido_destruir(&g);
}

/* A 12 MHz MAME va unas milésimas de ciclo por detrás: si el instante exacto pasa de un ciclo entero por menos, la foto es
 * del ciclo anterior */
static void sonido_foto_con_el_tiempo_de_mame(void)
{
    /* LD A,0 ; bucle: INC A ; LD ($D000),A ; JR bucle. La escritura k empieza en el ciclo 21 + 29 (k - 1) del Z80 */
    static const u8 P[] = { 0x3E, 0x00, 0x3C, 0x32, 0x00, 0xD0, 0x18, 0xFA };
    placa_de("sf2");
    g.maquina = &cps1_12mhz;
    OK(cps1_sonido_crear(&g) == 0);
    memcpy(g.zrom, P, sizeof P);
    cps1_sonido_encender(&g);
    /* 5 399 912 ciclos del 68000 son 1 610 769 del Z80 y 0,000003; MAME va 0,000006 por detrás: la escritura 55 544, que
     * empieza en el 1 610 768, no sale (quedan los 8 bits bajos de la anterior) */
    cps1_sonido_foto(&g, 5399912);
    OK(g.son->zram_foto[0] == 247 && g.son->zram[0] == 248);
    cps1_sonido_encender(&g);
    /* 5 174 461: el exacto pasa 0,000020 y MAME va 0,000006 por detrás, así que la escritura de un ciclo antes sí sale */
    cps1_sonido_foto(&g, 5174461);
    OK(g.son->zram_foto[0] == 233);
    cps1_sonido_destruir(&g);
}

/* LDI escribe en su ciclo 11, no en sus últimos 3 */
static void sonido_foto_de_un_ldi(void)
{
    /* LD HL,$0100 ; LD DE,$D000 ; LD BC,1 ; LDI ; JR al mismo sitio. La escritura empieza en el ciclo 41 del Z80 */
    static const u8 P[] = { 0x21, 0x00, 0x01, 0x11, 0x00, 0xD0, 0x01, 0x01, 0x00, 0xED, 0xA0, 0x18, 0xFE };
    sonar(P, sizeof P);
    g.zrom[0x100] = 0x77;
    cps1_sonido_foto(&g, 115);                  /* 41 ciclos del Z80: todavía no */
    OK(g.son->zram[0] == 0x77 && g.son->zram_foto[0] == 0);
    cps1_sonido_encender(&g);
    g.son->zram[0] = 0;
    cps1_sonido_foto(&g, 118);                  /* 42: ya */
    OK(g.son->zram_foto[0] == 0x77);
    cps1_sonido_destruir(&g);
}

/* Un temporizador del YM2151 que vence antes de que se lea el vector lleva el Z80 hasta él */
static void sonido_foto_hasta_el_temporizador(void)
{
    /* LD A,$AA ; LD ($D000),A ; JR al mismo sitio: la escritura empieza en el ciclo 17, y la foto del 48 del 68000 corta ahí */
    static const u8 P[] = { 0x3E, 0xAA, 0x32, 0x00, 0xD0, 0x18, 0xFE };
    sonar(P, sizeof P);
    g.son->temp.a = 19;                         /* entre el 17 y el 23, que es cuando se lee el vector */
    cps1_sonido_foto(&g, 48);
    OK(g.son->zram_foto[0] == 0xAA);
    cps1_sonido_encender(&g);
    g.son->zram[0] = 0;
    g.son->temp.a = 24;                         /* después: no cambia nada */
    cps1_sonido_foto(&g, 48);
    OK(g.son->zram_foto[0] == 0);
    cps1_sonido_encender(&g);
    g.son->zram[0] = 0;
    g.son->temp.a = 24;                         /* a 17,05 ciclos del 68000 de una foto que también corta en el 17: todavía cuenta */
    cps1_sonido_foto(&g, 50);
    OK(g.son->zram_foto[0] == 0xAA);
    cps1_sonido_destruir(&g);
}

/* A los 499 s, el ciclo 1 787 052 033 del Z80 pasa del principio de la muestra 27 922 493 del YM2151 por 1,4 millonésimas; las horas de
 * MAME van más que eso por detrás, y es de la anterior. Un ciclo después ya no */
static void sonido_en_el_borde_de_una_muestra(void)
{
    static const u8 P[] = { 0x3A, 0x01, 0xF0, 0x18, 0xFE };     /* LD A,($F001): la lectura cae en el ciclo 10 */
    for (unsigned mas = 0; mas < 2; mas++) {
        sonar(P, sizeof P);
        g.son->zreloj = 1787052023u + mas;
        g.son->actualizaciones = 24961u;
        g.son->ym_n = 27922490u;
        cps1_sonido_hasta(&g, 4992399950u);     /* el 1 787 052 027 del Z80: solo esa instrucción */
        OK(g.son->zreloj == 1787052036u + mas && g.son->ym_n == 27922493u + mas);
        cps1_sonido_destruir(&g);
    }
}

static void sonido_temporizador(void)
{
    /* DI ; LD SP,$D800 ; IM 1 ; YM $12 = 0 (B cada 262 144 ciclos) ; YM $14 = $2A ; EI ; JR al mismo sitio.
     * En $38: cuenta en $D000 y borra el indicador de B */
    static const u8 P[] = { 0xF3, 0x31, 0x00, 0xD8, 0xED, 0x56,
                            0x3E, 0x12, 0x32, 0x00, 0xF0, 0x3E, 0x00, 0x32, 0x01, 0xF0,
                            0x3E, 0x14, 0x32, 0x00, 0xF0, 0x3E, 0x2A, 0x32, 0x01, 0xF0,
                            0xFB, 0x18, 0xFE };
    static const u8 IRQ[] = { 0xF5, 0x21, 0x00, 0xD0, 0x34, 0x3E, 0x2A, 0x32, 0x01, 0xF0, 0xF1, 0xFB, 0xC9 };
    sonar(P, sizeof P);
    memcpy(g.zrom + 0x38, IRQ, sizeof IRQ);
    cps1_sonido_hasta(&g, 10000000);            /* un segundo: 3 579 545 ciclos del Z80, 13 periodos de B */
    OK(g.son->zram[0] == 13 && g.son->est_irq == 13);
    cps1_sonido_destruir(&g);
}

static void sonido_oki(void)
{
    /* LD A,$81 ; LD ($F002),A ; LD A,$10 ; LD ($F002),A ; LD A,($F002) ; LD ($D000),A ; JR al mismo sitio */
    static const u8 P[] = { 0x3E, 0x81, 0x32, 0x02, 0xF0, 0x3E, 0x10, 0x32, 0x02, 0xF0, 0x3A, 0x02, 0xF0, 0x32, 0x00, 0xD0,
                            0x18, 0xFE };
    static const u8 FRASE_1[] = { 0x00, 0x04, 0x00, 0x00, 0x07, 0xFF };
    sonar(P, sizeof P);
    memcpy(g.oki + 8, FRASE_1, sizeof FRASE_1);
    memset(g.oki + 0x400, 0x77, 0x400);         /* sube hasta el tope y ahí se queda: 2048 muestras a 7575 Hz */
    size_t total = 0;
    int en_01s = 0, en_05s = -1, lados = 1, primera = -1;
    for (u64 k = 1; k <= 51; k++) {             /* de 20 ms en 20 ms; la vuelta 51 cierra la mezcla del primer segundo */
        cps1_sonido_hasta(&g, k * 200000u);
        size_t n = cps1_sonido_audio(&g, muestras, 16384);
        for (size_t i = 0; i < n; i++) {
            lados &= muestras[2 * i] == muestras[2 * i + 1];
            if (primera < 0) primera = muestras[2 * i];
            if (total + i == 4800) en_01s = muestras[2 * i];
            if (total + i == 24000) en_05s = muestras[2 * i];
        }
        total += n;
    }
    OK(g.son->zram[0] == 0xF1);
    OK(total == 48001u && lados && primera == 0);   /* 50 mezclas; la k-ésima llega hasta la muestra k x 960 */
    OK(en_01s >= 9824 && en_01s <= 9826);       /* 0,30 x 2047/2048 del fondo de escala */
    OK(en_05s == 0);
    OK(cps1_sonido_audio(&g, muestras, 16384) == 0);
    cps1_sonido_destruir(&g);
}

/* El volcado con sonido: la región de la RAM del Z80 y lo que el Z80 escribe en los chips */
static void sonido_volcado(const char *dir)
{
    /* LD A,1 ; LD ($F004),A ; JR al mismo sitio */
    static const u8 P[] = { 0x3E, 0x01, 0x32, 0x04, 0xF0, 0x18, 0xFE };
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/sonido.txt", dir);
    arrancar(0x00FF8000, EN_BUCLE, sizeof EN_BUCLE, CUENTA, sizeof CUENTA);
    OK(cps1_sonido_crear(&g) == 0);
    memcpy(g.zrom, P, sizeof P);
    cps1_sonido_encender(&g);
    OK(cps1_oraculo_abrir(&g, ruta, "sf2", "sf2", 1) == 0);
    for (int i = 0; i < 3; i++) plan_cuadro(&g);
    oraculo_cerrar(g.cuadros);
    FILE *f = fopen(ruta, "rb");
    OK(f != NULL);
    size_t n = f ? fread(volcado, 1, sizeof volcado - 1, f) : 0;
    volcado[n] = 0;
    if (f) fclose(f);
    OK(strstr(volcado, "# region zram audio d000 800\n") != NULL);
    OK(strstr(volcado, "# observa W audio f000 f00f\n") != NULL);
    OK(strstr(volcado, "W 0 audio f004 01\n") != NULL);
    char *h1 = strstr(volcado, "\nH 1 ");
    OK(h1 != NULL && strncmp(h1 + 14, "002d0001 08000001 7f000001 ", 27) == 0);     /* la RAM del Z80, a ceros, tras la de vídeo */
    cps1_sonido_destruir(&g);
}

static void sonido(const char *dir)
{
    sonido_latches_y_bancos();
    sonido_instante_del_latch();
    sonido_sin_encender();
    sonido_foto();
    sonido_foto_con_el_tiempo_de_mame();
    sonido_foto_de_un_ldi();
    sonido_foto_hasta_el_temporizador();
    sonido_en_el_borde_de_una_muestra();
    sonido_temporizador();
    sonido_oki();
    sonido_volcado(dir);
}

/* --- Estado guardado (cps1_estado.h) --- */

/* El estado de la placa, con el CRC-32 del programa ya calculado (como hace el driver) */
static EstadoPlaca estado_de(u32 programa)
{
    EstadoPlaca e;
    cps1_estado(&g, &e);
    e.rom = NULL;
    e.programa = programa;
    return e;
}

/* Guarda el estado actual en un búfer nuevo (lo suelta quien llama) */
static u8 *foto_estado(u32 programa, size_t *n)
{
    const EstadoPlaca e = estado_de(programa);
    const size_t cabe = estado_placa_tam(&e);
    u8 *b = malloc(cabe);
    *n = b ? estado_placa_escribir(&e, b, cabe) : 0;
    OK(*n > 0 && *n <= cabe);
    return b;
}

static int leer_estado(u32 programa, const u8 *src, size_t n, char *err, size_t errn)
{
    const EstadoPlaca e = estado_de(programa);
    return estado_placa_leer(&e, src, n, err, errn);
}

static void estado(void)
{
    /* DI ; LD SP,$D800 ; bucle: LD A,($F008) ; LD HL,$D000 ; ADD A,(HL) ; INC A ; LD (HL),A ; JR bucle */
    static const u8 P[] = { 0xF3, 0x31, 0x00, 0xD8, 0x3A, 0x08, 0xF0, 0x21, 0x00, 0xD0, 0x86, 0x3C, 0x77, 0x18, 0xF5 };
    char err[200];
    sonar(P, sizeof P);
    g.ext = calloc(1, CPS1_EXT_TAM + CPS1_EXT2_TAM);       /* como en los piratas con RAM extra */
    OK(g.ext != NULL);
    if (!g.ext) return;
    g.ram[0x1234] = 0x56;
    g.vram[0x2FFFF] = 0x78;
    g.ext[CPS1_EXT_TAM] = 0x9A;
    g.cpu.d[3] = 0x11223344;
    g.cyc = 100000;
    cps1_sonido_latch(&g, 0, 5);
    cps1_sonido_hasta(&g, 500000);

    const u32 programa = cps1_estado_programa(&g);
    size_t n0, n1, n2;
    u8 *antes = foto_estado(programa, &n0);

    /* sigue y apunta dónde llega */
    cps1_sonido_hasta(&g, 900000);
    const u8 z1 = g.son->zram[0];
    u8 *despues = foto_estado(programa, &n1);
    g.ram[0x1234] = 0;
    g.vram[0x2FFFF] = 0;
    g.ext[CPS1_EXT_TAM] = 0;
    g.cpu.d[3] = 0;

    /* cargar devuelve todo, sin tocar los punteros ni las ROM */
    const Cps1Sonido *son = g.son;
    const struct Cps1Placa *placa = g.placa;
    u8 *ext = g.ext;
    g.rom[0x100] = 0xAB;
    OK(leer_estado(programa, antes, n0, err, sizeof err) == 0);
    OK(g.son == son && g.placa == placa && g.ext == ext && g.rom[0x100] == 0xAB && g.zrom[0] == P[0]);
    OK(g.ram[0x1234] == 0x56 && g.vram[0x2FFFF] == 0x78 && g.ext[CPS1_EXT_TAM] == 0x9A && g.cpu.d[3] == 0x11223344);
    u8 *otra = foto_estado(programa, &n2);
    OK(n2 == n0 && !memcmp(otra, antes, n0));
    free(otra);

    /* y seguir desde ahí es como haber seguido */
    cps1_sonido_hasta(&g, 900000);
    OK(g.son->zram[0] == z1);
    otra = foto_estado(programa, &n2);
    OK(n2 == n1 && !memcmp(otra, despues, n1));

    /* los ganchos son de quien usa la placa: no van en el estado y cargar no los toca */
    g.plan.fijo.al_cruzar = al_cruzar;
    u8 *con_gancho = foto_estado(programa, &n2);
    OK(n2 == n1 && !memcmp(con_gancho, despues, n1));
    OK(leer_estado(programa, despues, n1, err, sizeof err) == 0 && g.plan.fijo.al_cruzar == al_cruzar);
    g.plan.fijo.al_cruzar = NULL;
    free(con_gancho);

    /* una carga que falla no toca la placa */
    g.ram[0x1234] = 0x77;
    OK(leer_estado(programa ^ 1u, antes, n0, err, sizeof err) == 1);
    OK(leer_estado(programa, antes, n0 - 1, err, sizeof err) == 1);
    antes[n0 - 1] ^= 1;
    OK(leer_estado(programa, antes, n0, err, sizeof err) == 1);
    OK(g.ram[0x1234] == 0x77);

    free(antes);
    free(despues);
    free(otra);
    free(g.ext);
    g.ext = NULL;
    cps1_sonido_destruir(&g);
}

/* --- La placa QSound (cps1_qsound.h): programas inventados para su Z80, sin cifrar --- */

static void con_qsound(const u8 *programa, size_t n)
{
    placa_de("ffight");
    g.maquina = &cps1_qsound;
    OK(cps1_qsound_crear(&g, 0x30000) == 0 && g.qs->voces_tam == 0x40000 && g.qs->rom.mascara == 0x3FFFF);
    memcpy(g.zrom, programa, n);
    cps1_qsound_descifrar(&g, NULL);
}

static u16 leer_en(u64 ciclo, u32 a) { g.cyc = ciclo; return m68k_rd16(&g, a); }
static void escribir_en(u64 ciclo, u32 a, u16 v) { g.cyc = ciclo; m68k_wr16(&g, a, v); }

/* Los cortes que no dependen de nadie, a 12 MHz: la IRQ del Z80, cada 48000 ciclos, y en cada cuadro de 201216, la línea 0 en el 16896 y el fin del
 * vblank en el 29184. Lo que una CPU escribe en la RAM común no llega a la otra hasta el siguiente */
static void qsound_ram_comun(void)
{
    /* DI ; LD SP,$D000 ; bucle: LD A,($C000) ; LD ($F000),A ; JR bucle */
    static const u8 P[] = { 0xF3, 0x31, 0x00, 0xD0, 0x3A, 0x00, 0xC0, 0x32, 0x00, 0xF0, 0x18, 0xF8 };
    enum { MIA = 0xF18000, SUYA = 0xF1E000 };
    con_qsound(P, sizeof P);
    escribir_en(100000, MIA, 0xAB42);
    OK(g.qs->ram[0][0] == 0x42 && leer_en(100100, MIA) == 0xFF42);
    OK(leer_en(143999, SUYA) == 0xFF00 && leer_en(144000, SUYA) == 0xFF42);
    escribir_en(150000, MIA, 0x0043);
    OK(leer_en(191999, SUYA) == 0xFF42 && leer_en(192000, SUYA) == 0xFF43);
    escribir_en(201300, MIA, 0x0044);                                   /* el cuadro siguiente: 201216 + 16896 y 201216 + 29184 */
    OK(leer_en(218111, SUYA) == 0xFF43 && leer_en(218112, SUYA) == 0xFF44);
    escribir_en(218200, MIA, 0x0045);
    OK(leer_en(230399, SUYA) == 0xFF44 && leer_en(230400, SUYA) == 0xFF45);
    /* y donde el 68000 acaba de reconocer su IRQ */
    escribir_en(250000, MIA, 0x0046);
    cps1_qsound_atender(&g, 260000);
    OK(leer_en(259999, SUYA) == 0xFF45 && leer_en(260100, SUYA) == 0xFF46);

    /* cada byte va en la mitad baja de una palabra; la otra no se guarda */
    escribir_en(260200, 0xF19FFE, 0x1277);
    OK(g.qs->ram[0][0xFFF] == 0x77);
    g.cyc = 260300;
    m68k_wr8(&g, 0xF18002, 0x99);
    m68k_wr8(&g, 0xF18005, 0x98);
    OK(g.qs->ram[0][1] == 0 && g.qs->ram[0][2] == 0x98 && m68k_rd8(&g, 0xF18005) == 0x98 && m68k_rd8(&g, 0xF18004) == 0xFF);
    OK(g.unmapped == 0);
    OK(leer_en(260400, 0xF1A000) == 0 && g.unmapped == 1);
    cps1_sonido_destruir(&g);
    OK(g.qs == NULL && m68k_rd16(&g, MIA) == 0 && g.unmapped == 2);     /* sin ella, ahí no hay nada */
}

/* La IRQ del Z80, que se suelta sola; el banco, y si el chip está listo */
static void qsound_z80(void)
{
    /* IM 1 ; LD SP,$D000 ; EI ; bucle: LD A,($8000) ; LD ($C001),A ; LD A,($D007) ; LD ($C002),A ; JR bucle
     * $38: LD HL,$C000 ; INC (HL) ; LD A,(HL) ; LD ($D003),A ; EI ; RET */
    static const u8 P[] = { 0xED, 0x56, 0x31, 0x00, 0xD0, 0xFB, 0x3A, 0x00, 0x80, 0x32, 0x01, 0xC0, 0x3A, 0x07, 0xD0, 0x32, 0x02, 0xC0, 0x18, 0xF2 };
    static const u8 IRQ[] = { 0x21, 0x00, 0xC0, 0x34, 0x7E, 0x32, 0x03, 0xD0, 0xFB, 0xC9 };
    con_qsound(P, sizeof P);
    memcpy(g.zrom + 0x38, IRQ, sizeof IRQ);
    cps1_qsound_descifrar(&g, NULL);
    for (int b = 0; b < 6; b++) g.zrom[0x10000 + 0x4000 * b] = (u8)(0xB0 + b);
    /* cada una se pide en un corte y se atiende en el tramo que sigue: con la cuarta recién pedida, van tres */
    cps1_sonido_hasta(&g, 4 * 48000);
    OK(g.qs->est_irq == 3 && g.qs->ram[0][0] == 3 && g.qs->banco == 3 && g.qs->ram[0][1] == 0xB3);
    cps1_sonido_hasta(&g, 6 * 48000);
    OK(g.qs->ram[0][0] == 5 && g.qs->ram[0][1] == 0xB5);
    cps1_sonido_hasta(&g, 7 * 48000);                                   /* no hay sexto banco: MAME se queda en el primero */
    OK(g.qs->ram[0][0] == 6 && g.qs->banco == 0 && g.qs->ram[0][1] == 0xB0);
    OK(g.qs->muestras > 6 * 96 && g.qs->est_chip > 0);                  /* 24038 por segundo */
    /* las mezclas son 50 por segundo: tras 25 ms ya se oyó una, de 961 muestras */
    OK(cps1_sonido_audio(&g, muestras, 16384) == 961 && cps1_sonido_audio(&g, muestras, 16384) == 0);
    cps1_sonido_destruir(&g);

    /* con clave, el Z80 lee sus instrucciones de una forma y sus datos de otra; el 68000, la ROM como viene, si el set lo deja */
    con_qsound(P, sizeof P);
    cps1_qsound_descifrar(&g, &cps1_kabuki_1);
    OK(!memcmp(g.qs->crudo, P, sizeof P) && memcmp(g.qs->codigo, P, sizeof P) && memcmp(g.zrom, P, sizeof P));
    OK(memcmp(g.qs->codigo, g.zrom, CPS1_QS_FIJA));
    OK(m68k_rd16(&g, 0xF00000) == 0);
    g.qs->abierta = 1;
    OK(m68k_rd16(&g, 0xF00000) == 0xFFED && m68k_rd16(&g, 0xF00002) == 0xFF56);
    cps1_sonido_destruir(&g);
}

/* Las tres líneas de la EEPROM: manda `n` bits, el primero el más alto, y devuelve los que contesta mientras tanto */
static u32 eeprom(u32 bits, int n)
{
    u32 r = 0;
    while (n--) {
        const u16 di = bits >> n & 1;
        m68k_wr16(&g, CPS1_QS_EEPROM, (u16)(0x80 | di));
        m68k_wr16(&g, CPS1_QS_EEPROM, (u16)(0xC0 | di));
        r = r << 1 | (m68k_rd16(&g, CPS1_QS_EEPROM) & 1);
    }
    return r;
}

static void soltar_eeprom(void)
{
    m68k_wr16(&g, CPS1_QS_EEPROM, 0);
    g.cyc += 100000;                                    /* más que los 1750 us de una escritura */
}

static void qsound_eeprom_y_jugadores(void)
{
    static const u8 P[] = { 0x18, 0xFE };               /* JR $ */
    con_qsound(P, sizeof P);
    u8 *ee = cps1_qsound_eeprom(&g);
    OK(ee && ee[5] == 0xFF);
    if (!ee) return;
    eeprom(0x260, 10);                                  /* EWEN: 1 00 11xxxxx */
    soltar_eeprom();
    eeprom(1u << 17 | 1u << 15 | 5u << 8 | 0xA6, 18);   /* WRITE: 1 01 0000101 10100110 */
    soltar_eeprom();
    OK(ee[5] == 0xA6);
    eeprom(1u << 9 | 2u << 7 | 5, 10);                  /* READ: 1 10 0000101 */
    OK(eeprom(0, 8) == 0xA6);
    soltar_eeprom();

    Cps1Placa cuatro = *g.placa;
    OK(m68k_rd16(&g, CPS1_QS_J3) == 0x00FF && m68k_rd16(&g, CPS1_QS_J4) == 0x00FF);     /* sin ellos */
    cuatro.extra[0] = CPS1_QS_J3 - CPS1_ES_BASE;
    cuatro.extra[1] = CPS1_QS_J4 - CPS1_ES_BASE;
    cuatro.extra_cierre = CPS1_QS_MONEDAS - CPS1_ES_BASE;
    cuatro.extra_abre[0] = 0x02;
    cuatro.extra_abre[1] = 0x08;
    g.placa = &cuatro;
    cps1_pulsar(&g, 2, CPS1_DER | CPS1_B3, 1);
    cps1_pulsar(&g, 3, CPS1_ARR | CPS1_B3, 1);
    OK(m68k_rd16(&g, CPS1_QS_J3) == 0x00FE && m68k_rd16(&g, CPS1_QS_J4) == 0x00F7 && es(0x00) == 0xFFFF);
    cuatro.extra_b3 = 1;                                /* el botón 3, en los bits que sobran de IN1 */
    OK(es(0x00) == 0x7F7F && m68k_rd16(&g, CPS1_QS_J3) == 0x00FE);
    cps1_pulsar_monedas(&g, 4 | 8, 1);
    m68k_wr16(&g, CPS1_QS_MONEDAS, 0x0008);
    cps1_es_vblank(&g);
    OK(m68k_rd16(&g, CPS1_QS_J3) == 0x00FE && m68k_rd16(&g, CPS1_QS_J4) == 0x00B7);
    m68k_wr16(&g, CPS1_QS_MONEDAS, 0x0002);
    cps1_es_vblank(&g);
    OK(m68k_rd16(&g, CPS1_QS_J3) == 0x00BE && m68k_rd16(&g, CPS1_QS_J4) == 0x00F7);
    OK(g.unmapped == 0);
    cps1_sonido_destruir(&g);
}

/* El estado: la EEPROM, las RAM comunes y dónde iba el Z80. Seguir tras cargarlo es como haber seguido */
static void qsound_estado(void)
{
    /* DI ; LD HL,$C000 ; bucle: LD A,(HL) ; LD ($D001),A ; LD ($D002),A ; INC (HL) ; JR bucle */
    static const u8 P[] = { 0xF3, 0x21, 0x00, 0xC0, 0x7E, 0x32, 0x01, 0xD0, 0x32, 0x02, 0xD0, 0x34, 0x18, 0xF6 };
    char err[200];
    con_qsound(P, sizeof P);
    cps1_qsound_eeprom(&g)[9] = 0x5A;
    cps1_sonido_hasta(&g, 700000);
    const u32 programa = cps1_estado_programa(&g);
    size_t n0, n1, n2;
    u8 *antes = foto_estado(programa, &n0);
    cps1_sonido_hasta(&g, 1500000);
    u8 *despues = foto_estado(programa, &n1);
    cps1_qsound_eeprom(&g)[9] = 0;
    Cps1QSound *qs = g.qs;
    const u8 *voces = g.qs->voces;
    OK(leer_estado(programa, antes, n0, err, sizeof err) == 0);
    OK(g.qs == qs && g.qs->voces == voces && g.qs->codigo[0] == P[0] && cps1_qsound_eeprom(&g)[9] == 0x5A);
    cps1_sonido_hasta(&g, 1500000);
    u8 *otra = foto_estado(programa, &n2);
    OK(n2 == n1 && !memcmp(otra, despues, n1) && g.qs->aud_n > 961);
    free(antes);
    free(despues);
    free(otra);
    cps1_sonido_destruir(&g);
}

/* Un set con ROM de voces lleva esta placa en vez de la otra. La de su DSP está con las del set, a secas */
static void qsound_cargador(const char *dir)
{
    const u32 a = crc32_calcular(bytes_a, TAM), b = crc32_calcular(bytes_b, TAM);
    const RomTrozo todas[] = {
        { "p.bin", 0, TAM, a, sha_a, CPS1_REG_PROG, ROM_LINEAL, 0, 0, TAM, 0 },
        { "g.bin", 0, TAM, b, sha_b, CPS1_REG_GFX, ROM_LINEAL, 0, 0, TAM, 0 },
        { "p.bin", 0, TAM, a, sha_a, CPS1_REG_Z80, ROM_LINEAL, 0, 0, TAM, 0 },
        { "g.bin", 0, TAM, b, sha_b, CPS1_REG_VOCES, ROM_LINEAL, 0, 0, TAM, 32 },
        { "chip/d.bin", 0, TAM, a, sha_a, CPS1_REG_DSP, ROM_LINEAL, 0, 0, TAM, 0 },
    };
    const ArcadeSet sets[] = { GAME_SIN_ROMS("1992", juego, NULL, cps1_qsound, 3, 2, 0, "Nadie", "Un juego") };
    const ArcadeSets roms = { "juego", sets, ROM_N(sets), todas, ROM_N(todas), NULL, 0, NULL, 0 };
    const Cps1Perfil perfil = { .sets = "juego", .es = { CPS1_ES_3_BOTONES(0x20, 4) }, .kabuki = &cps1_kabuki_2, .z80_abierto = 1,
                                .video = { .cpsb = &cps1_b04, .mapa = &cps1_stf29 } };
    const Cps1Juego juego = { &roms, 64, &perfil, 1 };
    char ruta[1024], err[1200];
    memset(&g, 0, sizeof g);
    OK(cps1_cargar_set(&g, &juego, dir, "juego", err, sizeof err) == 1 && strstr(err, "d.bin") && !g.qs && !g.son);
    snprintf(ruta, sizeof ruta, "%s/d.bin", dir);
    escribir(ruta, bytes_a, TAM);
    OK(cps1_cargar_set(&g, &juego, dir, "juego", err, sizeof err) == 0);
    OK(g.qs && !g.son && g.maquina == &cps1_qsound);
    if (!g.qs) return;
    OK(g.qs->voces_tam == 64 && !g.qs->voces[31] && !memcmp(g.qs->voces + 32, bytes_b, TAM) && !memcmp(g.qs->dsp, bytes_a, TAM));
    OK(g.qs->abierta && !memcmp(g.qs->crudo, bytes_a, TAM) && memcmp(g.zrom, bytes_a, TAM) && memcmp(g.qs->codigo, g.zrom, TAM));
    cps1_liberar(&g);
    OK(!g.qs);
}

/* --- Vídeo (cps1_video.h): gráficos y RAM de vídeo inventados --- */

#define GFX_TAM 0x600000u           /* como los de sf2 */
static Cps1Imagen *im;
static u8 *gfx;

/* Un píxel de una fila de 16 (8 bytes) de la ROM de gráficos, que empieza en `fila` */
static void pen_en(u32 fila, int x, int pen)
{
    u8 *b = gfx + fila + (x >= 8 ? 4 : 0);
    const u8 m = (u8)(0x80 >> (x & 7));
    for (int i = 0; i < 4; i++) b[i] = (u8)(pen >> i & 1 ? b[i] | m : b[i] & ~m);
}

static void vram(u32 desp, u16 v)
{
    g.vram[desp] = (u8)(v >> 8);
    g.vram[desp + 1] = (u8)v;
}

static void sprite(int i, int x, int y, int codigo, int atr)
{
    g.obj[4 * i] = (u16)x;
    g.obj[4 * i + 1] = (u16)y;
    g.obj[4 * i + 2] = (u16)codigo;
    g.obj[4 * i + 3] = (u16)atr;
}

/* El índice de paleta del píxel visible (x, y) */
static int en(int x, int y) { return im->pix[y * CPS1_ANCHO + x]; }

static const u8 *rgb(int x, int y) { return im->rgb + 3 * (y * CPS1_ANCHO + x); }

/* El control de capas: de atrás hacia adelante (0 = sprites) y los bits que encienden las tres de scroll */
static u16 capas(int a, int b, int c, int d, int encendidas)
{
    return (u16)(a << 6 | b << 8 | c << 10 | d << 12 | encendidas);
}

/* Una placa con ese set y la imagen preparada: sin paleta ni tiles en la RAM, y los tres registros de scroll a 0 */
static void escena(const char *set)
{
    placa_de(set);
    cps1_video_encender(&g);
    g.gfx = gfx;
    g.gfx_tam = GFX_TAM;
}

static void dibujar(void) { cps1_video_dibujar(&g, im); }

/* Un juego de dos botones: el tercero no se ve en IN1. El 0 del perfil son los tres de siempre */
static void botones(void)
{
    placa_de("ffight");
    Cps1Placa dos = *g.placa;
    dos.botones = 2;
    cps1_pulsar(&g, 0, CPS1_B1 | CPS1_B2 | CPS1_B3 | CPS1_ARR, 1);
    cps1_pulsar(&g, 1, CPS1_B3, 1);
    OK(m68k_rd16(&g, 0x800000) == 0xBF87);
    g.placa = &dos;
    OK(m68k_rd16(&g, 0x800000) == 0xFFC7);
}

/* Los jugadores 3 y 4: todo lo suyo en el byte bajo de su registro, y nada en IN0 ni en IN1. A sus monedas no las cierra 0x800030 */
static void tres_y_cuatro_jugadores(void)
{
    placa_de("ffight");
    Cps1Placa cuatro = *g.placa;
    cuatro.extra[0] = 0x176;
    cuatro.extra[1] = 0x178;
    cps1_pulsar(&g, 2, CPS1_DER | CPS1_B2 | CPS1_B3, 1);
    cps1_pulsar(&g, 3, CPS1_ARR | CPS1_START, 1);
    cps1_pulsar_monedas(&g, 4, 1);
    OK(es(0x176) == 0xFFFF && es(0x178) == 0xFFFF);
    g.placa = &cuatro;
    OK(es(0x176) == 0x009E && es(0x178) == 0x0077);
    OK(es(0x00) == 0xFFFF && es(0x18) == 0xFFFF);
    g.prueba = 1;
    OK(es(0x18) == 0xBFFF);
    cuatro.sin_prueba = 1;
    OK(es(0x18) == 0xFFFF);

    /* el registro que las cierra: el byte bajo, un bit por moneda, y cuenta desde el vblank siguiente */
    cuatro.extra_cierre = 0x174;
    cuatro.extra_abre[0] = 0x02;
    cuatro.extra_abre[1] = 0x08;
    cps1_encender(&g);
    cps1_pulsar_monedas(&g, 4 | 8, 1);
    OK(es(0x176) == 0x00BF && es(0x178) == 0x00BF);     /* hasta que el juego lo escribe, abiertas */
    m68k_wr16(&g, 0x800174, 0x0008);
    OK(es(0x176) == 0x00BF);
    cps1_es_vblank(&g);
    OK(es(0x176) == 0x00FF && es(0x178) == 0x00BF);
    m68k_wr8(&g, 0x800174, 0x02);                       /* el byte alto no cuenta */
    cps1_es_vblank(&g);
    OK(es(0x176) == 0x00FF && es(0x178) == 0x00BF);
    m68k_wr8(&g, 0x800175, 0x02);
    cps1_es_vblank(&g);
    OK(es(0x176) == 0x00BF && es(0x178) == 0x00FF);
    cps1_sonido_destruir(&g);
}

static void video(const char *dir)
{
    gfx = malloc(GFX_TAM);
    OK(gfx != NULL);
    if (!gfx) return;
    memset(gfx, 0xFF, GFX_TAM);                         /* todo pen 15: transparente */
    pen_en(128, 0, 1);                                  /* sprite 1: su primera fila */
    pen_en(128, 15, 2);
    pen_en(256, 0, 4);                                  /* sprite 2 */
    pen_en(0x500000, 0, 7);                             /* SCROLL1, código 0x4000: mitad izquierda y derecha */
    pen_en(0x500000, 8, 9);
    pen_en(0x540000, 0, 5);                             /* SCROLL2, código 0x2800 */
    pen_en(0x110000, 0, 3);                             /* SCROLL1 de ffight, código 0x4400 */

    escena("sf2");
    im = cps1_imagen_crear(&g);
    OK(im != NULL);
    if (!im) { free(gfx); return; }

    /* Sin nada que dibujar queda el fondo; los sprites van en la columna 64 y la línea 16 del cuadro */
    dibujar();
    OK(en(0, 0) == 0xBFF && en(383, 223) == 0xBFF);
    sprite(0, 64, 16, 1, 5);
    sprite(1, 0, 0, 0, 0xFF00);                         /* fin de la tabla */
    dibujar();
    OK(en(0, 0) == 0x51 && en(15, 0) == 0x52 && en(1, 0) == 0xBFF && en(0, 1) == 0xBFF);
    sprite(0, 64, 16, 1, 0x25);                         /* volteado en X */
    dibujar();
    OK(en(0, 0) == 0x52 && en(15, 0) == 0x51);
    sprite(0, 64, 16, 1, 0x45);                         /* y en Y */
    dibujar();
    OK(en(0, 15) == 0x51 && en(0, 0) == 0xBFF);

    /* Un bloque de 2 x 1: la segunda columna es el código siguiente */
    sprite(0, 64, 16, 1, 0x0105);
    dibujar();
    OK(en(0, 0) == 0x51 && en(16, 0) == 0x54);

    /* El primero de la tabla queda encima */
    sprite(0, 64, 16, 1, 5);
    sprite(1, 64, 16, 2, 6);
    sprite(2, 0, 0, 0, 0xFF00);
    dibujar();
    OK(en(0, 0) == 0x51);

    /* SCROLL1: el píxel visible (0, 0) es la columna 8 y la fila 2 del mapa; las columnas impares usan la mitad derecha */
    vram(258 * 4, 0x4000);
    vram(258 * 4 + 2, 3);
    vram(290 * 4, 0x4000);
    vram(290 * 4 + 2, 3);
    g.cps_b[0x26 / 2] = capas(0, 2, 3, 1, 0x08);        /* SCROLL1 delante de todo */
    dibujar();
    OK(en(0, 0) == 0x237 && en(8, 0) == 0x239 && en(1, 0) == 0xBFF && en(15, 0) == 0x52);
    g.cps_b[0x26 / 2] = capas(0, 2, 3, 1, 0);           /* apagada */
    dibujar();
    OK(en(0, 0) == 0x51 && en(8, 0) == 0xBFF);

    /* Prioridad: los sprites tapan la capa de detrás, salvo en los pens que marca la máscara de su grupo */
    g.cps_b[0x26 / 2] = capas(1, 0, 2, 3, 0x08);
    dibujar();
    OK(en(0, 0) == 0x51);
    g.cps_b[0x28 / 2] = 1 << 7;
    dibujar();
    OK(en(0, 0) == 0x237 && en(15, 0) == 0x52);
    vram(258 * 4 + 2, 3 | 0x80);                        /* grupo 1: su máscara está a 0 */
    dibujar();
    OK(en(0, 0) == 0x51);
    vram(258 * 4 + 2, 3 | 0x20);                        /* tile volteado en X */
    g.cps_b[0x26 / 2] = capas(0, 2, 3, 1, 0x08);
    dibujar();
    OK(en(7, 0) == 0x237 && en(0, 0) == 0x51);
    vram(258 * 4 + 2, 3);

    /* Desplazamiento */
    g.cps_a[CPSA_SCROLL1_X] = 8;
    dibujar();
    OK(en(0, 0) == 0x239);
    g.cps_a[CPSA_SCROLL1_X] = 0;

    /* SCROLL2 (16 x 16) con desplazamiento por línea */
    vram(0x4000 + 65 * 4, 0x2800);
    vram(0x4000 + 65 * 4 + 2, 2);
    g.cps_b[0x26 / 2] = capas(0, 1, 3, 2, 0x10);
    g.cps_a[CPSA_CONTROL] = 0;                          /* el control del CPS-A también la tiene que encender */
    dibujar();
    OK(en(0, 0) == 0x51);
    g.cps_a[CPSA_CONTROL] = 0x04;
    dibujar();
    OK(en(0, 0) == 0x425);
    vram(0x10000 + 2 * 16, 0xFFF0);                     /* la línea 16 del cuadro, corrida 16 píxeles */
    g.cps_a[CPSA_CONTROL] = 0x05;
    dibujar();
    OK(en(16, 0) == 0x425 && en(0, 0) == 0x51);
    g.cps_a[CPSA_FILAS] = 1;                            /* la tabla empieza una entrada más adelante */
    dibujar();
    OK(en(16, 0) != 0x425);

    /* Color: 4 bits de brillo y 4 de cada canal */
    g.paleta[0xBFF] = 0xF00F;
    g.paleta[0x51] = 0x0F00;
    g.cps_b[0x26 / 2] = 0;
    g.cps_a[CPSA_CONTROL] = 0;
    dibujar();
    OK(rgb(1, 0)[0] == 0 && rgb(1, 0)[1] == 0 && rgb(1, 0)[2] == 255);
    OK(rgb(0, 0)[0] == 85 && rgb(0, 0)[1] == 0 && rgb(0, 0)[2] == 0);

    /* El volteo de pantalla gira el cuadro 180° */
    g.cps_a[CPSA_CONTROL] = 0x8000;
    dibujar();
    OK(rgb(383, 223)[0] == 85 && rgb(0, 0)[2] == 255);
    g.cps_a[CPSA_CONTROL] = 0;
    im->voltear = 1;
    dibujar();
    OK(rgb(383, 223)[0] == 85);
    im->voltear = 0;

    /* Las estrellas: detrás de todo, solo si el set las tiene y con su bit puesto. La 1 (página 4) tapa a la 2 (página 5) */
    escena("sf2");
    Cps1VideoCfg con_estrellas = *g.video;
    con_estrellas.estrellas = 0x30;
    memset(gfx, 0x0F, 0x8000);                          /* 15 en los cinco bits bajos: sin estrella */
    gfx[8 * (2 * 256 + 16)] = 0x23;                     /* columna 2 de 32 píxeles y 3 más, línea 16, fila 1 de la paleta */
    gfx[8 * (2 * 256 + 17)] = 0xE4;
    gfx[8 * (2 * 256 + 18)] = 0xCF;
    gfx[8 * (2 * 256 + 16) + 4] = 0x43;
    gfx[8 * (2 * 256 + 19) + 4] = 0x45;
    g.cps_b[0x26 / 2] = capas(0, 2, 3, 1, 0x10);
    dibujar();
    OK(en(3, 0) == 0xBFF);
    g.video = &con_estrellas;
    dibujar();
    OK(en(3, 0) == 0x810 && en(4, 1) == 0x870 && en(15, 2) == 0xBFF && en(5, 3) == 0xA20 && en(4, 0) == 0xBFF);
    g.cuadros = 15 * 16;                                /* el pen avanza cada 16 cuadros, contando el que se dibuja */
    dibujar();
    OK(en(3, 0) == 0x81E && en(4, 1) == 0x87E);
    g.cuadros++;                                        /* y con el bit 7 da la vuelta a los 15 */
    dibujar();
    OK(en(3, 0) == 0x81F && en(4, 1) == 0x870);
    g.cuadros = 0;
    g.cps_a[CPSA_ESTRELLAS1_X] = 0x201;                 /* cada una con su desplazamiento */
    g.cps_a[CPSA_ESTRELLAS2_X + 1] = 0x102;
    dibujar();
    OK(en(2, 0) == 0x810 && en(3, 0) == 0xBFF && en(5, 1) == 0xA20);
    g.cps_a[CPSA_ESTRELLAS1_X] = g.cps_a[CPSA_ESTRELLAS2_X + 1] = 0;
    g.paleta[0x810] = 0xFF00;
    g.cps_a[CPSA_CONTROL] = 0x8000;                     /* con el volteo, un píxel más allá: 512 - x y 256 - y en vez de 511 y 255 */
    dibujar();
    OK(rgb(512 - 67 - 64, 256 - 16 - 16)[0] == 0);      /* ahí ya es la línea 224: no se ve */
    gfx[8 * (2 * 256 + 20)] = 0x23;
    dibujar();
    OK(rgb(512 - 67 - 64, 256 - 20 - 16)[0] == 255 && rgb(511 - 67 - 64, 255 - 20 - 16)[0] == 0);
    g.cps_a[CPSA_CONTROL] = 0;
    g.cps_b[0x26 / 2] = capas(0, 2, 3, 1, 0);
    dibujar();
    OK(en(3, 0) == 0xBFF);
    memset(gfx, 0xFF, 0x8000);
    pen_en(128, 0, 1);                                  /* los sprites de antes */
    pen_en(128, 15, 2);
    pen_en(256, 0, 4);

    /* La paleta se copia al escribir su base: las páginas habilitadas en orden, saltando el hueco de las otras */
    escena("sf2");
    g.cps_b[0x30 / 2] = 0x05;
    vram(0x14000, 0x1234);
    vram(0x14400, 0x5555);
    vram(0x14800, 0x2345);
    m68k_wr16(&g, 0x80010A, 0x9140);
    OK(g.paleta[0] == 0x1234 && g.paleta[0x200] == 0 && g.paleta[0x400] == 0x2345);
    g.cps_b[0x30 / 2] = 0x02;                           /* sin la página 0, la 1 lee desde la base */
    m68k_wr16(&g, 0x80010A, 0x9140);
    OK(g.paleta[0x200] == 0x1234);

    /* La tabla de sprites se copia en el vblank */
    escena("sf2");
    OK(g.cps_a[CPSA_OBJ] == 0x9200 && g.cps_a[CPSA_SCROLL2] == 0x9040 && g.obj[0] == 0);
    vram(0x20000, 0x0123);
    vram(0x10000, 0x0456);
    cps1_video_vblank(&g);
    OK(g.obj[0] == 0x0123);

    /* Los piratas: base de sprites fija, dibujados al revés y las capas corridas */
    escena("sf2yyc");
    cps1_video_vblank(&g);                              /* (la RAM de vídeo está a 0 tras la escena) */
    vram(0x10000, 0x0456);
    cps1_video_vblank(&g);
    OK(g.cps_a[CPSA_OBJ] == 0x9100 && g.obj[0] == 0x0456);
    sprite(0, 64, 16, 1, 5);
    sprite(1, 64, 16, 2, 6);
    sprite(2, 0, 0, 0, 0xFF00);
    dibujar();
    OK(en(0, 0) == 0x64);
    sprite(0, 0, 0, 0, 0xFF00);
    vram(258 * 4, 0x4000);
    vram(258 * 4 + 2, 3);
    g.cps_b[0x26 / 2] = capas(0, 2, 3, 1, 0x02);
    dibujar();
    OK(en(12, 0) == 0x237 && en(0, 0) != 0x237);

    /* ffight: cada tirada del CPS-B tiene el control de capas y el de la paleta en otro sitio. El código 0x4400 es el primero
     * de SCROLL1 en S224B y en S222B */
    static const struct { const char *set; u8 capas, paleta; u16 scroll1; } FFIGHT[] = {
        { "ffight", 0x2E, 0x2A, 0x02 },   { "ffighta", 0x2E, 0x2A, 0x02 },  { "ffightu", 0x2E, 0x2A, 0x02 },
        { "ffightu1", 0x2E, 0x2A, 0x02 }, { "ffightua", 0x26, 0x30, 0x02 }, { "ffightub", 0x30, 0x26, 0x20 },
        { "ffightuc", 0x28, 0x32, 0x02 }, { "ffightj", 0x2E, 0x2A, 0x02 },  { "ffightj1", 0x26, 0x30, 0x02 },
        { "ffightj2", 0x2C, 0x22, 0x02 }, { "ffightj3", 0x30, 0x26, 0x20 }, { "ffightj4", 0x28, 0x32, 0x02 },
        { "ffightjh", 0x26, 0x30, 0x02 },
    };
    for (size_t i = 0; i < sizeof FFIGHT / sizeof FFIGHT[0]; i++) {
        escena(FFIGHT[i].set);
        vram(258 * 4, 0x4400);
        vram(258 * 4 + 2, 3);
        g.cps_b[FFIGHT[i].capas / 2] = capas(0, 2, 3, 1, FFIGHT[i].scroll1);
        dibujar();
        OK(en(0, 0) == 0x233);
        g.cps_b[FFIGHT[i].capas / 2] = capas(0, 2, 3, 1, 0);
        dibujar();
        OK(en(0, 0) == 0xBFF);
        g.cps_b[FFIGHT[i].paleta / 2] = 0x01;
        vram(0x14000, 0x1234);
        m68k_wr16(&g, 0x80010A, 0x9140);
        OK(g.paleta[0] == 0x1234);
    }

    /* Las ventanas de más a los registros del CPS-A */
    escena("sf2m3");
    m68k_wr16(&g, 0x8001A0, 0x9123);
    m68k_wr16(&g, 0x8001C4, 0x1357);
    OK(g.cps_a[CPSA_OBJ] == 0x9123 && g.cps_b[0x14 / 2] == 0x1357);
    escena("sf2m10");
    m68k_wr16(&g, 0x8001A2, 0x9111);
    m68k_wr16(&g, 0x8001B2, 0x0042);
    OK(g.cps_a[CPSA_OBJ] == 0x9111 && g.cps_a[CPSA_SCROLL1_X + 2] == 0x0042);
    escena("sf2");
    m68k_wr16(&g, 0x8001A0, 0x9123);
    OK(g.cps_a[CPSA_OBJ] == 0x9200);

    cps1_imagen_liberar(im);
    free(gfx);
    g.gfx = NULL;

    /* La captura: test_cps1.py la lee y la compara */
    static const u8 PUNTOS[2 * 2 * 3] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 250, 251, 252 };
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/prueba.png", dir);
    OK(png_escribir_rgb(ruta, PUNTOS, 2, 2) == 0);
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "uso: test_cps1 CARPETA_VACIA\n"); return 2; }
    cargador(argv[1]);
    bus();
    entradas_y_registros();
    entradas_al_cruzar_el_cuadro();
    irq_y_tiempo();
    cuadros_y_volcado(argv[1]);
    sonido(argv[1]);
    estado();
    qsound_ram_comun();
    qsound_z80();
    qsound_eeprom_y_jugadores();
    qsound_estado();
    qsound_cargador(argv[1]);
    botones();
    tres_y_cuatro_jugadores();
    video(argv[1]);
    printf("%d comprobaciones, %d fallos\n", hechas, fallos);
    return fallos ? 1 : 0;
}
