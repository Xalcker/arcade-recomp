/*
 * E/S de la placa konami-tmnt2: lo que hace cada fila del mapa (kt2_bus.c). Lo que cambia entre los dos juegos está en su
 * kt2_juego.h: el chip de protección en 0x1C0800.
 *
 * Reglas de byte (como MAME, que trabaja con palabras): el K052109 solo recibe el byte alto de una escritura de palabra; el
 * byte impar va a la otra mitad del chip (+0x2000). La EEPROM solo actúa si se escribe el byte bajo. Los puertos de entrada
 * son activos bajos: 1 = sin pulsar.
 *
 * Memoria que se guarda y se lee, sin más lógica: la prioridad (K053251) y el chip de tiles (K052109; el dibujo está en
 * kt2_video.c). Con lógica: los registros 6 y 7 del K053244 (el búfer de sprites) y el chip de protección. El sonido (0x5C0600
 * y el kludge 0x5C0604) guarda los latches del lado del 68000; el Z80, el YM2151 y el K053260 están en nucleos/konami_sonido.
 */
#include "kt2_io.h"
#include "kt2_oraculo.h"
#include "kt2_sonido.h"
#include "kt2_video.h"

#define K52109_BASE 0x600000u
#define IRQ_BIT     0x04u       /* bit 2 de 0x1D00: IRQ de vblank habilitada (y reconocida al bajar) */

/* Sprites: el K053245 solo ve 0x800 bytes de los 0x4000 de la RAM (a la CPU le llegan todos). A1, A5 y A6 no llegan al chip:
 * la palabra i del chip es la palabra ((i & 7) << 1) | ((i >> 3) << 6) de la RAM (MAME: k053245_scattered_word_r/w en
 * tmnt2.cpp). El búfer es lo que dibuja el chip; se llena con lo que hay en la RAM de sprites cuando el juego toca el
 * registro 6 del K053244. */
static void k53245_poner(Kt2 *g, u32 i, u16 v)
{
    if (g->k53245_buf[i] == v) return;
    KT2_VE(g, KT2_VE_SPRITES, i, v);
    g->k53245_buf[i] = v;
}

static void k53245_copiar(Kt2 *g)
{
    for (u32 i = 0; i < 0x400u; i++) {
        u32 w = ((i & 7u) << 1) | ((i >> 3) << 6);
        k53245_poner(g, i, (u16)((g->spr[2 * w] << 8) | g->spr[2 * w + 1]));
    }
}

static void k53245_limpiar(Kt2 *g)
{
    for (u32 i = 0; i < 0x400u; i += 8) k53245_poner(g, i, 0);     /* la palabra 0 de cada sprite: activo y prioridad */
}

/* Registros del K053244 (0x5A0000): A1 no está conectado, así que 0x5A0002 es un espejo de 0x5A0000. El registro r vive en
 * el byte 2 * (r & ~1) + (r & 1); tocar el 6 copia la RAM de sprites al búfer y el 7 lo limpia. */
static u32 k053244_off(u32 a) { return (a - 0x5A0000u) & ~3u; }

void kt2_k053244_escribir(Kt2 *g, u32 a, u16 dato, u16 mascara)
{
    const u32 off = k053244_off(a);
    if (mascara & BUS_PAR)   g->k53244[off]     = (u8)(dato >> 8);
    if (mascara & BUS_IMPAR) g->k53244[off + 1] = (u8)dato;
    KT2_VE(g, KT2_VE_K053244, off, g->k53244[off]);
    KT2_VE(g, KT2_VE_K053244, off + 1, g->k53244[off + 1]);
    if (off == 12u) {
        if (mascara & BUS_PAR)   k53245_copiar(g);
        if (mascara & BUS_IMPAR) k53245_limpiar(g);
    }
}

u16 kt2_k053244_leer(Kt2 *g, u32 a, u16 mascara)
{
    (void)mascara;
    const u32 off = k053244_off(a);
    if (off == 12u) { k53245_limpiar(g); k53245_copiar(g); return 0; }   /* MAME evalúa los dos accesos; el juego los usa para escribir */
    return (u16)(g->k53244[off] << 8 | g->k53244[off + 1]);
}

/* ¿Está la pantalla en el vblank? Va de la línea 240 a la 16 del cuadro siguiente (medido en MAME con los dos juegos). El cuadro
 * empieza en la línea 0; el primero, 24 líneas después del reset: los ciclos anteriores también son vblank */
static int vblank(const Kt2 *g)
{
    const int64_t t = (int64_t)(g->cyc - g->plan.inicio);
    return t < (int64_t)(16u * KT2_CICLOS_LINEA) || t >= (int64_t)KT2_CICLOS_VBLANK;
}

/* Un toque al watchdog: lo reinicia (MAME: reset16_w; leer también lo toca) */
static void watchdog_toca(Kt2 *g)
{
    g->est_wd_toques++;
    plan_perro_tocar(g);
}

/* Lo que se lee es lo de una dirección sin dispositivo (reset16_r) */
u16 kt2_perro_leer(Kt2 *g, u32 a, u16 mascara)
{
    (void)a; (void)mascara;
    watchdog_toca(g);
    return 0;
}

void kt2_perro_escribir(Kt2 *g, u32 a, u16 dato, u16 mascara)
{
    (void)a; (void)dato; (void)mascara;
    watchdog_toca(g);
}

/* P1-P4 y monedas, en el byte bajo */
u16 kt2_mandos_leer(Kt2 *g, u32 a, u16 mascara)
{
    (void)mascara;
    return (u16)(~g->pulsado[(a - 0x1C0000u) >> 1] & 0xFFu);
}

u16 kt2_monedas_leer(Kt2 *g, u32 a, u16 mascara)
{
    (void)a; (void)mascara;
    return (u16)(~g->monedas & 0xFFu);
}

/* Puerto 0x1C0102 (bits de la EEPROM y de la pantalla). Ver el puerto EEPROM de MAME en tmnt2.cpp:
 *   bit 0 DO, bit 1 RDY (1 = lista), bit 2 sin usar (0), bit 3 NVBLK (activo bajo: 0 en el vblank),
 *   bits 4-6 sin pulsar, bit 7 servicio (activo bajo). Los bits 8-15 no existen (valen 0). */
u16 kt2_eeprom_leer(Kt2 *g, u32 a, u16 mascara)
{
    (void)a; (void)mascara;
    u16 v = (u16)(er5911_do(&g->eeprom) | (er5911_rdy(&g->eeprom) << 1));
    v |= 0x70u;
    if (!vblank(g)) v |= 0x08u;
    if (!g->servicio) v |= 0x80u;
    return v;
}

/* Escritura del byte bajo de 0x1C0200: DI en el bit 0, CS en el bit 1 y CLK en el bit 2. Las líneas se aplican en el orden
 * de MAME: DI, CS y luego CLK. La atenuación de la paleta (bits 3-4) y el banco de la ROM de sprites (bit 5) se guardan para
 * el vídeo. */
void kt2_eeprom_escribir(Kt2 *g, u32 a, u16 dato, u16 mascara)
{
    (void)a;
    if (!(mascara & BUS_IMPAR)) return;
    u8 v = (u8)dato;
    if ((v ^ g->reg_1c0200) & 0x18u) KT2_VE(g, KT2_VE_1C0200, 0, v);
    g->reg_1c0200 = v;
    er5911_di(&g->eeprom, v & 1);
    er5911_cs(&g->eeprom, (v >> 1) & 1, g->cyc);
    er5911_clk(&g->eeprom, (v >> 2) & 1, g->cyc);
}

/* 0x1C0300: contadores de monedas, RMRD y atenuación */
void kt2_control_escribir(Kt2 *g, u32 a, u16 dato, u16 mascara)
{
    (void)a;
    if (!(mascara & BUS_IMPAR)) return;
    if ((dato ^ g->reg_1c0300) & 0x70u) KT2_VE(g, KT2_VE_1C0300, 0, (u8)dato);
    g->reg_1c0300 = (u8)dato;
}

/* Registro 0x1D00 del chip K052109 (índice de palabra 0x1D00, byte par). Bajar el bit 2 reconoce la IRQ: la línea de nivel 4
 * baja (MAME: m_irq_handler(CLEAR_LINE) cuando ~data & irq_control, bit 2). */
static void k52109_irq_reg(Kt2 *g, u8 v)
{
    g->est_irq_reg_w++;
    if (!(v & IRQ_BIT) && (g->irq_k52109 & IRQ_BIT)) {
        plan_irq_soltar(g, 4);
        g->est_irq_ack++;
    }
    g->irq_k52109 = v;
    KT2_ANOTA_IRQ_REG(g, v);
}

/* El chip K052109 (0x600000-0x603FFF): el índice de palabra w = (dirección - base) / 2. El byte par es la mitad [0..0x1FFF]
 * y el impar la mitad [0x2000..0x3FFF], como en MAME (k052109_word_r/w). */
u16 kt2_k052109_leer(Kt2 *g, u32 a, u16 mascara)
{
    u32 w = (a - K52109_BASE) >> 1;
    if (mascara & BUS_PAR) return (u16)(g->k52109[w] << 8);
    return g->k52109[w + 0x2000u];
}

void kt2_k052109_escribir(Kt2 *g, u32 a, u16 dato, u16 mascara)
{
    const u32 w = (a - K52109_BASE) >> 1;
    /* palabra o byte par: solo llega el byte alto (MAME: "word writes only affect the MSB") */
    const u32 i = mascara & BUS_PAR ? w : w + 0x2000u;
    const u8 v = (u8)(mascara & BUS_PAR ? dato >> 8 : dato);
    if (g->k52109[i] != v) KT2_VE(g, KT2_VE_TILES, i, v);
    g->k52109[i] = v;
    if (i == 0x1D00u) k52109_irq_reg(g, v);
}

/* El chip de protección de cada juego (juegos/<id>/src/<juego>_prot.c) */
u16 kt2_proteccion_leer(Kt2 *g, u32 a, u16 mascara)
{
    u16 v;
    return kt2_prot_leer(g, a & ~1u, &v) ? v : kt2_nada_leer(g, a, mascara);
}

void kt2_proteccion_escribir(Kt2 *g, u32 a, u16 dato, u16 mascara)
{
    kt2_prot_escribir(g, (a - 0x1C0800u) >> 1, dato, mascara);
}

/* K053260, solo el byte bajo (umask 0x00FF de MAME): cada palabra tiene dos puertos del lado del juego. El que se lee es el
 * 2 + (palabra & 1), que escribe el Z80 (0xFA02-0xFA03 desde su lado); el que se escribe, el 0 o el 1 (portdata[offset & 1]) */
u16 kt2_k053260_leer(Kt2 *g, u32 a, u16 mascara)
{
    (void)mascara;
    g->est_sonido++;
    return kt2_sonido_leer(g, (a - 0x5C0600u) >> 1);
}

void kt2_k053260_escribir(Kt2 *g, u32 a, u16 dato, u16 mascara)
{
    g->est_sonido++;
    if (mascara & BUS_IMPAR) kt2_sonido_escribir(g, (a - 0x5C0600u) >> 1, (u8)dato);
}

/* El «kludge» que pide la IRQ del Z80 */
void kt2_kludge_escribir(Kt2 *g, u32 a, u16 dato, u16 mascara)
{
    (void)a; (void)dato; (void)mascara;
    g->est_sonido++;
    kt2_sonido_kludge(g);
}

/* K053251: un registro por palabra, en el byte bajo */
void kt2_k053251_escribir(Kt2 *g, u32 a, u16 dato, u16 mascara)
{
    if (!(mascara & BUS_IMPAR)) return;
    const u32 r = ((a - 0x5C0700u) >> 1) & 0xF;
    KT2_VE(g, KT2_VE_K053251, r, (u8)dato);
    g->k53251[r] = (u8)dato;
}

/* Lo que solo se escribe se lee como una dirección sin dispositivo, pero se cuenta aparte */
u16 kt2_nada_leer(Kt2 *g, u32 a, u16 mascara)
{
    (void)a; (void)mascara;
    g->est_sin_logica++;
    return 0;
}

/* Y escribir en lo que solo se lee no hace nada */
void kt2_nada_escribir(Kt2 *g, u32 a, u16 dato, u16 mascara) { (void)g; (void)a; (void)dato; (void)mascara; }

void kt2_pulsar(Kt2 *g, int jugador, u8 mascara, int pulsado)
{
    if (jugador < 0 || jugador > 3) return;
    if (pulsado) g->pulsado[jugador] |= mascara;
    else         g->pulsado[jugador] &= (u8)~mascara;
}

void kt2_pulsar_monedas(Kt2 *g, u8 mascara, int pulsado)
{
    if (pulsado) g->monedas |= mascara;
    else         g->monedas &= (u8)~mascara;
}
