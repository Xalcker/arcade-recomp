/*
 * Una placa inventada para probar el run común (placas/comun/src/run.c) sin las ROM de ningún juego. El programa lo arma
 * test_run.py, que da su CRC-32 y su SHA-1 al compilar. Lo que hace de «código recompilado» es el mismo intérprete, contado como
 * nativo: con --romper K se equivoca en ese cuadro y con --interpretar lo deja todo sin contar.
 *
 * Con PLACA_CPU_Z80 lleva un Z80, con lo mismo en otras direcciones. Las diferencias están juntas, en «La placa».
 */
#include <stdio.h>
#include <string.h>

#ifdef PLACA_CPU_Z80
#include "bus_z80.h"
#define CPU_DE_LA_PLACA "Zilog Z80"
#define NIVEL    1              /* el de su IRQ, y el de la segunda que tiene el clon */
#define NIVEL_J  1
#define VECTOR   0x38
#define DIR_RAM  0x4000
#define DIR_PERRO 0x5002
#else
#include "bus.h"
#define CPU_DE_LA_PLACA "Motorola MC68000"
#define NIVEL    4
#define NIVEL_J  2
#define VECTOR   0x200
#define DIR_RAM  0x100000
#define DIR_PERRO 0x300000
#endif
#include "oraculo.h"
#include "run.h"

/* --- Los sets --- */

static const RomTrozo COMUNES[] = {
    { "prueba.bin", 0, 0x1000, PRUEBA_CRC, PRUEBA_SHA1, 0, ROM_LINEAL, 0, 0, 0x1000, 0 },
};
/* Cuadros de 2000 ciclos: 10 líneas de 200 */
static const ArcadeMaquina MAQUINA = {
    .chip = { { "maincpu", CPU_DE_LA_PLACA, 120000 }, { "ymsnd", "YM2151 OPM", 3579545 } },
    .ancho = 4, .alto = 2, .audio_hz = 6000,
    .pantalla = { .pixel_hz = 600, .pixeles = 1, .lineas = 10, .vblank = 0, .cuadro = 0 },
    .irq = { { 0, NIVEL, ARCADE_HOLD_LINE } }, .perro_ms = 1000,
};
/* El clon tiene otra máquina: el run tiene que tomar la del set que corre, no la del padre */
static const ArcadeMaquina MAQUINA_J = {
    .chip = { { "maincpu", CPU_DE_LA_PLACA, 120000 } },
    .ancho = 4, .alto = 2, .audio_hz = 3000,
    .pantalla = { .pixel_hz = 600, .pixeles = 1, .lineas = 10, .vblank = 0, .cuadro = 0 },
    .irq = { { 0, NIVEL, ARCADE_HOLD_LINE }, { 5, NIVEL_J, ARCADE_HOLD_LINE } }, .perro_ms = 1000,
};
/* Los dos llevan solo la ROM común */
static const ArcadeSet SETS[] = {
    GAME_SIN_ROMS("1990",  prueba,  NULL,     MAQUINA,   2, 1, 0, "Prueba", "Una prueba (World)"),
    GAME_SIN_ROMS("1991?", pruebaj, "prueba", MAQUINA_J, 4, 3, 0, "Prueba", "Una prueba (Japan)"),
};
static const char *const BANCOS[] = { "DSWA" };
static const ArcadeSets JUEGO = { "prueba", SETS, 2, COMUNES, 1, BANCOS, 1, NULL, 0 };

/* --- La placa --- */

#ifdef PLACA_CPU_Z80

unsigned char prueba_vector(const Prueba *g) { return g->vector; }

static u8 leer_mando(Prueba *g, u16 a) { return (u8)(a & 1 ? g->mando >> 8 : g->mando); }
static void tocar_perro(Prueba *g, u16 a, u8 d) { (void)a; (void)d; plan_perro_tocar(g); }
static void al_escribir(Prueba *g, u16 a, u8 d) { oraculo_escritura8(g, a, d); }
static void poner_vector(Prueba *g, u16 a, u8 d) { (void)a; g->vector = d; }

static const BusZ80Rango RANGOS[] = {
    BUS_Z80_ROM(0x0000, 0x0FFF, 0, rom, NULL),
    BUS_Z80_RAM(0x4000, 0x4FFF, 0, ram, NULL),
    BUS_Z80_ES (0x5000, 0x5001, 0, leer_mando, NULL),
    BUS_Z80_ES (0x5002, 0x5002, 0, NULL, tocar_perro),
};
static const BusZ80Rango PUERTOS[] = { BUS_Z80_ES(0x00, 0x00, 0, NULL, poner_vector) };
const BusZ80Mapa z80_mapa = { .rangos = RANGOS, .n = BUS_Z80_FILAS(RANGOS), .mascara = 0xFFFF, .al_escribir = al_escribir };
const BusZ80Mapa z80_puertos = { .rangos = PUERTOS, .n = BUS_Z80_FILAS(PUERTOS), .mascara = 0xFF };

#else

static u16 vector_leer(Prueba *g, u32 a, u16 m)
{
    if (g->al_leer_vector && m == BUS_PALABRA && a >= 0x64u && a <= 0x7Cu && !(a & 3)) g->al_leer_vector(g, (int)(a - 0x60u) / 4);
    a &= ~1u;
    return (u16)(g->rom[a] << 8 | g->rom[a + 1]);
}

static u16 leer_mando(Prueba *g, u32 a, u16 m) { (void)a; (void)m; return g->mando; }
static void tocar_perro(Prueba *g, u32 a, u16 d, u16 m) { (void)a; (void)d; (void)m; plan_perro_tocar(g); }
static void al_escribir(Prueba *g, u32 a, u16 d, u16 m) { oraculo_escritura(g, a & ~1u, d, m); }

static const BusRango RANGOS[] = {
    BUS_ROM(0x000000, 0x0000BF, rom, vector_leer, NULL),
    BUS_ROM(0x0000C0, 0x000FFF, rom[0xC0], NULL, NULL),
    BUS_RAM(0x100000, 0x100FFF, ram, NULL, NULL),
    BUS_ES (0x200000, 0x200001, leer_mando, NULL),
    BUS_ES (0x300000, 0x300001, NULL, tocar_perro),
};
const BusMapa m68k_mapa = { .rangos = RANGOS, .n = BUS_FILAS(RANGOS), .al_escribir = al_escribir };

void m68k_reset_line(Prueba *g) { (void)g; }

#endif

static void volcado(Prueba *g) { if (oraculo_toca(g) && oraculo_cabe()) oraculo_muestra(); }
static void fin(Prueba *g) { g->aud_n += 100; }

const PlanPlaca plan_placa = { .reiniciar = plan_reiniciar, .fin = fin, .volcado = volcado };

#ifdef PRUEBA_CON_RECOMP
static long romper = -1, romper_que;
static int interpretar;

/* Lo que `comparar` de run.c mira, una cosa cada vez */
static void equivocarse(Prueba *g)
{
    switch (romper_que) {
    case 0: g->ram[0x80] ^= 1; break;
    case 1: g->cyc += 2; break;
#ifdef PLACA_CPU_Z80
    case 2: g->cpu.ix ^= 1; break;
    case 4: g->cpu.halted ^= 1; break;
    case 8: g->cpu.wz ^= 1; break;
#else
    case 2: g->cpu.a[3] ^= 1; break;
    case 4: g->cpu.stopped ^= 1; break;
    case 8: g->exc_count[4]++; break;
#endif
    case 3: g->cpu.pc ^= 2; break;
    case 5: g->mando ^= 1; break;
    case 6: g->cuadros++; break;
    case 7: g->unmapped++; break;
    default: g->plan.perro_ciclo++; break;
    }
}

static void cuadro_nativo(Prueba *g)
{
    const unsigned long long antes = metrica.ins_int;
    plan_cuadro(g);
    if (interpretar) metrica_motivo(g, MOTIVO_FALTA, 0x104);
    else {
        metrica.ins_nat += metrica.ins_int - antes;
        metrica.ins_int = antes;
    }
    if ((long)g->cuadros == romper + 1) equivocarse(g);
}

#ifndef PLACA_CPU_Z80
/* Este programa mide las IRQ al leer el vector y el que no lleva código recompilado, al atenderlas */
static void medir_irq(Prueba *g) { g->al_leer_vector = run_vector; }
#define MEDIR_IRQ medir_irq
#else
#define MEDIR_IRQ NULL
#endif
#endif

/* --- Lo que pide el run --- */

static int cargar(Prueba *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    const RomRegion rom = { g->rom, sizeof g->rom };
    memset(g, 0, sizeof *g);
    if (o->imagen ? roms_imagen(o->imagen, sizeof g->rom, &rom, 1, err, errn)
                  : roms_cargar(&JUEGO, o->carpeta, o->set, &rom, 1, err, errn)) return 1;
    if (nvram) memcpy(g->nv, nvram, sizeof g->nv);
    else memset(g->nv, 0xFF, sizeof g->nv);
    const ArcadeSet *s = arcade_set(&JUEGO, o->set, NULL, 0);
    plan_encender(g, s ? s->maquina : &MAQUINA);
    return 0;
}

static const char *comparar(const Prueba *a, const Prueba *b) { return a->mando != b->mando ? "mando" : NULL; }

static int volcar(Prueba *g, const char *ruta, const char *set, uint64_t maximo)
{
    static const OraculoObserva OBSERVA[] = { { 'W', "main", DIR_PERRO, DIR_PERRO | 1, 1 } };
    OraculoForma f = { .juego = "prueba", .set = set, .nivel = NIVEL, .vector = VECTOR, .observa = OBSERVA, .n_observa = 1,
                       .de_16_bits = DIR_RAM < 0x10000 };
    oraculo_region(&f, "ram", "main", DIR_RAM, sizeof g->ram, g->ram, 1);
    return oraculo_abrir(ruta, &f, g, maximo);
}

static void estado(Prueba *g, EstadoPlaca *e)
{
    memset(e, 0, sizeof *e);
    e->magia = 0x41425250u;
    e->version = 1;
    e->rom = g->rom;
    e->rom_tam = sizeof g->rom;
    estado_tramo(e, g, sizeof *g);
#ifndef PLACA_CPU_Z80
    ESTADO_APARTE(e, g->jb);
#endif
    ESTADO_APARTE(e, g->trace);
    ESTADO_APARTE(e, g->plan.fijo);
    ESTADO_APARTE(e, g->al_leer_vector);
    ESTADO_APARTE(e, g->rom);
}

static size_t audio(Prueba *g, int16_t *m, size_t max)
{
    size_t n = 0;
    for (; n < max && g->aud_leidas < g->aud_n; n++, g->aud_leidas++) m[2 * n] = m[2 * n + 1] = (int16_t)(g->aud_leidas % 1000);
    return n;
}

static int hay_video;

static int video(Prueba *g, const RunOpciones *o, char *err, size_t errn)
{
    (void)g;
    if (!strcmp(o->set, "pruebaj")) { snprintf(err, errn, "ese set no tiene gráficos"); return 1; }
    hay_video = 1;
    return 0;
}

static const uint8_t *dibujar(Prueba *g, long k)
{
    static uint8_t rgb[4 * 2 * 3];
    memset(rgb, (int)(g->cuadros & 0xFF), sizeof rgb);
    return hay_video && k >= 0 ? rgb : NULL;
}

static uint8_t *nvram(Prueba *g) { return g->nv; }
static uint8_t *interruptor(Prueba *g, int banco) { (void)banco; return &g->interruptor; }
static void antes(Prueba *g, long k) { if (k == 3) g->nv[0] = 0x33; }
static void terminar(Prueba *g) { g->aud_n += 10; }
static const char *revisar(const RunOpciones *o) { return o->seed == 13 ? "con la semilla 13 no" : NULL; }
static void resumen(const Prueba *g, const char *set) { printf("%s: interruptor %02X\n", set, g->interruptor); }

static void ficha(Prueba *g, long k, const RunOpciones *o) { g->mando = (u16)(k + 0x100 * o->seed); }
static void jugar(Prueba *g, long k, const RunOpciones *o)
{
    const int letra = run_letra(k);
    g->mando = (u16)(letra < 0 ? 0x8000 + k + 0x100 * o->jugadores : 0x4000 + 0x100 * letra + k);
}

static const RunRegion REGIONES[] = { RUN_REGION("nvram", nv) };

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha", 0, ficha },
    { "--jugar", "juega", 1, jugar },
    { "--otra", "juega de otra forma", 1, jugar },
};
#ifdef PRUEBA_CON_RECOMP
static const RunOpcion OPCIONES[] = {
    { "--romper", RUN_NUM, &romper, 0, "K", "el código recompilado se equivoca en el fotograma K" },
    { "--romper-que", RUN_NUM, &romper_que, 0, "N", "en qué: 0 es la RAM; las demás, en equivocarse()" },
    { "--interpretar", RUN_SI, &interpretar, 1, NULL, "nada cuenta como nativo" },
};
#endif

const RunPlaca run_placa = {
    .sets = &JUEGO,
#ifdef PRUEBA_CON_RECOMP
    .set_recomp = "prueba", .cuadro_nativo = cuadro_nativo, .medir_irq = MEDIR_IRQ,
    .opciones = OPCIONES, .n_opciones = ROM_N(OPCIONES),
#endif
    .frames = 20, .ram_base = DIR_RAM, .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS),
    .cargar = cargar, .comparar = comparar, .oraculo = volcar, .estado = estado, .audio = audio, .dibujar = dibujar,
    .resumen = resumen, .revisar = revisar, .video = video, .antes = antes, .terminar = terminar, .nvram = nvram, .nvram_tam = 4,
    .regiones = REGIONES, .n_regiones = ROM_N(REGIONES), .letras = "ab.", .interruptor = interruptor,
};
