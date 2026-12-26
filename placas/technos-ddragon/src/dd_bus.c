/*
 * El mapa de la CPU principal de la placa technos-ddragon:
 *
 *   0x0000-         RAM de trabajo (DD_RAM_TAM)
 *   DD_PAL_DIR      la paleta: 512 bytes con verde y rojo y otros 512 con el azul
 *   0x1800-0x1FFF   los caracteres, la capa de delante
 *   0x2000-0x27FF   la RAM común con la segunda CPU: 512 bytes, cuatro veces. Con la segunda en marcha se lee 0xFF y no se escribe
 *   0x2800-0x2FFF   los sprites
 *   0x3000-0x37FF   el fondo
 *   0x3800-0x380F   la E/S
 *   0x4000-0x7FFF   ROM con banco (0x3808)
 *   0x8000-0xFFFF   ROM fija
 *
 * La CPU llama aquí con g->cyc en la hora de ese acceso, que es cuando termina su ciclo. MAME mira antes de cada uno si se acabó su tramo, y
 * entonces corren las otras dos CPU: aquí es igual (PLAN_AL_DIA).
 */
#include "dd.h"
#include "dd_placa.h"
#include "m6809_correr.h"
#include "oraculo.h"

static void sin_dispositivo(Dd *g, u16 a)
{
    g->unmapped++;
    g->ult_sin_dispositivo = a;
}

/* --- La E/S --- */

static int segunda_detenida(const Dd *g) { return reparto_parada(&g->rep, DD_SEGUNDA, DD_EN_RESET | DD_EN_HALT) != 0; }

/* 0x3802: el botón de servicio, el tercer botón de cada jugador, el vblank y si la segunda CPU soltó el bus */
static u8 puerto_extra(const Dd *g)
{
    const int en_vblank = reparto_antes(reparto_hora(&g->rep, DD_PRINCIPAL, g->cyc), g->fin_vblank);
    return (u8)(!g->servicio | !(g->mando[0] & DD_B3) << 1 | !(g->mando[1] & DD_B3) << 2 | en_vblank << 3 | !segunda_detenida(g) << 4);
}

static u8 puerto(const Dd *g, u16 a)
{
    const u8 *m = g->mando;
    switch (a) {
    case 0x3800: return (u8)~((m[0] & 0x3F) | (m[0] & DD_START ? 0x40 : 0) | (m[1] & DD_START ? 0x80 : 0));
    case 0x3801: return (u8)~((m[1] & 0x3F) | (g->monedas & 3) << 6);
    case 0x3802: return puerto_extra(g);
    default:     return g->dsw[a - 0x3803u];
    }
}

/* 0x380B-0x380F hacen lo mismo al escribirlas que al leerlas, que es como escribir 0xFF */
static void pedir(Dd *g, u16 a, u8 v)
{
    reparto_acceso(&g->rep, g->cyc);
    switch (a) {
    case 0x380B: reparto_linea(&g->rep, DD_L_NMI, 0); break;
    case 0x380C: reparto_linea(&g->rep, DD_L_FIRQ, 0); break;
    case 0x380D: reparto_linea(&g->rep, DD_L_IRQ, 0); break;
    case 0x380E: reparto_avisar(&g->rep, DD_A_PESTILLO, v); break;
    default:     reparto_linea(&g->rep, DD_L_SEGUNDA_AVISO, 1); break;
    }
    dd_poner_alarma(g);
}

/* 0x3808: el noveno bit de los dos scrolls, la pantalla volteada, el reset y la parada de la segunda CPU, y el banco */
static void control(Dd *g, u8 v)
{
    g->scroll_x9 = v & 1u;
    g->scroll_y9 = v >> 1 & 1u;
    g->volteada = !(v & 4u);
    g->cpu.cambio |= g->banco != v >> 5;
    g->banco = v >> 5;
    reparto_acceso(&g->rep, g->cyc);
    reparto_linea(&g->rep, DD_L_SEGUNDA_RESET, !(v & 8u));
    reparto_linea(&g->rep, DD_L_SEGUNDA_HALT, v >> 4 & 1);
    dd_poner_alarma(g);
}

static u8 leer_es(Dd *g, u16 a)
{
    if (a <= 0x3804u) {
        plan_mandos(g);
        return puerto(g, a);
    }
    if (a >= 0x380Bu && a <= 0x380Fu) {
        pedir(g, a, 0xFF);
        return 0xFF;
    }
    sin_dispositivo(g, a);
    return 0;
}

static void escribir_es(Dd *g, u16 a, u8 v)
{
    if (a == 0x3808u) control(g, v);
    else if (a == 0x3809u) g->scroll_x = v;
    else if (a == 0x380Au) g->scroll_y = v;
    else if (a >= 0x380Bu && a <= 0x380Fu) pedir(g, a, v);
    else sin_dispositivo(g, a);
}

/* --- El bus --- */

/* Las memorias que solo toca la principal. NULL: en esa dirección hay otra cosa */
static u8 *memoria(Dd *g, u16 a)
{
    if (a < DD_RAM_TAM) return &g->ram[a];
    if (a >= DD_PAL_DIR && a < DD_PAL_DIR + sizeof g->pal) return &g->pal[a - DD_PAL_DIR];
    switch (a >> 11) {
    case 3: return &g->texto[a - 0x1800u];
    case 5: return &g->spr[a - 0x2800u];
    case 6: return &g->fondo[a - 0x3000u];
    default: return NULL;
    }
}

uint8_t m6809_leer(Dd *g, uint16_t a)
{
    PLAN_AL_DIA(g);
    if (a >= DD_BANCO_DIR) return g->rom[dd_en_rom(g, a)];
    const u8 *m = memoria(g, a);
    if (m) return *m;
    if (a >> 11 == 4) return segunda_detenida(g) ? g->comun[a % DD_COMUN_VE] : 0xFF;
    if (a < 0x3800u || a > 0x380Fu) {
        sin_dispositivo(g, a);
        return 0;
    }
    const u8 v = leer_es(g, a);
    if (oraculo_activo) oraculo_lectura(g, a, v, 1);
    return v;
}

void m6809_escribir(Dd *g, uint16_t a, uint8_t v)
{
    PLAN_AL_DIA(g);
    if (a >= DD_BANCO_DIR) return;              /* ROM */
    u8 *m = memoria(g, a);
    if (m) *m = v;
    else if (a >> 11 == 4) {
        if (segunda_detenida(g)) g->comun[a % DD_COMUN_VE] = v;
    } else if (a < 0x3800u || a > 0x380Fu) sin_dispositivo(g, a);
    else {
        if (oraculo_activo) oraculo_escritura8(g, a, v);
        escribir_es(g, a, v);
    }
}

/* Lo mismo que m6809_leer, sin efectos: el código, los vectores y lo que mira quien mide */
uint8_t m6809_ver(const Dd *g, uint16_t a)
{
    if (a >= DD_BANCO_DIR) return g->rom[dd_en_rom(g, a)];
    const u8 *m = memoria((Dd *)g, a);
    if (m) return *m;
    if (a >> 11 == 4) return segunda_detenida(g) ? g->comun[a % DD_COMUN_VE] : 0xFF;
    return a >= 0x3800u && a <= 0x3804u ? puerto(g, a) : 0;
}

uint32_t m6809_en_rom(const Dd *g, uint16_t pc) { return pc >= DD_BANCO_DIR ? dd_en_rom(g, pc) : M9_SIN_ROM; }
