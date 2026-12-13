/*
 * Sonido de Sunset Riders (ver ss_sonido.h). Mapa del Z80 según MAME (ssriders_audio_map, en
 * src/mame/konami/tmnt2.cpp):
 *   0x0000-0xEFFF  ROM (064e01.2f)
 *   0xF000-0xF7FF  RAM
 *   0xF800         YM2151, dirección (escritura); con A0=0 no hay lectura y da 0xFF
 *   0xF801         YM2151, dato (escritura) y estado (lectura)
 *   0xFA00-0xFA2F  K053260, lado del Z80
 *   0xFC00         aviso de atención al NMI (sound_arm_nmi_w: baja la línea y la bloquea 4 T)
 * El 68000 escribe 0x5C0600-0x5C0603 (solo bytes impares: latches y estado) y el kludge 0x5C0604 (IRQ del
 * Z80). El K053260 pide NMI desde su pin SH1, que sube cada 4 disparos de 16 ticks de su reloj; en ssriders
 * solo la subida llega al Z80 (sh1_cb = z80_nmi_w).
 *
 * YM2151: aquí se modelan sus temporizadores A y B y los flags de estado, que el programa del Z80 espera
 * en un bucle. Los periodos son los de ymfm (BSD-3): A = (1024 - NA) x 64 ciclos del YM; B = (256 - NB) x 1024.
 * No hay sonido ni ocupado (bit 7) hasta F5, y el IRQ del YM no está conectado en ssriders.
 *
 * Tiempo: todo se mide en ciclos del 68000 (16 MHz). El Z80 va a 8 MHz, así que una T son 2 ciclos.
 */
#include <string.h>

#include "z80.h"
#include "ss.h"
#include "ss_sonido.h"

#define SS_NUNCA (~(u64)0)       /* temporizador parado */

/* Ciclo del 68000 en que dispara el temporizador n del K053260 (el primero es n = 0): 16 ticks por disparo */
static u64 disparo_en(u32 n)
{
    return (u64)16u * (n + 1u) * 16000000u / SS_CLK_K053260;
}

/* Ciclos del 68000 que tardan `ciclos_ym` ciclos del reloj del YM2151 */
static u64 ym_en_cyc(u64 ciclos_ym)
{
    return ciclos_ym * 16000000u / SS_CLK_YM;
}

/* Periodo del timer A: NA = registros 0x10 (8 bits altos) y 0x11 (2 bits bajos) */
static u64 periodo_a(const Ss *g)
{
    unsigned na = (unsigned)g->ym_reg[0x10] << 2 | (g->ym_reg[0x11] & 3u);
    return ym_en_cyc((u64)(1024u - na) * 64u);
}

/* Periodo del timer B: NB = registro 0x12 */
static u64 periodo_b(const Ss *g)
{
    return ym_en_cyc((u64)(256u - g->ym_reg[0x12]) * 1024u);
}

static void sin_dispositivo(Ss *g, u16 a)
{
    g->est_z80_sin_dispositivo++;
    g->z80_ult_sin_dispositivo = a;
}

/* --- K053260, lado del Z80 (MAME: k053260_device::read y ::write) --- */

static u8 k_z80_rd(Ss *g, u16 off)
{
    if (off < 0x02u) {                      /* latch que escribió el 68000 (0xFA00-0xFA01) */
        g->est_z80_latch++;
        return g->k53260[off];
    }
    return 0;                               /* estado de voces (0x29) y ROM de muestras (0x2E): sin voces hasta F5 */
}

static void k_z80_wr(Ss *g, u16 off, u8 v)
{
    off &= 0x3Fu;
    if (off < 0x02u) return;                /* los latches del 68000 solo se leen desde el Z80 */
    if (off < 0x04u) {                      /* estado para el 68000 (0x5C0601 y 0x5C0603) */
        g->est_z80_estado++;
        g->k53260[off] = v;
        return;
    }
    g->k_reg[off] = v;                      /* voces, claves y modo: sin efecto hasta F5 */
}

/* --- YM2151 (temporizadores y flags; sin sonido hasta F5) --- */

/* Escritura del registro 0x14: flags de reset (bits 4 y 5), carga de los timers (bits 0 y 1). Cargar un
 * timer que ya corre no lo reinicia. Cuando el bit de carga se baja, el timer se para. */
static void ym_control(Ss *g, u8 v)
{
    u64 ahora = g->zreloj;
    if (v & 0x10u) g->ym_estado &= (u8)~0x01u;
    if (v & 0x20u) g->ym_estado &= (u8)~0x02u;
    if (v & 0x01u) { if (g->ym_a_proximo == SS_NUNCA) g->ym_a_proximo = ahora + periodo_a(g); }
    else g->ym_a_proximo = SS_NUNCA;
    if (v & 0x02u) { if (g->ym_b_proximo == SS_NUNCA) g->ym_b_proximo = ahora + periodo_b(g); }
    else g->ym_b_proximo = SS_NUNCA;
}

/* Desbordamiento de un timer: pone su flag si el bit de enable del 0x14 está activo (como ymfm) y vuelve a
 * contar desde el periodo anterior, para que no se acumule deriva. */
static void ym_desborde(Ss *g, int b, u64 t)
{
    if (!b) {
        if (g->ym_reg[0x14] & 0x04u) g->ym_estado |= 0x01u;
        g->ym_a_proximo = t + periodo_a(g);
    } else {
        if (g->ym_reg[0x14] & 0x08u) g->ym_estado |= 0x02u;
        g->ym_b_proximo = t + periodo_b(g);
    }
}

static void ym_escribir_dato(Ss *g, u8 v)
{
    g->est_z80_ym++;
    g->ym_reg[g->ym_dir] = v;
    if (g->ym_dir == 0x14) ym_control(g, v);
}

/* --- Bus del Z80 (núcleo común: z80.h) --- */

uint8_t z80_read(Ss *g, uint16_t a)
{
    if (a < 0xF000u) return g->zrom[a];
    if (a < 0xF800u) return g->zram[a - 0xF000u];
    if (a == 0xF800u || a == 0xF801u) {
        g->est_z80_ym++;
        return a == 0xF801u ? g->ym_estado : 0xFF;   /* ocupado (bit 7) = 0 hasta F5 */
    }
    if (a >= 0xFA00u && a <= 0xFA2Fu) return k_z80_rd(g, (u16)(a - 0xFA00u));
    sin_dispositivo(g, a);
    return 0xFF;
}

void z80_write(Ss *g, uint16_t a, uint8_t v)
{
    if (a < 0xF000u) return;                /* ROM */
    if (a < 0xF800u) { g->zram[a - 0xF000u] = v; return; }
    if (a == 0xF800u) { g->est_z80_ym++; g->ym_dir = v; return; }
    if (a == 0xF801u) { ym_escribir_dato(g, v); return; }
    if (a >= 0xFA00u && a <= 0xFA2Fu) { k_z80_wr(g, (u16)(a - 0xFA00u), v); return; }
    if (a == 0xFC00u) {                     /* sound_arm_nmi_w: el Z80 atendió el NMI; el K053260 espera 4 T */
        g->nmi_linea = 0;
        g->nmi_fin = g->zreloj + 2u * 4u;
        return;
    }
    sin_dispositivo(g, a);
}

uint8_t z80_in(Ss *g, uint16_t port)
{
    sin_dispositivo(g, port);               /* ssriders no tiene E/S en el Z80 */
    return 0xFF;
}

void z80_out(Ss *g, uint16_t port, uint8_t v)
{
    (void)v;
    sin_dispositivo(g, port);
}

/* --- Temporizador del K053260 y NMI --- */

/* Un disparo del temporizador (MAME: update_state_outputs, con 4 estados). Solo el estado 0 (SH1 sube) llega
 * al Z80. Si el Z80 no bloqueó la línea, se pone pendiente un NMI; pero una línea ya alta no vuelve a
 * generar flanco hasta que el Z80 escriba 0xFC00 (como MAME: set_input_line(NMI, ASSERT) solo crea flanco
 * si la línea estaba baja). */
static void disparo(Ss *g)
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
 * La línea INT del núcleo es de nivel y el núcleo no la baja al aceptarla: aquí se baja, como HOLD_LINE de
 * MAME. Si se acepta, z80_service toma la IRQ en este paso (con la NMI pendiente, esa tiene prioridad y la
 * IRQ queda para después: por eso acepta_irq exige !nmi). */
static int z80_un_paso(Ss *g)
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

void ss_sonido_reiniciar(Ss *g)
{
    z80_reset(&g->z80);
    /* como en MAME, el reinicio de la placa también reinicia el YM2151: registros y timers */
    memset(g->ym_reg, 0, sizeof g->ym_reg);
    g->ym_dir = 0;
    g->ym_estado = 0;
    g->ym_a_proximo = SS_NUNCA;
    g->ym_b_proximo = SS_NUNCA;
}

void ss_sonido_encender(Ss *g)
{
    memset(g->zram, 0, sizeof g->zram);
    memset(g->k53260, 0, sizeof g->k53260);
    memset(g->k_reg, 0, sizeof g->k_reg);
    g->zreloj = 0;
    g->k_disparo = 0;
    g->k_proximo = disparo_en(0);
    g->nmi_linea = 0;
    g->nmi_fin = 0;
    ss_sonido_reiniciar(g);
}

void ss_sonido_al_dia(Ss *g)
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
        if (g->zreloj >= g->cyc) break;
        g->zreloj += 2u * (u64)z80_un_paso(g);
    }
}

void ss_sonido_kludge(Ss *g)
{
    g->z80.irq = 1;
    g->est_z80_irq++;
}
