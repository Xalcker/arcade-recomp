/*
 * Sonido de la placa konami-tmnt2 (ver kt2_sonido.h). Mapa del Z80 según MAME (ssriders_audio_map, en
 * src/mame/konami/tmnt2.cpp; tmnt2 lo usa tal cual):
 *   0x0000-0xEFFF  ROM (063b01.2f en TMNT2, 064e01.2f en Sunset Riders)
 *   0xF000-0xF7FF  RAM
 *   0xF800         YM2151, dirección (escritura); con A0=0 no hay lectura y da 0xFF
 *   0xF801         YM2151, dato (escritura) y estado (lectura)
 *   0xFA00-0xFA2F  K053260, lado del Z80
 *   0xFC00         aviso de atención al NMI (sound_arm_nmi_w: baja la línea y la bloquea 4 T)
 * El 68000 escribe 0x5C0600-0x5C0603 (solo bytes impares: latches y estado) y el kludge 0x5C0604 (IRQ del Z80). El K053260
 * pide NMI desde su pin SH1, que sube cada 4 disparos de 16 ticks de su reloj; solo la subida llega al Z80 (sh1_cb =
 * z80_nmi_w).
 *
 * YM2151: el chip es nucleos/ym2151, con sus temporizadores A y B y el estado que el programa del Z80 espera en un bucle. Su
 * IRQ no está conectada en ninguno de los dos juegos (MAME no le pone irq_handler).
 * K053260: las voces están en el núcleo común (nucleos/k053260/k260.c).
 *
 * Tiempo: todo se mide en ciclos del 68000 (16 MHz). El Z80 va a 8 MHz, así que una T son 2 ciclos. MAME no emula el ciclo de
 * espera de la ROM y la RAM del Z80 que dice su comentario de tmnt2_state::tmnt2; aquí tampoco (ver las fichas).
 *
 * Los dos juegos solo cambian en la mezcla del K053260 (KT2_AUD_K260_GANANCIA) y en el tamaño de las muestras.
 */
#include <string.h>

#include "kt2_oraculo.h"
#include "kt2_sonido.h"
#include "opm_temporizadores.h"

/* Los tiempos se cuentan desde el encendido, y una partida guardada sigue su cuenta: aquí ninguno se calcula con un producto que
 * crezca con ellos. */

/* El temporizador del K053260 dispara cada 16 ticks de su reloj: en esta vuelta (16 s) caben KT2_CLK_K053260 disparos justos */
#define K_VUELTA (16u * KT2_RELOJ_68000)
/* MAME junta el audio 50 veces por segundo */
#define MEZCLAS_HZ 50u
#define CICLOS_MEZCLA (KT2_RELOJ_68000 / MEZCLAS_HZ)
/* Lo más que dura una instrucción del Z80, en ciclos del 68000 */
#define INS_MAX (2u * 23u)

/* Ciclo del 68000 del disparo que sigue al del ciclo t (0: el encendido). Sale solo de t: con la cuenta de disparos, que es de 32
 * bits, a las 5 h 20 min volvía al del encendido y el Z80 no salía de ponerse al día */
static u64 disparo_siguiente(u64 t)
{
    const u64 fase = t % K_VUELTA;
    const u64 n = (fase * KT2_CLK_K053260 + K_VUELTA - 1u) / K_VUELTA;      /* disparos de la vuelta hasta t, con el suyo */
    return t - fase + (n + 1u) * K_VUELTA / KT2_CLK_K053260;
}

/* Lo que corre pocas veces, aparte: dentro de z80_read y del bucle del Z80, cada byte leído guardaba y restauraba los registros
 * que usa el generador de audio */
#define APARTE __attribute__((noinline))

/* --- Las muestras de cada chip: hasta el instante de cada acceso, contando la que cae en él, como MAME --- */

/* Las que lleva un chip en el ciclo del 68000 dado */
static u64 muestras_en(u64 ciclo)
{
    return ciclo / KT2_RELOJ_68000 * KT2_CHIPS_HZ + ciclo % KT2_RELOJ_68000 * KT2_CHIPS_HZ / KT2_RELOJ_68000 + 1u;
}

static APARTE void ym_hasta(Kt2 *g, u64 ciclo)
{
    for (const u64 n = muestras_en(ciclo); g->ym_n < n; g->ym_n++) {
        int32_t m[2];
        opm_muestra(&g->opm, m);
        for (int c = 0; c < 2; c++) g->ym_flujo[c][g->ym_n % KT2_FLUJO] = (float)m[c] / 32768.0f;
    }
}

static APARTE void k_hasta(Kt2 *g, u64 ciclo)
{
    for (const u64 n = muestras_en(ciclo); g->k_n < n; g->k_n++) {
        int32_t m[2];
        k260_muestra(&g->k260, g->kmuestras, KT2_KMUESTRAS_TAM, m);
        for (int c = 0; c < 2; c++) g->k_flujo[c][g->k_n % KT2_FLUJO] = (float)m[c] / 32768.0f;
    }
}

/* --- La mezcla: las dos salidas de cada chip, a su lado, a KT2_AUD_FRECUENCIA --- */

static int16_t a_16_bits(float v)
{
    v *= 32768.0f;
    return (int16_t)(v >= 32767.0f ? 32767 : v <= -32768.0f ? -32768 : (int)v);
}

static APARTE void mezclar(Kt2 *g)
{
    enum { BLOQUE = KT2_AUD_FRECUENCIA / MEZCLAS_HZ + 1 };
    float suma[2][BLOQUE];
    const u64 ciclo = ++g->mezclas * CICLOS_MEZCLA, hasta = g->mezclas * (KT2_AUD_FRECUENCIA / MEZCLAS_HZ) + 1u;
    const u32 n = (u32)(hasta - g->aud_n);              /* un bloque, y la primera vez con la muestra 0 */
    ym_hasta(g, ciclo);
    k_hasta(g, ciclo);
    memset(suma, 0, sizeof suma);
    for (int c = 0; c < 2; c++) {
        /* la suma es en float, como en MAME: compilada con FMA (-march=native) cambia en 1 alguna muestra */
        lofi_mezclar(&g->rs, g->k_flujo[c], KT2_FLUJO - 1u, suma[c], g->aud_n, KT2_AUD_K260_GANANCIA, n);
        lofi_mezclar(&g->rs, g->ym_flujo[c], KT2_FLUJO - 1u, suma[c], g->aud_n, 1.0f, n);
        for (u32 i = 0; i < n; i++) g->aud_anillo[2u * (u32)((g->aud_n + i) % KT2_AUD_ANILLO) + (u32)c] = a_16_bits(suma[c][i]);
    }
    g->aud_n += n;
}

size_t kt2_audio_leer(Kt2 *g, int16_t *dst, size_t max)
{
    if (g->aud_n - g->aud_leidas > KT2_AUD_ANILLO) g->aud_leidas = g->aud_n - KT2_AUD_ANILLO;   /* nadie leía: se pierde lo más viejo */
    size_t n = 0;
    while (n < max && g->aud_leidas < g->aud_n) {
        u32 i = (u32)(g->aud_leidas % KT2_AUD_ANILLO);
        dst[2 * n] = g->aud_anillo[2 * i];
        dst[2 * n + 1] = g->aud_anillo[2 * i + 1];
        n++;
        g->aud_leidas++;
    }
    return n;
}

/* --- YM2151, temporizadores y estado (nucleos/ym2151/opm_temporizadores.h) ---
 * Cuentan en 1/KT2_CLK_YM de ciclo del 68000, donde un ciclo del chip es entero. En ciclos del 68000 cada desbordamiento perdía
 * hasta uno, y como el programa del Z80 los sigue la deriva llegaba a ~10 ppm (0,28 ms tras 29 s respecto a MAME, medido en
 * Sunset).
 * En esa unidad 64 bits dan para 89 horas, así que no se cuentan desde el encendido sino desde un segundo antes del reloj del
 * Z80 (`base`, en ciclos del 68000): un desbordamiento pendiente nunca se atrasa más que una instrucción. */

#define YM_CICLO KT2_RELOJ_68000

static u64 ym_base(const Kt2 *g) { return g->zreloj > KT2_RELOJ_68000 ? g->zreloj - KT2_RELOJ_68000 : 0; }

static u64 ym_juntar(u64 base, u64 ciclo, u64 resto)
{
    return ciclo == OPM_NUNCA ? OPM_NUNCA : (ciclo - base) * KT2_CLK_YM + resto;
}

static void ym_separar(u64 base, u64 t, u64 *ciclo, u64 *resto)
{
    *ciclo = t == OPM_NUNCA ? OPM_NUNCA : base + t / KT2_CLK_YM;
    if (t != OPM_NUNCA) *resto = t % KT2_CLK_YM;
}

/* La placa los guarda en ciclos enteros y su resto. El ocupado va aparte, porque se queda en el pasado hasta la siguiente
 * escritura */
static OpmTemp ym_temporizadores(const Kt2 *g, u64 base)
{
    OpmTemp t = { ym_juntar(base, g->ym_a_proximo, g->ym_a_resto), ym_juntar(base, g->ym_b_proximo, g->ym_b_resto), 0,
                  g->ym_estado };
    return t;
}

static void ym_anotar(Kt2 *g, u64 base, const OpmTemp *t)
{
    ym_separar(base, t->a, &g->ym_a_proximo, &g->ym_a_resto);
    ym_separar(base, t->b, &g->ym_b_proximo, &g->ym_b_resto);
    g->ym_estado = t->estado;
}

/* El desbordamiento que cae en el ciclo dado */
static APARTE void ym_desborde(Kt2 *g, u64 ciclo)
{
    const u64 base = ym_base(g);
    OpmTemp t = ym_temporizadores(g, base);
    if (opm_temp_csm(&t, &g->opm)) ym_hasta(g, ciclo);
    opm_temp_vencer(&t, &g->opm, YM_CICLO);
    ym_anotar(g, base, &t);
}

static void ym_escribir_dato(Kt2 *g, u8 v, u64 ciclo)
{
    const u64 base = ym_base(g), ahora = ym_juntar(base, ciclo, 0);
    OpmTemp t = ym_temporizadores(g, base);
    ym_hasta(g, ciclo);
    if (g->ym_dir == 0x14) {
        opm_modo(&g->opm, v);
        opm_temp_control(&t, &g->opm, v, ahora, g->opm.relojes, YM_CICLO);
    } else {
        opm_escribir(&g->opm, g->ym_dir, v);
    }
    opm_temp_ocupar(&t, ahora, YM_CICLO);
    ym_anotar(g, base, &t);
    g->ym_ocupado_fin = base + (t.ocupado_fin + KT2_CLK_YM - 1u) / KT2_CLK_YM;      /* el primer ciclo en que ya está libre */
}

static u8 ym_leer_estado(Kt2 *g, u64 ciclo)
{
    const OpmTemp t = { OPM_NUNCA, OPM_NUNCA, g->ym_ocupado_fin, g->ym_estado };
    ym_hasta(g, ciclo);
    return opm_temp_estado(&t, ciclo);
}

/* --- K053260, lado del Z80 (MAME: k053260_device::read y ::write) --- */

static u8 k_z80_rd(Kt2 *g, u16 off, u64 ciclo)
{
    if (off < 0x02u) {                      /* latch que escribió el 68000 (0xFA00-0xFA01) */
        g->est_z80_latch++;
        return g->k53260[off];
    }
    if (off == 0x29u) {                     /* estado de las voces */
        k_hasta(g, ciclo);
        return k260_estado(&g->k260);
    }
    if (off == 0x2Eu) {                     /* ROM de muestras, solo con el bit 0 del modo */
        if (g->k260.modo & 1u) return k260_leer_rom(&g->k260, g->kmuestras, KT2_KMUESTRAS_TAM);
        return 0;
    }
    return 0;
}

static void k_z80_wr(Kt2 *g, u16 off, u8 v, u64 ciclo)
{
    if (off < 0x02u) return;                /* los latches del 68000 solo se leen desde el Z80 */
    if (off < 0x04u) {                      /* estado para el 68000 (0x5C0601 y 0x5C0603) */
        g->est_z80_estado++;
        g->k53260[off] = v;
        return;
    }
    k_hasta(g, ciclo);                      /* la escritura cambia las voces: antes, las muestras con el estado anterior */
    k260_escribir(&g->k260, (u8)off, v);
}

/* Un disparo del temporizador (MAME: update_state_outputs, con 4 estados). Solo el estado 0 (SH1 sube) llega al Z80. Si el
 * Z80 no bloqueó la línea, se pone pendiente un NMI; pero una línea ya alta no vuelve a generar flanco hasta que el Z80
 * escriba 0xFC00 (como MAME: set_input_line(NMI, ASSERT) solo crea flanco si la línea estaba baja). */
static void disparo(Kt2 *g)
{
    if ((g->k_disparo & 3u) == 0u && g->k_proximo >= g->nmi_fin) {
        if (!g->nmi_linea) {
            g->z80.nmi = 1;
            g->est_z80_nmi++;
        }
        g->nmi_linea = 1;
    }
    g->k_disparo++;                 /* da la vuelta a las 5 h 20 min sin perder la fase: solo se usan sus 2 bits bajos */
    g->k_proximo = disparo_siguiente(g->k_proximo);
}

/* --- Bus del Z80 (núcleo común: z80.h) ---
 * Cada acceso cae en su ciclo de máquina, no en el principio ni en el final de la instrucción (nucleos/z80_placa). Los de los
 * chips se ven desde fuera, así que solo pueden caer dentro de la franja que está corriendo */

static u64 ciclo_de_lectura(Kt2 *g)
{
    Kt2Paso *p = &g->paso;
    if (!p->en_curso) return g->zreloj;     /* una llamada suelta (las pruebas) */
    return g->zreloj + 2u * (unsigned)(z80_ciclo_lectura(p->op[0], p->op[1]) + 3 * p->lecturas++);
}

static u64 ciclo_de_escritura(Kt2 *g)
{
    Kt2Paso *p = &g->paso;
    if (!p->en_curso) return g->zreloj;
    const int n = p->escrituras++;
    return g->zreloj + 2u * (unsigned)(z80_ciclo_escritura(p->op[0], p->op[1], n) + p->mas);
}

/* ¿Cae en esta franja ese acceso a un chip? Si no, la instrucción no corre todavía: `paso` la deshace. La T que empieza en
 * `ciclo` cabe si termina en el límite o antes, contando que el límite puede caer a media T */
static int cabe(Kt2 *g, u64 ciclo)
{
    Kt2Paso *p = &g->paso;
    if (p->en_curso && !p->toco && ciclo + 1u >= p->limite) p->para = 1;
    p->toco = 1;
    return !p->para;
}

static void sin_dispositivo(Kt2 *g, u16 a)
{
    g->est_z80_sin_dispositivo++;
    g->z80_ult_sin_dispositivo = a;
}

/* Lo que hay en la memoria del Z80 */
static u8 memoria(const Kt2 *g, u16 a)
{
    return a < 0xF000u ? g->zrom[a] : a < 0xF800u ? g->zram[a - 0xF000u] : 0;
}

uint8_t z80_read(Kt2 *g, uint16_t a)
{
    if (a < 0xF800u) return memoria(g, a);
    const u64 ciclo = ciclo_de_lectura(g);
    if (!cabe(g, ciclo)) return 0;
    if (a == 0xF800u || a == 0xF801u) {
        g->est_z80_ym++;
        return a == 0xF800u ? 0xFF : ym_leer_estado(g, ciclo);
    }
    if (a >= 0xFA00u && a <= 0xFA2Fu) return k_z80_rd(g, (u16)(a - 0xFA00u), ciclo);
    sin_dispositivo(g, a);
    return 0xFF;
}

static void ram_escribir(Kt2 *g, u16 dir, u8 v)
{
    Kt2Paso *p = &g->paso;
    if (p->justo && p->guardadas < 2) {     /* por si la instrucción se deshace o la foto la corta */
        p->guardada[p->guardadas].dir = dir;
        p->guardada[p->guardadas].antes = g->zram[dir];
        p->guardada[p->guardadas++].ciclo = ciclo_de_escritura(g);
    }
    g->zram[dir] = v;
}

void z80_write(Kt2 *g, uint16_t a, uint8_t v)
{
    if (a < 0xF000u) return;                /* ROM */
    if (a < 0xF800u) { ram_escribir(g, (u16)(a - 0xF000u), v); return; }
    const u64 ciclo = ciclo_de_escritura(g);
    if (!cabe(g, ciclo)) return;
    if (oraculo_activo) oraculo_audio(g, a, v);     /* volcado del oráculo: YM2151, K053260 y rearme del NMI */
    if (a == 0xF800u) { g->est_z80_ym++; g->ym_dir = v; return; }
    if (a == 0xF801u) { g->est_z80_ym++; ym_escribir_dato(g, v, ciclo); return; }
    if (a >= 0xFA00u && a <= 0xFA2Fu) { k_z80_wr(g, (u16)(a - 0xFA00u), v, ciclo); return; }
    if (a == 0xFC00u) {                     /* sound_arm_nmi_w: la línea se libera y el K053260 espera 4 T */
        g->nmi_linea = 0;
        g->nmi_fin = ciclo + 2u * 4u;
        return;
    }
    sin_dispositivo(g, a);
}

uint8_t z80_in(Kt2 *g, uint16_t port)
{
    sin_dispositivo(g, port);               /* la placa no tiene E/S en el Z80 */
    return 0xFF;
}

void z80_out(Kt2 *g, uint16_t port, uint8_t v)
{
    (void)v;
    sin_dispositivo(g, port);
}

/* --- El Z80, por franjas ---
 * MAME reparte el tiempo en franjas que acaban en cada suceso (aquí, casi siempre un disparo del K053260: unos 71 ciclos). En cada
 * una corre primero el 68000 y después el Z80. Por eso el 68000 no ve lo que el Z80 hizo en la franja que está corriendo, y el Z80
 * ve lo que el 68000 dejó hasta el final de la suya. Sin esto, el 68000 salía hasta 71 ciclos antes de cada espera al Z80 y con ese
 * desfase todas las IRQ del juego caían en otra instrucción (medido en Sunset Riders). */

/* Un paso del Z80: la entrada a la NMI o a la IRQ, o una instrucción. 0 si la instrucción toca un chip más allá del límite: no
 * pasó nada, y será lo primero que corra en la franja siguiente */
static int paso(Kt2 *g)
{
    Kt2Paso *p = &g->paso;
    Z80 *z = &g->z80;
    int t = 0;
    p->lecturas = p->escrituras = p->toco = p->para = p->guardadas = 0;
    p->justo = g->zreloj + INS_MAX >= p->limite;
    p->en_curso = 1;
    if (!p->debe && (z->nmi || z->irq || z->halted)) {
        /* La línea INT del núcleo es de nivel y el núcleo no la baja al aceptarla: aquí se baja, como HOLD_LINE de MAME. Si se
         * acepta, z80_service toma la IRQ en este paso (con la NMI pendiente, esa tiene prioridad y la IRQ queda para después: por
         * eso acepta exige !nmi). Lo que apila cae en los ciclos de un RST, y con la IRQ, 2 T después */
        const int acepta = z->irq && z->iff1 && !z->ei && !z->nmi;
        p->op[0] = 0xC7;
        p->mas = z->nmi ? 0 : 2;
        t = z80_service(g, z);
        if (t && acepta) {
            z->irq = 0;
            g->est_z80_irq_acep++;
        }
    }
    if (!t) {
        /* La que quedó a medias ya había empezado: lo que se pidió después espera a que acabe */
        const Z80 antes = *z;
        const u8 nmi = z->nmi, irq = z->irq;
        if (p->debe) z->nmi = z->irq = 0;
        p->op[0] = memoria(g, z->pc);
        p->op[1] = memoria(g, (u16)(z->pc + 1u));
        p->mas = 0;
        t = z80_step(g, z);
        if (p->debe) { z->nmi = nmi; z->irq = irq; }
        p->debe = p->para;
        if (p->para) {
            *z = antes;
            while (p->guardadas) { p->guardadas--; g->zram[p->guardada[p->guardadas].dir] = p->guardada[p->guardadas].antes; }
            t = 0;
        }
    }
    p->en_curso = 0;
    g->zreloj += 2u * (unsigned)t;
    return t;
}

/* Todo lo que el Z80 empieza antes del límite */
static void correr(Kt2 *g, u64 limite)
{
    g->paso.limite = limite;
    while (g->zreloj + 1u < limite && paso(g)) { }
}

/* El próximo suceso: un disparo del K053260, un desbordamiento del YM2151 o una mezcla */
static u64 suceso_ciclo(const Kt2 *g)
{
    u64 t = (g->mezclas + 1u) * CICLOS_MEZCLA;
    if (g->k_proximo < t) t = g->k_proximo;
    if (g->ym_a_proximo < t) t = g->ym_a_proximo;
    return g->ym_b_proximo < t ? g->ym_b_proximo : t;
}

static void suceso(Kt2 *g, u64 t)
{
    if (t == g->ym_a_proximo || t == g->ym_b_proximo) ym_desborde(g, t);
    else if (t == g->k_proximo) disparo(g);
    else mezclar(g);
}

void kt2_sonido_franjas(Kt2 *g, u64 ciclo)
{
    for (u64 t; (t = suceso_ciclo(g)) <= ciclo; ) {
        correr(g, t);
        suceso(g, t);
    }
}

void kt2_sonido_hasta(Kt2 *g, u64 ciclo)
{
    kt2_sonido_franjas(g, ciclo);
    correr(g, ciclo);
}

/* --- Lo que hace el 68000. Su acceso empieza 4 ciclos antes de lo que ya cuenta g->cyc --- */

static u64 ciclo_del_68000(const Kt2 *g) { return g->cyc > 4u ? g->cyc - 4u : 0; }

u8 kt2_sonido_leer(Kt2 *g, unsigned i)
{
    kt2_sonido_franjas(g, ciclo_del_68000(g));
    return g->k53260[2u + (i & 1u)];
}

void kt2_sonido_escribir(Kt2 *g, unsigned i, u8 dato)
{
    kt2_sonido_franjas(g, ciclo_del_68000(g));
    g->k53260[i & 1u] = dato;
}

/* Pedirle la IRQ al Z80 corta la franja ahí mismo, como en MAME */
void kt2_sonido_kludge(Kt2 *g)
{
    kt2_sonido_hasta(g, ciclo_del_68000(g));
    g->z80.irq = 1;
    g->est_z80_irq++;
}

void kt2_sonido_foto(Kt2 *g, u64 ciclo, u8 *zram)
{
    const Kt2Paso *p = &g->paso;
    kt2_sonido_franjas(g, ciclo);
    memcpy(zram, g->zram, sizeof g->zram);
    /* La última instrucción puede haber cruzado el límite: lo que escribe después todavía no está */
    for (int i = p->guardadas - 1; i >= 0; i--)
        if (p->guardada[i].ciclo + 1u >= p->limite) zram[p->guardada[i].dir] = p->guardada[i].antes;
}

/* --- Encendido y reinicio --- */

static void chips_a_cero(Kt2 *g)
{
    z80_reset(&g->z80);
    memset(&g->paso, 0, sizeof g->paso);
    /* MAME (tmnt2_base_state::machine_reset): «Z80 _NMI goes low at same time as reset». La línea queda alta desde el
     * reinicio, así que el K053260 no puede dar flanco hasta que el Z80 escriba 0xFC00 */
    g->nmi_linea = 1;
    g->nmi_fin = 0;
    g->ym_dir = 0;
    OpmTemp t;
    opm_temp_iniciar(&t);
    ym_anotar(g, 0, &t);
    g->ym_a_resto = 0;
    g->ym_b_resto = 0;
    g->ym_ocupado_fin = 0;
}

void kt2_sonido_reiniciar(Kt2 *g, u64 ciclo)
{
    kt2_sonido_hasta(g, ciclo);
    /* como en MAME, el reinicio de la placa también reinicia el YM2151 (registros, operadores y timers) y las voces del
     * K053260 */
    ym_hasta(g, ciclo);
    k_hasta(g, ciclo);
    opm_reiniciar(&g->opm);
    k260_reiniciar(&g->k260);
    chips_a_cero(g);
}

void kt2_sonido_encender(Kt2 *g)
{
    memset(g->zram, 0, sizeof g->zram);
    memset(g->k53260, 0, sizeof g->k53260);
    memset(&g->k260, 0, sizeof g->k260);
    memset(g->ym_flujo, 0, sizeof g->ym_flujo);
    memset(g->k_flujo, 0, sizeof g->k_flujo);
    memset(g->aud_anillo, 0, sizeof g->aud_anillo);
    g->ym_n = g->k_n = g->aud_n = g->aud_leidas = g->mezclas = 0;
    lofi_iniciar(&g->rs, KT2_CHIPS_HZ, KT2_AUD_FRECUENCIA);
    opm_iniciar(&g->opm);
    opm_reiniciar(&g->opm);
    k260_reiniciar(&g->k260);
    g->zreloj = 0;
    g->k_disparo = 0;
    g->k_proximo = disparo_siguiente(0);
    if (KT2_ENCENDIDO_BORRA) {      /* las estadísticas del sonido, como las demás (kt2_placa.c) */
        g->est_z80_nmi = g->est_z80_irq = g->est_z80_irq_acep = 0;
        g->est_z80_latch = g->est_z80_estado = g->est_z80_ym = 0;
        g->est_z80_sin_dispositivo = 0;
        g->z80_ult_sin_dispositivo = 0;
    }
    chips_a_cero(g);
}
