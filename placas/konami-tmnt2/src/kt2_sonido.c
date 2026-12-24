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
 * YM2151: sus temporizadores A y B y los flags de estado, que el programa del Z80 espera en un bucle, están aquí; la síntesis
 * es nucleos/ym2151. Los periodos son los de ymfm (BSD-3): A = (1024 - NA) x 64 ciclos del YM; B = (256 - NB) x 1024 menos
 * (muestras & 15) x 64 en la carga. Tras cada escritura el chip queda ocupado 64 ciclos del YM (bit 7 del estado). La IRQ
 * del YM no está conectada en ninguno de los dos juegos (MAME no le pone irq_handler).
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

#define KT2_NUNCA (~(u64)0)       /* temporizador parado */

/* Ciclo del 68000 en que dispara el temporizador n del K053260 (el primero es n = 0): 16 ticks por disparo */
static u64 disparo_en(u32 n)
{
    return (u64)16u * (n + 1u) * KT2_RELOJ_68000 / KT2_CLK_K053260;
}

/* Ciclos del 68000 que tardan `ciclos_ym` ciclos del reloj del YM2151 */
static u64 ym_en_cyc(u64 ciclos_ym)
{
    return ciclos_ym * KT2_RELOJ_68000 / KT2_CLK_YM;
}

/* Periodo del timer A en ciclos del YM: NA = registros 0x10 (8 bits altos) y 0x11 (2 bits bajos) */
static u64 ciclos_a(const Kt2 *g)
{
    unsigned na = (unsigned)g->opm.reg[0x10] << 2 | (g->opm.reg[0x11] & 3u);
    return (u64)(1024u - na) * 64u;
}

/* Periodo del timer B en ciclos del YM: NB = registro 0x12 */
static u64 ciclos_b(const Kt2 *g)
{
    return (u64)(256u - g->opm.reg[0x12]) * 1024u;
}

/* Ciclos del 68000 que dura un periodo de `ciclos_ym` ciclos del YM, sin perder la parte fraccionaria: el resto (en
 * 1/KT2_CLK_YM de ciclo) se arrastra al periodo siguiente. Con ym_en_cyc cada desbordamiento perdía hasta un ciclo, y como el
 * programa del Z80 sigue estos timers la deriva llegaba a ~10 ppm (0,28 ms tras 29 s respecto a MAME, medido en Sunset). */
static u64 periodo_ym(u64 *resto, u64 ciclos_ym)
{
    u64 num = *resto + ciclos_ym * KT2_RELOJ_68000;
    *resto = num % KT2_CLK_YM;
    return num / KT2_CLK_YM;
}

/* --- Audio: una muestra cada 64 ciclos del reloj de los chips --- */

/* Genera las muestras que corresponden hasta el ciclo del 68000 dado */
void kt2_audio_hasta(Kt2 *g, u64 ciclo)
{
    u64 n = ciclo * KT2_CLK_YM / (64u * KT2_RELOJ_68000);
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

/* --- YM2151 (temporizadores, flags y ocupado; la síntesis es nucleos/ym2151) --- */

/* Escritura del registro 0x14: flags de reset (bits 4 y 5), carga de los timers (bits 0 y 1). Cargar un timer que ya corre no
 * lo reinicia. Cuando el bit de carga se baja, el timer se para. */
static void ym_control(Kt2 *g, u8 v)
{
    u64 ahora = g->zreloj;
    if (v & 0x10u) g->ym_estado &= (u8)~0x01u;
    if (v & 0x20u) g->ym_estado &= (u8)~0x02u;
    if (v & 0x01u) {
        if (g->ym_a_proximo == KT2_NUNCA) {
            g->ym_a_resto = 0;
            g->ym_a_proximo = ahora + periodo_ym(&g->ym_a_resto, ciclos_a(g));
        }
    }
    else g->ym_a_proximo = KT2_NUNCA;
    if (v & 0x02u) {
        if (g->ym_b_proximo == KT2_NUNCA) {
            /* el multiplicador de 16 corre libre: el primer tick es más corto en (muestras & 15) muestras. En MAME ese contador
             * (m_total_clocks) cuenta también la muestra del instante 0, así que al escribir en el instante t vale
             * floor(t * fm) + 1 y no floor(t * fm), que es lo que lleva kt2_audio_hasta (medido en Sunset contra MAME: sin el
             * +1 el primer periodo salía una muestra, 17,9 µs, más largo y el Z80 iba 18 µs por detrás del de MAME para
             * siempre). */
            u64 ciclos = ((u64)(256u - g->opm.reg[0x12]) * 16u - ((g->opm.relojes + 1u) & 15u)) * 64u;
            g->ym_b_resto = 0;
            g->ym_b_proximo = ahora + periodo_ym(&g->ym_b_resto, ciclos);
        }
    }
    else g->ym_b_proximo = KT2_NUNCA;
}

/* Desbordamiento de un timer: pone su flag si el bit de enable del 0x14 está activo (como ymfm) y vuelve a contar desde el
 * periodo anterior, para que no se acumule deriva. */
static void ym_desborde(Kt2 *g, int b, u64 t)
{
    if (!b) {
        if (g->opm.reg[0x14] & 0x04u) g->ym_estado |= 0x01u;
        if (g->opm.reg[0x14] & 0x80u) {     /* modo CSM: el desbordamiento del timer A toca todos los canales */
            kt2_audio_hasta(g, t);
            opm_csm(&g->opm);
        }
        g->ym_a_proximo = t + periodo_ym(&g->ym_a_resto, ciclos_a(g));
    } else {
        if (g->opm.reg[0x14] & 0x08u) g->ym_estado |= 0x02u;
        g->ym_b_proximo = t + periodo_ym(&g->ym_b_resto, ciclos_b(g));
    }
}

static void ym_escribir_dato(Kt2 *g, u8 v)
{
    g->est_z80_ym++;
    kt2_audio_hasta(g, g->zreloj);
    if (g->ym_dir == 0x14) {
        opm_modo(&g->opm, v);
        ym_control(g, v);
    } else {
        opm_escribir(&g->opm, g->ym_dir, v);
    }
    g->ym_ocupado_fin = g->zreloj + ym_en_cyc(64u);      /* ymfm_set_busy_end(32 * prescaler 2) */
}

/* --- Bus del Z80 (núcleo común: z80.h) --- */

uint8_t z80_read(Kt2 *g, uint16_t a)
{
    if (a < 0xF000u) return g->zrom[a];
    if (a < 0xF800u) return g->zram[a - 0xF000u];
    if (a == 0xF800u || a == 0xF801u) {
        g->est_z80_ym++;
        if (a == 0xF800u) return 0xFF;
        return (u8)(g->ym_estado | (g->zreloj < g->ym_ocupado_fin ? 0x80u : 0u));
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
    if (kt2_oraculo_activo) kt2_oraculo_wz80(g, a, v);     /* volcado del oráculo: YM2151, K053260 y rearme del NMI */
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
    g->k_disparo++;
    g->k_proximo = disparo_en(g->k_disparo);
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
    g->ym_estado = 0;
    g->ym_ocupado_fin = 0;
    g->ym_a_proximo = KT2_NUNCA;
    g->ym_b_proximo = KT2_NUNCA;
    g->ym_a_resto = 0;
    g->ym_b_resto = 0;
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
    g->k_proximo = disparo_en(0);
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
        /* el próximo suceso: disparo del K053260 (0) o desbordamiento del timer A (1) o del B (2) */
        u64 t = g->k_proximo;
        int quien = 0;
        if (g->ym_a_proximo < t) { t = g->ym_a_proximo; quien = 1; }
        if (g->ym_b_proximo < t) { t = g->ym_b_proximo; quien = 2; }
        if (t <= g->zreloj) {
            if (quien == 0) disparo(g);
            else ym_desborde(g, quien == 2, t);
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
