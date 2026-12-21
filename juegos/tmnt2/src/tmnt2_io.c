/*
 * E/S de TMNT2 en el bus del 68000, según tmnt2_main_map de MAME (src/mame/konami/tmnt2.cpp). Mismo patrón que ss_io.c de
 * Sunset Riders, con lo que cambia en este mapa: la ROM llega a 0x0FFFFF, el chip de protección 053990 (0x1C0800-0x1C081F)
 * es solo de escritura, y lo que no se puede leer (las escrituras sueltas y lo que no tiene dispositivo) se lee como 0, que es
 * lo que da MAME (medido en tmnt2 y en ssriders).
 *
 * Reglas de byte (como MAME, que trabaja con palabras): el K052109 solo recibe el byte alto de una escritura de palabra; el
 * byte impar va a la otra mitad del chip (+0x2000). La EEPROM solo actúa si se escribe el byte bajo. Los puertos de entrada son
 * activos bajos: 1 = sin pulsar.
 *
 * Memoria que se guarda y se lee, sin más lógica: la paleta, la RAM de sprites, la prioridad (K053251) y el chip de tiles (K052109;
 * el dibujo es de G4: tmnt2_video.c). Con lógica en G4: los registros 6 y 7 del K053244 (el búfer de sprites) y el chip de
 * protección 053990 (tmnt2_prot.c: arma sprites en la RAM de sprites). El sonido (0x5C0600 y el kludge 0x5C0604) guarda los latches
 * del lado del 68000; el Z80, el YM2151 y el K053260 están en tmnt2_sonido.c (G5).
 */
#include "tmnt2_io.h"
#include "tmnt2_oraculo.h"
#include "tmnt2_prot.h"
#include "tmnt2_sonido.h"

#define K52109_BASE 0x600000u
#define IRQ_BIT     0x04u       /* bit 2 de 0x1D00: IRQ de vblank habilitada (y reconocida al bajar) */

/* Lee o escribe una palabra en memoria de byte (big-endian), según los bytes válidos */
static void mem_wr(u8 *m, u32 off, u16 dato, u16 lanes)
{
    if (lanes & T2_LANE_PAR)   m[off]     = (u8)(dato >> 8);
    if (lanes & T2_LANE_IMPAR) m[off + 1] = (u8)dato;
}

static u16 mem_rd(const u8 *m, u32 off)
{
    return (u16)((m[off] << 8) | m[off + 1]);
}

/* Sprites: el K053245 solo ve 0x800 bytes de los 0x4000 de la RAM (a la CPU le llegan todos). A1, A5 y A6 no llegan al chip: la
 * palabra i del chip es la palabra ((i & 7) << 1) | ((i >> 3) << 6) de la RAM (MAME: k053245_scattered_word_r/w en tmnt2.cpp). El
 * búfer es lo que dibuja el chip; se llena con lo que hay en la RAM de sprites cuando el juego toca el registro 6 del K053244. */
static void k53245_copiar(Tmnt2 *g)
{
    for (u32 i = 0; i < 0x400u; i++) {
        u32 w = ((i & 7u) << 1) | ((i >> 3) << 6);
        g->k53245_buf[i] = (u16)((g->spr[2 * w] << 8) | g->spr[2 * w + 1]);
    }
}

static void k53245_limpiar(Tmnt2 *g)
{
    for (u32 i = 0; i < 0x400u; i += 8) g->k53245_buf[i] = 0;     /* la palabra 0 de cada sprite: activo y prioridad */
}

/* Registros del K053244 (0x5A0000): A1 no está conectado, así que 0x5A0002 es un espejo de 0x5A0000. El registro r vive en el byte
 * 2 * (r & ~1) + (r & 1); tocar el 6 copia la RAM de sprites al búfer y el 7 lo limpia. */
static void k53244_wr(Tmnt2 *g, u32 off, u16 dato, u16 lanes)
{
    off &= ~2u;
    mem_wr(g->k53244, off, dato, lanes);
    if (off == 12u) {
        if (lanes & T2_LANE_PAR)   k53245_copiar(g);
        if (lanes & T2_LANE_IMPAR) k53245_limpiar(g);
    }
}

static u16 k53244_rd(Tmnt2 *g, u32 off)
{
    off &= ~2u;
    if (off == 12u) { k53245_limpiar(g); k53245_copiar(g); return 0; }   /* MAME evalúa los dos accesos; el juego los usa para escribir */
    return mem_rd(g->k53244, off);
}

/* ¿Está la pantalla en el vblank? El cuadro empieza en la línea 0 (el primero, TMNT2_CICLOS_FASE ciclos después del reset: los
 * 24 ciclos de líneas anteriores son el final del vblank del cuadro -1). MAME marca vblank desde la línea 240 (vbstart) hasta la
 * línea 16 (vbend) del cuadro siguiente: fuera del vblank solo están las 224 líneas visibles. Medido en MAME: las primeras lecturas
 * del puerto 0x1C0102, en el arranque, dan NVBLK = 0 (vblank) hasta pasar la línea 16. */
static int vblank(const Tmnt2 *g)
{
    int64_t t = (int64_t)(g->cyc - g->cuadro_ini);
    return t < (int64_t)(16u * TMNT2_CICLOS_LINEA) || t >= (int64_t)TMNT2_CICLOS_VBLANK;
}

/* Un gancho opcional para medir (G2.2): lo llama cada toque al watchdog, con el ciclo del 68000 ya puesto al día */
void (*tmnt2_gancho_watchdog)(Tmnt2 *g);

/* Un toque al watchdog: lo reinicia (MAME: reset16_w; leer también lo toca) */
static void watchdog_toca(Tmnt2 *g)
{
    g->wd_ultimo = g->cyc;
    g->est_wd_toques++;
    if (tmnt2_gancho_watchdog) tmnt2_gancho_watchdog(g);
}

/* Puerto 0x1C0102 (bits de la EEPROM y de la pantalla). Ver el puerto EEPROM de MAME en tmnt2.cpp:
 *   bit 0 DO, bit 1 RDY (1 = lista), bit 2 sin usar (0), bit 3 NVBLK (activo bajo: 0 en el vblank),
 *   bits 4-6 sin pulsar, bit 7 servicio (activo bajo). Los bits 8-15 no existen (valen 0). */
static u16 eeprom_puerto(const Tmnt2 *g)
{
    u16 v = (u16)(er5911_do(&g->eeprom) | (er5911_rdy(&g->eeprom) << 1));
    v |= 0x70u;
    if (!vblank(g)) v |= 0x08u;
    if (!g->servicio) v |= 0x80u;
    return v;
}

/* Escritura del byte bajo de 0x1C0200: DI en el bit 0, CS en el bit 1 y CLK en el bit 2. Las líneas se aplican en el orden de
 * MAME: DI, CS y luego CLK. La atenuación de la paleta (bits 3-4) y el banco de la ROM de sprites (bit 5) se guardan para G4. */
static void eeprom_ctrl(Tmnt2 *g, u16 dato, u16 lanes)
{
    if (!(lanes & T2_LANE_IMPAR)) return;
    u8 v = (u8)dato;
    g->reg_1c0200 = v;
    er5911_di(&g->eeprom, v & 1);
    er5911_cs(&g->eeprom, (v >> 1) & 1, g->cyc);
    er5911_clk(&g->eeprom, (v >> 2) & 1, g->cyc);
}

/* Registro 0x1D00 del chip K052109 (índice de palabra 0x1D00, byte par). Bajar el bit 2 reconoce la IRQ: la línea de nivel 4
 * baja (MAME: m_irq_handler(CLEAR_LINE) cuando ~data & irq_control, bit 2). */
static void k52109_irq_reg(Tmnt2 *g, u8 v)
{
    g->est_irq_reg_w++;
    if (!(v & IRQ_BIT) && (g->irq_k52109 & IRQ_BIT)) {
        g->cpu.ipl = 0;
        g->est_irq_ack++;
    }
    g->irq_k52109 = v;
}

/* El chip K052109 (0x600000-0x603FFF): el índice de palabra w = (dirección - base) / 2. El byte par es la mitad [0..0x1FFF] y
 * el impar la mitad [0x2000..0x3FFF], como en MAME (k052109_word_r/w). */
static u16 k52109_rd(const Tmnt2 *g, u32 a, u16 lanes)
{
    u32 w = (a - K52109_BASE) >> 1;
    if (lanes & T2_LANE_PAR) return (u16)(g->k52109[w] << 8);
    return g->k52109[w + 0x2000u];
}

/* Un gancho opcional para medir (G4): lo llama cada escritura del 68000 a la E/S, con el ciclo ya puesto al día */
void (*tmnt2_gancho_escritura)(Tmnt2 *g, u32 a, u16 dato, u16 lanes);

static void k52109_wr(Tmnt2 *g, u32 a, u16 dato, u16 lanes)
{
    u32 w = (a - K52109_BASE) >> 1;
    if (lanes & T2_LANE_PAR) {
        /* palabra o byte par: solo llega el byte alto (MAME: "word writes only affect the MSB") */
        u8 v = (u8)(dato >> 8);
        g->k52109[w] = v;
        if (w == 0x1D00u) k52109_irq_reg(g, v);
    } else {
        g->k52109[w + 0x2000u] = (u8)dato;
    }
}

int tmnt2_io_mapeada(u32 a)
{
    a &= 0xFFFFFFu;
    if (a >= 0x140000u && a < 0x141000u) return 1;      /* paleta */
    if (a >= 0x180000u && a < 0x184000u) return 1;      /* sprites */
    if (a >= 0x1C0000u && a < 0x1C0008u) return 1;      /* P1-P4 */
    if (a >= 0x1C0100u && a < 0x1C0104u) return 1;      /* monedas; EEPROM (lectura) */
    if (a >= 0x1C0200u && a < 0x1C0202u) return 1;      /* EEPROM (escritura) y gráficos */
    if (a >= 0x1C0300u && a < 0x1C0302u) return 1;      /* monedas, RMRD, atenuación */
    if (a >= 0x1C0400u && a < 0x1C0402u) return 1;      /* watchdog */
    if (a >= 0x1C0500u && a < 0x1C0580u) return 1;      /* RAM */
    if (a >= 0x1C0800u && a < 0x1C0820u) return 1;      /* protección 053990 (solo escritura) */
    if (a >= 0x5A0000u && a < 0x5A0020u) return 1;      /* K053244 */
    if (a >= 0x5C0600u && a < 0x5C0606u) return 1;      /* K053260 y control del sonido */
    if (a >= 0x5C0700u && a < 0x5C0720u) return 1;      /* K053251 */
    if (a >= K52109_BASE && a < 0x604000u) return 1;    /* K052109 */
    return 0;
}

u16 tmnt2_io_rd(Tmnt2 *g, u32 a, u16 lanes)
{
    a &= 0xFFFFFEu;
    if (a >= 0x140000u && a < 0x141000u) return mem_rd(g->pal, a - 0x140000u);
    if (a >= 0x180000u && a < 0x184000u) return mem_rd(g->spr, a - 0x180000u);
    if (a >= 0x1C0000u && a < 0x1C0008u) return (u16)(~g->pulsado[(a - 0x1C0000u) >> 1] & 0xFFu);
    if (a == 0x1C0100u) return (u16)(~g->monedas & 0xFFu);
    if (a == 0x1C0102u) return eeprom_puerto(g);
    if (a == 0x1C0400u) { watchdog_toca(g); return 0; }          /* reset16_r devuelve lo que se lee sin dispositivo: 0 */
    if (a >= 0x1C0500u && a < 0x1C0580u) return mem_rd(g->ram1c, a - 0x1C0500u);
    if (a >= 0x5A0000u && a < 0x5A0020u) return k53244_rd(g, a - 0x5A0000u);
    if (a >= 0x5C0600u && a < 0x5C0604u) {
        /* K053260, solo el byte bajo (umask 0x00FF de MAME): cada palabra tiene dos puertos del lado del juego; el que se lee es
         * el 2 + (palabra & 1), que escribe el Z80 (0xFA02-0xFA03 desde su lado) */
        g->est_sonido++;
        return (u16)g->k53260[2 + (((a - 0x5C0600u) >> 1) & 1)];
    }
    if (a >= K52109_BASE && a < 0x604000u) return k52109_rd(g, a, lanes);

    /* Escritura sola (0x1C0200, 0x1C0300, 0x1C0800-0x1C081F, 0x5C0604, 0x5C0700...): se lee lo de una dirección sin lectura, 0 */
    g->est_sin_logica++;
    return 0;
}

void tmnt2_io_wr(Tmnt2 *g, u32 a, u16 dato, u16 lanes)
{
    a &= 0xFFFFFEu;
    if (tmnt2_oraculo_activo) tmnt2_oraculo_w68k(g, a, dato, lanes);   /* solo anota lo que declara el volcado */
    if (tmnt2_gancho_escritura) tmnt2_gancho_escritura(g, a, dato, lanes);
    if (a >= 0x140000u && a < 0x141000u) { mem_wr(g->pal, a - 0x140000u, dato, lanes); return; }
    if (a >= 0x180000u && a < 0x184000u) { mem_wr(g->spr, a - 0x180000u, dato, lanes); return; }
    if (a == 0x1C0200u) { eeprom_ctrl(g, dato, lanes); return; }
    if (a == 0x1C0300u) { if (lanes & T2_LANE_IMPAR) g->reg_1c0300 = (u8)dato; return; }
    if (a == 0x1C0400u) { watchdog_toca(g); return; }
    if (a >= 0x1C0500u && a < 0x1C0580u) { mem_wr(g->ram1c, a - 0x1C0500u, dato, lanes); return; }
    if (a >= 0x1C0800u && a < 0x1C0820u) { tmnt2_prot_escribir(g, (a - 0x1C0800u) >> 1, dato, lanes); return; }
    if (a >= 0x5A0000u && a < 0x5A0020u) { k53244_wr(g, a - 0x5A0000u, dato, lanes); return; }
    if (a >= 0x5C0600u && a < 0x5C0604u) {
        /* K053260: el byte bajo va al puerto 0 o 1 del lado del juego (MAME: portdata[offset & 1]) */
        g->est_sonido++;
        if (lanes & T2_LANE_IMPAR) g->k53260[((a - 0x5C0600u) >> 1) & 1] = (u8)dato;
        return;
    }
    if (a == 0x5C0604u) { g->est_sonido++; tmnt2_sonido_kludge(g); return; }   /* el «kludge» que pide la IRQ del Z80 */
    if (a >= 0x5C0700u && a < 0x5C0720u) {
        if (lanes & T2_LANE_IMPAR) g->k53251[((a - 0x5C0700u) >> 1) & 0xF] = (u8)dato;
        return;
    }
    if (a >= K52109_BASE && a < 0x604000u) { k52109_wr(g, a, dato, lanes); return; }
    /* P1-P4, monedas y lectura de la EEPROM son solo de lectura: la escritura no hace nada */
}

void tmnt2_pulsar(Tmnt2 *g, int jugador, u8 mascara, int pulsado)
{
    if (jugador < 0 || jugador > 3) return;
    if (pulsado) g->pulsado[jugador] |= mascara;
    else         g->pulsado[jugador] &= (u8)~mascara;
}

void tmnt2_pulsar_monedas(Tmnt2 *g, u8 mascara, int pulsado)
{
    if (pulsado) g->monedas |= mascara;
    else         g->monedas &= (u8)~mascara;
}
