/*
 * Una placa inventada para probar el run común (placas/comun/src/run.c) sin las ROM de ningún juego. El programa lo arma
 * test_run.py, que da su CRC-32 y su SHA-1 al compilar. Lo que hace de «código recompilado» es el mismo intérprete, contado como
 * nativo: con --romper K se equivoca en ese cuadro y con --interpretar lo deja todo sin contar.
 */
#include <stdio.h>
#include <string.h>

#include "bus.h"
#include "oraculo.h"
#include "run.h"

#define CUADRO 2000u            /* ciclos */

/* --- Los sets --- */

static const RomTrozo COMUNES[] = {
    { "prueba.bin", 0, 0x1000, PRUEBA_CRC, PRUEBA_SHA1, 0, ROM_LINEAL, 0, 0, 0x1000, 0 },
};
static const ArcadeMaquina MAQUINA = {
    .chip = { { "maincpu", "Motorola MC68000", 120000 }, { "ymsnd", "YM2151 OPM", 3579545 } },
    .ancho = 4, .alto = 2, .cuadros_por_segundo = 60.0, .audio_hz = 6000, .irqs = 1u << 4,
};
/* El clon tiene otra máquina: el run tiene que tomar la del set que corre, no la del padre */
static const ArcadeMaquina MAQUINA_J = {
    .chip = { { "maincpu", "Motorola MC68000", 120000 } },
    .ancho = 4, .alto = 2, .cuadros_por_segundo = 60.0, .audio_hz = 3000, .irqs = 1u << 4 | 1u << 2,
};
/* Los dos llevan solo la ROM común */
static const ArcadeSet SETS[] = {
    GAME_SIN_ROMS("1990",  prueba,  NULL,     MAQUINA,   2, 1, 0, "Prueba", "Una prueba (World)"),
    GAME_SIN_ROMS("1991?", pruebaj, "prueba", MAQUINA_J, 4, 3, 0, "Prueba", "Una prueba (Japan)"),
};
static const ArcadeSets JUEGO = { "prueba", SETS, 2, COMUNES, 1 };

/* --- La placa --- */

static u16 leer_mando(Prueba *g, u32 a, u16 m) { (void)a; (void)m; return g->mando; }
static void tocar_perro(Prueba *g, u32 a, u16 d, u16 m) { (void)a; (void)d; (void)m; run_watchdog(g); }
static void al_escribir(Prueba *g, u32 a, u16 d, u16 m) { oraculo_escritura(g, a & ~1u, d, m); }

static const BusRango RANGOS[] = {
    BUS_ROM(0x000000, 0x000FFF, rom, NULL, NULL),
    BUS_RAM(0x100000, 0x100FFF, ram, NULL, NULL),
    BUS_ES (0x200000, 0x200001, leer_mando, NULL),
    BUS_ES (0x300000, 0x300001, NULL, tocar_perro),
};
const BusMapa m68k_mapa = { .rangos = RANGOS, .n = BUS_FILAS(RANGOS), .al_escribir = al_escribir };

void m68k_reset_line(Prueba *g) { (void)g; }

static int con_irq_por_vector;

void m68k_int_ack(Prueba *g, int nivel)
{
    g->cpu.ipl = 0;
    g->atendida = (u8)nivel;
    oraculo_irq(g, nivel);
    if (!con_irq_por_vector) run_irq(g, nivel);
}

static int despues(Prueba *g)
{
    if (g->atendida && con_irq_por_vector) run_vector(g, g->atendida);      /* ya con el SR y el PC en la pila */
    g->atendida = 0;
    if (oraculo_toca(g) && oraculo_cabe()) oraculo_muestra();
    if (g->cyc < (g->cuadros + 1) * CUADRO) return 0;
    g->cpu.ipl = 4;
    g->aud_n += 100;
    return 1;
}

static void inicio(Prueba *g) { (void)g; }

static void cuadro(Prueba *g)
{
    m68k_run(g, despues);
    g->cuadros++;
}

#ifdef PRUEBA_CON_RECOMP
static long romper = -1, romper_que;
static int interpretar;

/* Lo que `comparar` de run.c mira, una cosa cada vez */
static void equivocarse(Prueba *g)
{
    switch (romper_que) {
    case 0: g->ram[0x80] ^= 1; break;
    case 1: g->cyc += 2; break;
    case 2: g->cpu.a[3] ^= 1; break;
    case 3: g->cpu.pc ^= 2; break;
    case 4: g->cpu.stopped ^= 1; break;
    case 5: g->mando ^= 1; break;
    case 6: g->cuadros++; break;
    case 7: g->unmapped++; break;
    default: g->exc_count[4]++; break;
    }
}

static void cuadro_nativo(Prueba *g)
{
    const unsigned long long antes = metrica.ins_int;
    cuadro(g);
    if (interpretar) metrica_motivo(g, MOTIVO_FALTA, 0x104);
    else {
        metrica.ins_nat += metrica.ins_int - antes;
        metrica.ins_int = antes;
    }
    if ((long)g->cuadros == romper + 1) equivocarse(g);
}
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
    m68k_reset(g);
    return 0;
}

static const char *comparar(const Prueba *a, const Prueba *b) { return a->mando != b->mando ? "mando" : NULL; }

static int volcar(Prueba *g, const char *ruta, const char *set, uint64_t maximo)
{
    static const OraculoObserva OBSERVA[] = { { 'W', "main", 0x300000, 0x300001, 1 } };
    OraculoForma f = { .juego = "prueba", .set = set, .nivel = 4, .vector = 0x200, .observa = OBSERVA, .n_observa = 1 };
    oraculo_region(&f, "ram", "main", 0x100000, sizeof g->ram, g->ram, 1);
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
    ESTADO_APARTE(e, g->jb);
    ESTADO_APARTE(e, g->trace);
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

static void medir_irq(Prueba *g) { (void)g; }
static void medir_watchdog(Prueba *g) { (void)g; }
static uint8_t *nvram(Prueba *g) { return g->nv; }
static void antes(Prueba *g, long k) { if (k == 3) g->nv[0] = 0x33; }
static void terminar(Prueba *g) { g->aud_n += 10; }
static const char *revisar(const RunOpciones *o) { return o->seed == 13 ? "con la semilla 13 no" : NULL; }
static void resumen(const Prueba *g, const char *set) { printf("%s: interruptor %02X\n", set, g->interruptor); }

static void ficha(Prueba *g, long k, const RunOpciones *o) { g->mando = (u16)(k + 0x100 * o->seed); }
static void jugar(Prueba *g, long k, const RunOpciones *o) { g->mando = (u16)(0x8000 + k + 0x100 * o->jugadores); }

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha", 0, ficha },
    { "--jugar", "juega", 1, jugar },
    { "--otra", "juega de otra forma", 1, jugar },
};
static const RunOpcion OPCIONES[] = {
#ifdef PRUEBA_CON_RECOMP
    { "--romper", RUN_NUM, &romper, 0, "K", "el código recompilado se equivoca en el fotograma K" },
    { "--romper-que", RUN_NUM, &romper_que, 0, "N", "en qué: 0 es la RAM; las demás, en equivocarse()" },
    { "--interpretar", RUN_SI, &interpretar, 1, NULL, "nada cuenta como nativo" },
#endif
    { "--por-vector", RUN_SI, &con_irq_por_vector, 1, NULL, "la IRQ se anota con el PC de la pila" },
};

const RunPlaca run_placa = {
    .sets = &JUEGO,
#ifdef PRUEBA_CON_RECOMP
    .set_recomp = "prueba", .cuadro_nativo = cuadro_nativo,
#endif
    .con_roms = "PRUEBA_ROMS", .frames = 20, .ram_base = 0x100000, .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS),
    .cargar = cargar, .cuadro = cuadro, .comparar = comparar, .oraculo = volcar, .estado = estado, .audio = audio,
    .dibujar = dibujar, .medir_irq = medir_irq, .resumen = resumen, .revisar = revisar, .video = video, .antes = antes,
    .terminar = terminar, .medir_watchdog = medir_watchdog, .inicio = inicio, .despues = despues, .nvram = nvram, .nvram_tam = 4,
    .opciones = OPCIONES, .n_opciones = ROM_N(OPCIONES),
};
