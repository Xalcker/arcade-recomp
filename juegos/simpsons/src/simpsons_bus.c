/*
 * El mapa de la CPU principal de The Simpsons:
 *
 *   0x0000-0x3FFF   K052109, salvo lo que sigue
 *     0x0000-0x0FFF   la paleta, con el bit 0 de la ventana (0x1FC2)
 *     0x1F80-0x1FCF   la E/S: cada registro solo se lee o solo se escribe, y en el otro sentido responde el K052109
 *     0x2000-0x3FFF   la RAM de sprites y otros 4 KB, con el bit 1 de la ventana
 *   0x4000-0x5FFF   RAM de trabajo
 *   0x6000-0x7FFF   ROM con banco (SETLN)
 *   0x8000-0xFFFF   ROM fija
 *
 * La CPU llama aquí con g->cyc en la hora de ese acceso, que es cuando termina su ciclo (placas/comun/src/cpu_konami.h).
 */
#include "konami_correr.h"
#include "simpsons.h"
#include "simpsons_placa.h"

/* Ese instante para el sonido. Lo que se ve del Z80 son las franjas que acabaron antes */
static u64 instante(const Simpsons *g) { return g->cyc * SI_CICLO - 1u; }

void simpsons_tile(int capa, int banco, int color, uint8_t codigo_bajo, uint32_t *codigo, int *colsel)
{
    (void)capa;
    *codigo = (uint32_t)(codigo_bajo | (color & 0x3F) << 8 | banco << 14);
    *colsel = (color & 0xC0) >> 6;
}

/* --- La E/S --- */

/* 0x1F81: el interruptor de prueba y la EEPROM. Los demás bits no están conectados */
static u8 puerto_prueba(const Simpsons *g)
{
    const int listo = g->cyc >= g->ee_listo_en && er5911_rdy(&g->ee);
    return (u8)(0xCE | !g->prueba | er5911_do(&g->ee) << 4 | listo << 5);
}

/* 0x1FC2: la ventana, la FIRQ y la EEPROM. 0xFF no cambia nada: lo escribe la autoprueba */
static void escribir_1fc2(Simpsons *g, u8 v)
{
    if (v == 0xFF) return;
    g->ventana = v & 3u;
    g->firq_abierta = v >> 2 & 1u;
    if (!g->firq_abierta) plan_irq_soltar(g, KON_LA_FIRQ);
    const int escribia = er5911_escribiendo(&g->ee);
    er5911_di(&g->ee, v >> 7 & 1);
    er5911_cs(&g->ee, v >> 3 & 1, g->cyc);
    er5911_clk(&g->ee, v >> 4 & 1, g->cyc);
    if (!escribia && er5911_escribiendo(&g->ee)) g->ee_listo_en = g->cyc + SI_EE_ESCRITURA;
}

static void k052109_escribir(Simpsons *g, u16 a, u8 v)
{
    k052109_write(&g->k052109, a, v);
    if (a == 0x1D00u && !g->k052109.irq_enable) plan_irq_soltar(g, KON_LA_IRQ);
}

static u8 leer_es(Simpsons *g, u16 a)
{
    const int dos = g->fijo.jugadores == 2;     /* a los gabinetes de dos les faltan esos mandos y esas monedas */
    switch (a) {
    case 0x1F80:
        plan_mandos(g);
        return (u8)~(g->monedas & (dos ? 0x03 : 0x0F));
    case 0x1F81:
        plan_mandos(g);
        return puerto_prueba(g);
    case 0x1F90: case 0x1F91: case 0x1F92: case 0x1F93:
        plan_mandos(g);
        return dos && a >= 0x1F92 ? 0xFF : (u8)~g->mando[a - 0x1F90u];
    case 0x1FC4:
        ks_pedir_irq(g, instante(g));
        return 0;
    case 0x1FC6: case 0x1FC7:
        return ks_leer(g, a - 0x1FC6u, instante(g));
    case 0x1FC8: case 0x1FC9:
        return k053246_read(&g->k053247, a - 0x1FC8);
    case 0x1FCA:
        plan_perro_tocar(g);
        return 0;
    default:
        return k052109_read(&g->k052109, a, simpsons_tile);
    }
}

static void escribir_es(Simpsons *g, u16 a, u8 v)
{
    if (a >= 0x1FA0 && a <= 0x1FA7) { k053246_write(&g->k053247, a - 0x1FA0, v); return; }
    if (a >= 0x1FB0 && a <= 0x1FBF) { k053251_write(&g->k053251, a - 0x1FB0, v); return; }
    switch (a) {
    case 0x1FC0:                                /* bits 0 y 1, los contadores de monedas */
        g->k052109.rmrd = v >> 3 & 1u;
        g->k053247.objcha = !(v >> 5 & 1u);
        return;
    case 0x1FC2:
        escribir_1fc2(g, v);
        return;
    case 0x1FC6: case 0x1FC7:
        ks_escribir(g, a - 0x1FC6u, v, instante(g));
        return;
    default:
        k052109_escribir(g, a, v);
    }
}

/* --- El bus --- */

uint8_t konami_leer(Simpsons *g, uint16_t a)
{
    if (a >= 0x6000u) return g->rom[simpsons_en_rom(g, a)];
    if (a >= 0x4000u) return g->ram[a - 0x4000u];
    if (a >= 0x2000u && g->ventana & 2u) return a < 0x3000u ? g->spr[a - 0x2000u] : g->ram3000[a - 0x3000u];
    if (a < 0x1000u && g->ventana & 1u) return g->pal[a];
    if (a < 0x1F80u || a >= 0x2000u) return k052109_read(&g->k052109, a, simpsons_tile);
    const u8 v = leer_es(g, a);
    if (oraculo_activo) oraculo_lectura(g, a, v, 1);
    return v;
}

void konami_escribir(Simpsons *g, uint16_t a, uint8_t v)
{
    if (a >= 0x6000u) return;                   /* ROM */
    if (a >= 0x4000u) { g->ram[a - 0x4000u] = v; return; }
    /* Todo lo demás se ve: si el vblank empieza o termina a media instrucción, va antes que lo que ella escriba después */
    PLAN_AL_DIA(g);
    if (a >= 0x2000u && g->ventana & 2u) {
        if (a < 0x3000u) g->spr[a - 0x2000u] = v;
        else g->ram3000[a - 0x3000u] = v;
        return;
    }
    if (a < 0x1000u && g->ventana & 1u) {
        g->pal[a] = v;
        g->pal_escrita[a >> 1] = 1;
        return;
    }
    if (a < 0x1F80u || a >= 0x2000u) { k052109_escribir(g, a, v); return; }
    if (oraculo_activo) oraculo_escritura8(g, a, v);
    escribir_es(g, a, v);
}

/* Lo mismo que konami_leer, sin efectos: el código, los vectores y lo que mira quien mide */
uint8_t konami_ver(const Simpsons *g, uint16_t a)
{
    if (a >= 0x6000u) return g->rom[simpsons_en_rom(g, a)];
    if (a >= 0x4000u) return g->ram[a - 0x4000u];
    if (a >= 0x2000u && g->ventana & 2u) return a < 0x3000u ? g->spr[a - 0x2000u] : g->ram3000[a - 0x3000u];
    if (a < 0x1000u && g->ventana & 1u) return g->pal[a];
    return a < 0x1F80u || a >= 0x2000u ? k052109_read(&g->k052109, a, simpsons_tile) : 0;
}

void konami_lineas(Simpsons *g, uint8_t v) { g->banco = v & SI_BANCOS; }

uint32_t konami_en_rom(const Simpsons *g, uint16_t pc) { return pc >= SI_BANCO_DIR ? simpsons_en_rom(g, pc) : KON_SIN_ROM; }
