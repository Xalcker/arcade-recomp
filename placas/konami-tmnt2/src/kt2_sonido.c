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
 * K053260: las voces están en el núcleo común (nucleos/k053260/k260.c). Los dos chips generan una muestra cada 64 ciclos de
 * su reloj (3,579545 MHz): el audio se genera de forma perezosa, hasta el instante de cada escritura del Z80 y al final del
 * cuadro.
 *
 * Tiempo: todo se mide en ciclos del 68000 (16 MHz). El Z80 va a 8 MHz, así que una T son 2 ciclos. MAME no emula el ciclo de
 * espera de la ROM y la RAM del Z80 que dice su comentario de tmnt2_state::tmnt2; aquí tampoco (ver las fichas).
 *
 * El orden de las escrituras del Z80 a los chips es el de MAME; lo que cambia entre los dos juegos es la mezcla del K053260
 * (KT2_AUD_K260_GANANCIA) y el tamaño de las muestras.
 */
#include <string.h>

#include "kt2_oraculo.h"
#include "kt2_sonido.h"
#include "opm_temporizadores.h"

/* Los tiempos se cuentan desde el encendido, y una partida guardada sigue su cuenta: aquí ninguno se calcula con un producto que
 * crezca con ellos. */

/* El temporizador del K053260 dispara cada 16 ticks de su reloj: en esta vuelta (16 s) caben KT2_CLK_K053260 disparos justos */
#define K_VUELTA (16u * KT2_RELOJ_68000)

/* Ciclo del 68000 del disparo que sigue al del ciclo t (0: el encendido). Sale solo de t: con la cuenta de disparos, que es de 32
 * bits, a las 5 h 20 min volvía al del encendido y el Z80 no salía de ponerse al día */
static u64 disparo_siguiente(u64 t)
{
    const u64 fase = t % K_VUELTA;
    const u64 n = (fase * KT2_CLK_K053260 + K_VUELTA - 1u) / K_VUELTA;      /* disparos de la vuelta hasta t, con el suyo */
    return t - fase + (n + 1u) * K_VUELTA / KT2_CLK_K053260;
}

/* --- Audio: una muestra cada 64 ciclos del reloj de los chips --- */

/* Lo que corre pocas veces, aparte: dentro de z80_read y del bucle del Z80, cada byte leído guardaba y restauraba los registros
 * que usa el generador de audio */
#define APARTE __attribute__((noinline))

/* Genera las muestras que corresponden hasta el ciclo del 68000 dado */
APARTE void kt2_audio_hasta(Kt2 *g, u64 ciclo)
{
    const u64 vuelta = 64u * KT2_RELOJ_68000;       /* ciclos en los que caben KT2_CLK_YM muestras justas */
    const u64 n = ciclo / vuelta * KT2_CLK_YM + ciclo % vuelta * KT2_CLK_YM / vuelta;
    while (g->aud_n < n) {
        int32_t ym[2], k[2];
        opm_muestra(&g->opm, ym);
        k260_muestra(&g->k260, g->kmuestras, KT2_KMUESTRAS_TAM, k);
        for (int c = 0; c < 2; c++) {
            /* mezcla de MAME: YM2151 con ganancia 1,0 y K053260 con la del juego, cada salida a su lado */
            double v = (double)ym[c] + KT2_AUD_K260_GANANCIA * (double)k[c];
            long r = v < 0 ? (long)(v - 0.5) : (long)(v + 0.5);
            g->aud_anillo[2u * (u32)(g->aud_n % KT2_AUD_ANILLO) + (u32)c] = (int16_t)(r < -32768 ? -32768 : r > 32767 ? 32767 : r);
        }
        g->aud_n++;
    }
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

static void sin_dispositivo(Kt2 *g, u16 a)
{
    g->est_z80_sin_dispositivo++;
    g->z80_ult_sin_dispositivo = a;
}

/* --- K053260, lado del Z80 (MAME: k053260_device::read y ::write) --- */

static u8 k_z80_rd(Kt2 *g, u16 off)
{
    if (off < 0x02u) {                      /* latch que escribió el 68000 (0xFA00-0xFA01) */
        g->est_z80_latch++;
        return g->k53260[off];
    }
    if (off == 0x29u) {                     /* estado de las voces */
        kt2_audio_hasta(g, g->zreloj);
        return k260_estado(&g->k260);
    }
    if (off == 0x2Eu) {                     /* ROM de muestras, solo con el bit 0 del modo */
        if (g->k260.modo & 1u) return k260_leer_rom(&g->k260, g->kmuestras, KT2_KMUESTRAS_TAM);
        return 0;
    }
    return 0;
}

static void k_z80_wr(Kt2 *g, u16 off, u8 v)
{
    off &= 0x3Fu;
    if (off < 0x02u) return;                /* los latches del 68000 solo se leen desde el Z80 */
    if (off < 0x04u) {                      /* estado para el 68000 (0x5C0601 y 0x5C0603) */
        g->est_z80_estado++;
        g->k53260[off] = v;
        return;
    }
    kt2_audio_hasta(g, g->zreloj);          /* la escritura cambia las voces: antes, las muestras con el estado anterior */
    k260_escribir(&g->k260, (u8)off, v);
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

/* La placa los guarda en ciclos enteros y su resto: es el formato de los estados que ya están guardados. El ocupado va aparte,
 * porque se queda en el pasado hasta la siguiente escritura */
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
    if (opm_temp_csm(&t, &g->opm)) kt2_audio_hasta(g, ciclo);
    opm_temp_vencer(&t, &g->opm, YM_CICLO);
    ym_anotar(g, base, &t);
}

static void ym_escribir_dato(Kt2 *g, u8 v)
{
    const u64 base = ym_base(g), ahora = ym_juntar(base, g->zreloj, 0);
    OpmTemp t = ym_temporizadores(g, base);
    g->est_z80_ym++;
    kt2_audio_hasta(g, g->zreloj);
    if (g->ym_dir == 0x14) {
        opm_modo(&g->opm, v);
        /* kt2_audio_hasta no cuenta la muestra del instante 0, y MAME sí: es el +1. Sin él, el primer periodo de B salía una
         * muestra (17,9 µs) más largo y el Z80 iba 18 µs por detrás del de MAME para siempre (medido en Sunset) */
        opm_temp_control(&t, &g->opm, v, ahora, g->opm.relojes + 1u, YM_CICLO);
    } else {
        opm_escribir(&g->opm, g->ym_dir, v);
    }
    opm_temp_ocupar(&t, ahora, YM_CICLO);
    ym_anotar(g, base, &t);
    g->ym_ocupado_fin = base + t.ocupado_fin / KT2_CLK_YM;
}

/* En ciclos enteros del 68000, como se guarda el ocupado */
static u8 ym_leer_estado(const Kt2 *g)
{
    const OpmTemp t = { OPM_NUNCA, OPM_NUNCA, g->ym_ocupado_fin, g->ym_estado };
    return opm_temp_estado(&t, g->zreloj);
}

/* --- Bus del Z80 (núcleo común: z80.h) --- */

uint8_t z80_read(Kt2 *g, uint16_t a)
{
    if (a < 0xF000u) return g->zrom[a];
    if (a < 0xF800u) return g->zram[a - 0xF000u];
    if (a == 0xF800u || a == 0xF801u) {
        g->est_z80_ym++;
        if (a == 0xF800u) return 0xFF;
        return ym_leer_estado(g);
    }
    if (a >= 0xFA00u && a <= 0xFA2Fu) return k_z80_rd(g, (u16)(a - 0xFA00u));
    sin_dispositivo(g, a);
    return 0xFF;
}

/* sound_arm_nmi_w (0xFC00): el Z80 atendió el NMI; la línea se libera y el K053260 espera 4 T desde `ciclo` */
static void rearmar_nmi(Kt2 *g, u64 ciclo)
{
    g->nmi_linea = 0;
    g->nmi_fin = ciclo + 2u * 4u;
}

void z80_write(Kt2 *g, uint16_t a, uint8_t v)
{
    if (a < 0xF000u) return;                /* ROM */
    if (oraculo_activo) oraculo_audio(g, a, v);     /* volcado del oráculo: YM2151, K053260 y rearme del NMI */
    if (a < 0xF800u) { g->zram[a - 0xF000u] = v; return; }
    if (a == 0xF800u) { g->est_z80_ym++; g->ym_dir = v; return; }
    if (a == 0xF801u) { ym_escribir_dato(g, v); return; }
    if (a >= 0xFA00u && a <= 0xFA2Fu) { k_z80_wr(g, (u16)(a - 0xFA00u), v); return; }
    if (a == 0xFC00u) {
        /* La escritura es el último ciclo de la instrucción, no su principio: si la instrucción está corriendo, se aplica al
         * acabar (kt2_sonido_hasta), después de las subidas de SH1 que hayan ocurrido antes. Una llamada suelta (las pruebas)
         * la aplica ya */
        if (g->z80_en_paso) g->nmi_rearme = 1;
        else rearmar_nmi(g, g->zreloj);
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

/* --- Temporizador del K053260 y NMI --- */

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

/* Un paso del Z80: la entrada a la NMI o a la IRQ, o una instrucción. Devuelve sus T.
 * La línea INT del núcleo es de nivel y el núcleo no la baja al aceptarla: aquí se baja, como HOLD_LINE de MAME. Si se
 * acepta, z80_service toma la IRQ en este paso (con la NMI pendiente, esa tiene prioridad y la IRQ queda para después: por
 * eso acepta_irq exige !nmi). */
static int z80_un_paso(Kt2 *g)
{
    Z80 *z = &g->z80;
    int acepta_irq = z->irq && z->iff1 && !z->ei && !z->nmi;
    int t = z80_service(g, z);
    if (t) {
        if (acepta_irq) {
            z->irq = 0;
            g->est_z80_irq_acep++;
        }
        return t;
    }
    return z80_step(g, z);
}

/* --- API --- */

void kt2_sonido_reiniciar(Kt2 *g)
{
    z80_reset(&g->z80);
    /* MAME (tmnt2_base_state::machine_reset): «Z80 _NMI goes low at same time as reset». La línea queda alta desde el
     * reinicio, así que el K053260 no puede dar flanco hasta que el Z80 escriba 0xFC00 */
    g->nmi_linea = 1;
    g->nmi_fin = 0;
    g->z80_en_paso = 0;
    g->nmi_rearme = 0;
    /* como en MAME, el reinicio de la placa también reinicia el YM2151 (registros, operadores y timers) y las voces del
     * K053260 */
    kt2_audio_hasta(g, g->cyc);
    opm_reiniciar(&g->opm);
    k260_reiniciar(&g->k260);
    g->ym_dir = 0;
    OpmTemp t;
    opm_temp_iniciar(&t);
    ym_anotar(g, 0, &t);
    g->ym_a_resto = 0;
    g->ym_b_resto = 0;
    g->ym_ocupado_fin = 0;
}

void kt2_sonido_encender(Kt2 *g)
{
    memset(g->zram, 0, sizeof g->zram);
    memset(g->k53260, 0, sizeof g->k53260);
    memset(&g->k260, 0, sizeof g->k260);
    memset(g->aud_anillo, 0, sizeof g->aud_anillo);
    g->aud_n = g->aud_leidas = 0;
    opm_iniciar(&g->opm);
    g->zreloj = 0;
    g->k_disparo = 0;
    g->k_proximo = disparo_siguiente(0);
    if (KT2_ENCENDIDO_BORRA) {      /* las estadísticas del sonido, como las demás (kt2_placa.c) */
        g->est_z80_nmi = g->est_z80_irq = g->est_z80_irq_acep = 0;
        g->est_z80_latch = g->est_z80_estado = g->est_z80_ym = 0;
        g->est_z80_sin_dispositivo = 0;
        g->z80_ult_sin_dispositivo = 0;
    }
    kt2_sonido_reiniciar(g);
}

void kt2_sonido_hasta(Kt2 *g, u64 limite)
{
    for (;;) {
        /* el próximo suceso: un disparo del K053260 o un desbordamiento del YM2151 */
        const u64 t_ym = g->ym_a_proximo < g->ym_b_proximo ? g->ym_a_proximo : g->ym_b_proximo;
        const u64 t = t_ym < g->k_proximo ? t_ym : g->k_proximo;
        if (t <= g->zreloj) {
            if (t_ym < g->k_proximo) ym_desborde(g, t);
            else disparo(g);
            continue;
        }
        if (g->zreloj >= limite) break;
        g->z80_en_paso = 1;
        int pasos = z80_un_paso(g);
        g->z80_en_paso = 0;
        u64 fin = g->zreloj + 2u * (u64)pasos;
        if (g->nmi_rearme) {
            /* Sin esto, una subida de SH1 ocurrida antes de la escritura a 0xFC00 se tomaba como posterior. Con un programa que
             * espere el NMI siguiente con HALT y las interrupciones apagadas (el de TMNT2), el NMI entraba antes del HALT,
             * nadie volvía a liberar la línea y el Z80 se quedaba dormido para siempre (el audio moría a los 80 s de partida).
             * El de Sunset Riders tiene una sola escritura a 0xFC00, seguida de NOP y no de HALT, y en las partidas medidas
             * no llega a ejecutarla. Las subidas anteriores a la escritura se atienden primero, con la línea como estaba
             * (activa: no dan flanco; libre: dan el NMI), y el bloqueo de 4 T cuenta desde el final */
            g->nmi_rearme = 0;
            while (g->k_proximo <= fin) disparo(g);
            rearmar_nmi(g, fin);
        }
        g->zreloj = fin;
    }
}

void kt2_sonido_al_dia(Kt2 *g)
{
    kt2_sonido_hasta(g, g->cyc);
}

void kt2_sonido_kludge(Kt2 *g)
{
    g->z80.irq = 1;
    g->est_z80_irq++;
}
