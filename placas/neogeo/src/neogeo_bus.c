/*
 * El mapa del 68000 de Neo Geo MVS (nucleos/bus), como neogeo.cpp de MAME 0.289.
 *
 *   000000-0FFFFF  programa del cartucho; los primeros 128 bytes, de la BIOS hasta que el latch diga otra cosa
 *   100000-1FFFFF  RAM de trabajo (64 KB, repetida)
 *   200000-2FFFFF  la ventana de bancos: en los cartuchos de hasta 1 MB, el principio del programa
 *   300000-3BFFFF  entradas, latches, E/S y el latch del sistema
 *   3C0000-3DFFFF  los registros del vídeo
 *   400000-7FFFFF  paleta (8 KB a la vista, repetidos)
 *   800000-BFFFFF  tarjeta de memoria (sin tarjeta)
 *   C00000-CFFFFF  BIOS (128 KB, repetida)
 *   D00000-DFFFFF  RAM con pila (64 KB, repetida)
 *
 * Lo que no tiene dispositivo se lee como lo que quedó en el bus: la palabra en la que está el PC.
 */
#include "bus.h"
#include "neogeo.h"
#include "neogeo_oraculo.h"
#include "neogeo_placa.h"
#include "neogeo_sonido.h"
#include "neogeo_video.h"

/* El ciclo en que MAME hace el acceso: el bus ya contó sus 4 */
#define ACCESO(g) ((g)->cyc - 4u)

static u16 palabra(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }

static void poner(u8 *p, u16 dato, u16 mascara)
{
    if (mascara & BUS_PAR) p[0] = (u8)(dato >> 8);
    if (mascara & BUS_IMPAR) p[1] = (u8)dato;
}

static u16 abierto(Neogeo *g) { return m68k_peek16(g, g->cpu.pc); }

static u16 abierto_leer(Neogeo *g, u32 a, u16 mascara)
{
    (void)mascara;
    bus_sin_dispositivo(g, a);
    return abierto(g);
}

/* Los vectores. La medida de la IRQ: la lectura del vector autovector (niveles 1 a 3, 0x64-0x6C) */
static u16 vector_leer(Neogeo *g, u32 a, u16 mascara)
{
    if (mascara == BUS_PALABRA && a >= 0x64u && a <= 0x6Cu && !(a & 3)) {
        if (g->al_leer_vector) g->al_leer_vector(g, (int)(a - 0x60u) / 4);
        /* El 68000 de MAME también corta su parte a media entrada de la IRQ: si el vector ya cae en el tramo siguiente, las demás
         * corren antes. El volcado toma la muestra aquí, como MAME */
        neogeo_al_dia_vector(g);
        if (oraculo_activo) neogeo_oraculo_despues(g);
    }
    a &= ~1u;
    return palabra((ng_latch(g, NG_LATCH_VECTORES) ? g->rom : g->bios) + a);
}

/* La RAM repetida */
static u16 ram_leer(Neogeo *g, u32 a, u16 mascara) { (void)mascara; return palabra(g->ram + (a & (NG_RAM_TAM - 2u))); }
static void ram_escribir(Neogeo *g, u32 a, u16 dato, u16 mascara) { poner(g->ram + (a & (NG_RAM_TAM - 2u)), dato, mascara); }

/* La BIOS repetida */
static u16 bios_leer(Neogeo *g, u32 a, u16 mascara) { (void)mascara; return palabra(g->bios + (a & (NG_BIOS_TAM - 2u))); }

/* La RAM con pila: solo se escribe con el latch */
static u16 sram_leer(Neogeo *g, u32 a, u16 mascara) { (void)mascara; return palabra(g->sram + (a & (NG_SRAM_TAM - 2u))); }
static void sram_escribir(Neogeo *g, u32 a, u16 dato, u16 mascara)
{
    if (ng_latch(g, NG_LATCH_SRAM)) poner(g->sram + (a & (NG_SRAM_TAM - 2u)), dato, mascara);
}

/* La paleta: el banco que dice el latch */
static u8 *color(Neogeo *g, u32 a) { return g->pal + (ng_latch(g, NG_LATCH_PALETA) ? NG_PAL_BANCO : 0) + (a & (NG_PAL_BANCO - 2u)); }
static u16 paleta_leer(Neogeo *g, u32 a, u16 mascara) { (void)mascara; return palabra(color(g, a)); }
static void paleta_escribir(Neogeo *g, u32 a, u16 dato, u16 mascara)
{
    neogeo_video_hasta(g, ACCESO(g));
    poner(color(g, a), dato, mascara);
}

/* Sin tarjeta de memoria: todo en unos, con 2 ciclos de espera */
static u16 tarjeta_leer(Neogeo *g, u32 a, u16 mascara) { (void)a; (void)mascara; g->cyc += 2; return 0xFFFF; }
static void tarjeta_escribir(Neogeo *g, u32 a, u16 dato, u16 mascara) { (void)a; (void)dato; (void)mascara; g->cyc += 2; }

/* 0x300000: el mando 1 y los interruptores; desde 0x300080, el botón de prueba */
static u16 p1_leer(Neogeo *g, u32 a, u16 mascara)
{
    (void)mascara;
    if (a & 0x80) return g->prueba ? 0xFF00 : 0xFF80;
    return (u16)((u16)(~g->p1 & 0xFFu) << 8 | g->dip);
}

static void perro_escribir(Neogeo *g, u32 a, u16 dato, u16 mascara)
{
    (void)a; (void)dato;
    if (mascara & BUS_IMPAR) plan_perro_tocar(g);
}

/* 0x320000: lo que dejó el Z80 y las monedas, con los pulsos del reloj */
static u16 monedas_leer(Neogeo *g, u32 a, u16 mascara)
{
    (void)a; (void)mascara;
    neogeo_al_dia(g);
    const u64 t = ACCESO(g);
    unsigned v = 0x1F;                              /* activas bajas: monedas 1 y 2, servicio, y las 3 y 4, que no hay */
    v &= ~(unsigned)(g->monedas & 3u);
    if (g->servicio) v &= ~4u;
    v |= (unsigned)upd4990a_tp(&g->rtc, t) << 6 | (unsigned)upd4990a_dout(&g->rtc, t) << 7;
    return (u16)(g->latch_68k << 8 | v);
}

static void sonido_escribir(Neogeo *g, u32 a, u16 dato, u16 mascara)
{
    (void)a;
    neogeo_al_dia(g);
    if (mascara & BUS_PAR) neogeo_latch_escribir(g, ACCESO(g), (u8)(dato >> 8));
}

static u16 p2_leer(Neogeo *g, u32 a, u16 mascara) { (void)a; (void)mascara; return (u16)((u16)(~g->p2 & 0xFFu) << 8 | 0xFF); }

/* 0x380000: los start y los select, la tarjeta (no hay) y que la placa es MVS */
static u16 sistema_leer(Neogeo *g, u32 a, u16 mascara)
{
    (void)a; (void)mascara;
    return (u16)(0xFFFFu & ~((unsigned)(g->start & 0x0Fu) << 8));
}

/* 0x380001-0x3800FF: de aquí solo cambia algo el reloj; lo demás son el selector de mandos, los LED y los contadores de monedas */
static void control_escribir(Neogeo *g, u32 a, u16 dato, u16 mascara)
{
    if (!(mascara & BUS_IMPAR)) return;
    neogeo_al_dia(g);
    if ((((a & 0xFFu) >> 1) & 0x78u) == 0x28u) neogeo_reloj_escribir(g, ACCESO(g), dato & 1, dato >> 1 & 1, dato >> 2 & 1);
}

/* 0x3A0001-0x3A001F: cada dirección pone o quita una señal (A1 a A3 dicen cuál y A4, el valor) */
static void latch_escribir(Neogeo *g, u32 a, u16 dato, u16 mascara)
{
    (void)dato;
    if (!(mascara & BUS_IMPAR)) return;
    const unsigned d = (a & 0x1Fu) >> 1, q = d & 7u;
    const u64 t = ACCESO(g);
    if (q == NG_LATCH_SOMBRA || q == NG_LATCH_CARTUCHO || q == NG_LATCH_PALETA) neogeo_video_hasta(g, t);
    g->latch = (u8)(d & 8u ? g->latch | 1u << q : g->latch & ~(1u << q));
}

static u16 video_leer(Neogeo *g, u32 a, u16 mascara)
{
    if (mascara == BUS_IMPAR) return abierto(g) & 0x00FF;       /* el byte impar solo no está decodificado */
    neogeo_al_dia(g);
    const u64 t = ACCESO(g);
    switch (a >> 1 & 3u) {
    case 2:  return g->vram_modulo;
    case 3:  return neogeo_video_contador(g, t);
    default: return neogeo_vram_leer(g, t);
    }
}

static void video_escribir(Neogeo *g, u32 a, u16 dato, u16 mascara)
{
    if (mascara == BUS_IMPAR) return;
    if (mascara == BUS_PAR) dato = (u16)((dato & 0xFF00) | dato >> 8);
    neogeo_al_dia(g);
    const u64 t = ACCESO(g);
    switch (a >> 1 & 7u) {
    case 0: neogeo_vram_direccion(g, t, dato); break;
    case 1: neogeo_vram_escribir(g, t, dato); break;
    case 2: g->vram_modulo = dato; break;
    case 3:
        neogeo_video_hasta(g, t);
        g->anim_vel = (u8)(dato >> 8);
        g->anim_apagada = (u8)(dato >> 3 & 1);
        g->irq2_ctrl = (u8)(dato & 0xF0);
        break;
    case 4: neogeo_contador_alto(g, dato); break;
    case 5: neogeo_contador_bajo(g, t, dato); break;
    case 6: neogeo_irq_reconocer(g, t, dato); break;
    default: break;             /* detiene el temporizador: MAME no hace nada */
    }
}

#define BIOS_FIN (NG_BIOS_BASE + NG_BIOS_TAM)

static const BusRango RANGOS[] = {
    BUS_ROM(0x000000, 0x00007F, rom,       vector_leer,  NULL),
    BUS_ROM(0x000080, 0x0FFFFF, rom[0x80], NULL,         NULL),
    BUS_RAM(0x100000, 0x10FFFF, ram,       NULL,         NULL),
    BUS_ES (0x110000, 0x1FFFFF,            ram_leer,     ram_escribir),
    BUS_ROM(0x200000, 0x2FFFFF, rom,       NULL,         NULL),
    BUS_ES (0x300000, 0x31FFFF,            p1_leer,      perro_escribir),
    BUS_ES (0x320000, 0x33FFFF,            monedas_leer, sonido_escribir),
    BUS_ES (0x340000, 0x35FFFF,            p2_leer,      NULL),
    BUS_ES (0x360000, 0x37FFFF,            abierto_leer, NULL),
    BUS_ES (0x380000, 0x39FFFF,            sistema_leer, control_escribir),
    BUS_ES (0x3A0000, 0x3BFFFF,            abierto_leer, latch_escribir),
    BUS_ES (0x3C0000, 0x3DFFFF,            video_leer,   video_escribir),
    BUS_ES (0x3E0000, 0x3FFFFF,            abierto_leer, NULL),
    BUS_ES (0x400000, 0x7FFFFF,            paleta_leer,  paleta_escribir),
    BUS_ES (0x800000, 0xBFFFFF,            tarjeta_leer, tarjeta_escribir),
    BUS_ROM(0xC00000, BIOS_FIN - 1, bios,  NULL,         NULL),
    BUS_ES (BIOS_FIN, 0xCFFFFF,            bios_leer,    NULL),
    BUS_ES (0xD00000, 0xDFFFFF,            sram_leer,    sram_escribir),
    BUS_ES (0xE00000, 0xFFFFFF,            abierto_leer, NULL),
};

/* Para el volcado, que anota lo que declara (neogeo_oraculo.c) */
static void al_leer(Neogeo *g, u32 a, u16 v, int bytes)
{
    if (oraculo_activo) oraculo_lectura(g, a, v, bytes);
}

static void al_escribir(Neogeo *g, u32 a, u16 dato, u16 mascara)
{
    if (oraculo_activo) oraculo_escritura(g, a & ~1u, dato, mascara);
}

const BusMapa m68k_mapa = {
    .rangos = RANGOS, .n = BUS_FILAS(RANGOS), .vacio = 0xFFFF, .al_leer = al_leer, .al_escribir = al_escribir,
};

/* La instrucción RESET no toca nada de la placa (como en MAME) */
void m68k_reset_line(Neogeo *g) { (void)g; }
