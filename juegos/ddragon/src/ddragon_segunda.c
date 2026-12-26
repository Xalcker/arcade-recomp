/*
 * La segunda CPU de Double Dragon, un HD63701Y0 a 1,5 MHz con su programa dentro (0xC000-0xFFFF). Espera en un bucle a que la principal la avise con
 * su NMI; entonces mueve los sprites en la RAM común (0x8000-0x81FF) y, por el puerto 6, borra el aviso (bit 0 a cero) y le pide la IRQ a la
 * principal (bit 1, al subir).
 *
 * De los registros del chip solo usa los de los puertos 4 y 6: no toca ni los temporizadores ni el puerto serie. Lo que toque de más se cuenta
 * (ajenos) y no hace nada.
 */
#include "dd_placa.h"
#include "oraculo.h"

static Dd *la_placa(DdSub *s) { return (Dd *)((char *)s - offsetof(Dd, sub)); }

static void ajeno(DdSub *s, u16 a)
{
    s->ajenos++;
    s->ult_ajeno = a;
}

/* Lo que sale por el puerto 6. Las patas que no son de salida se quedan arriba */
static void sale_por_el_6(DdSub *s)
{
    Dd *g = la_placa(s);
    const u8 v = (u8)(s->p6_dato | ~s->p6_salidas);
    reparto_acceso(&g->rep, s->cyc);
    if (!(v & 1)) reparto_linea(&g->rep, DD_L_SEGUNDA_AVISO, 0);
    if (v & ~s->p6_antes & 2) reparto_linea(&g->rep, DD_L_IRQ, 1);
    s->p6_antes = v;
}

uint8_t hd6301_leer(DdSub *s, uint16_t a)
{
    const Dd *g = la_placa(s);
    if (a >= 0xC000u) return g->segunda_rom[a - 0xC000u];
    if (a >= 0x40u && a < 0x140u) return s->ram[a - 0x40u];
    if (a >= 0x8000u && a < 0x8200u) return g->comun[a - 0x8000u];
    if (a == 0x17u && s->p6_salidas == 0xFF) return s->p6_dato;
    ajeno(s, a);
    return 0;
}

void hd6301_escribir(DdSub *s, uint16_t a, uint8_t v)
{
    Dd *g = la_placa(s);
    if (a >= 0x40u && a < 0x140u) s->ram[a - 0x40u] = v;
    else if (a >= 0x8000u && a < 0x8200u) g->comun[a - 0x8000u] = v;
    else if (a == 0x17u) {
        if (oraculo_activo) oraculo_escritura_de(g, "sub", a, v);
        s->p6_dato = v;
        sale_por_el_6(s);
    } else if (a == 0x16u) {
        if (s->p6_salidas == v) return;
        s->p6_salidas = v;
        sale_por_el_6(s);
    } else if (a != 0x05u) ajeno(s, a);         /* 05: el puerto 4, todo de salida, y no hay nada conectado */
}

void dd_segunda_encender(Dd *g)
{
    g->sub.p6_antes = 0;
    dd_segunda_reiniciar(g);
}

/* El reset del chip deja el puerto de entrada. Lo escrito en él y la RAM se conservan */
void dd_segunda_reiniciar(Dd *g)
{
    g->sub.p6_salidas = 0;
    hd6301_reiniciar(&g->sub);
}

void dd_segunda_linea(Dd *g, int estado) { hd6301_linea_nmi(&g->sub.cpu, estado); }

/* Como en MAME: mira las interrupciones al empezar su tramo, y después corre instrucciones enteras, al menos una */
u32 dd_segunda_correr(Dd *g, u32 ciclos)
{
    DdSub *s = &g->sub;
    const u64 desde = s->cyc = g->rep.cpu[DD_SEGUNDA].ciclos;
    hd6301_atender(s);
    do hd6301_paso(s);
    while (s->cyc - desde < ciclos && !reparto_cortado(&g->rep));
    return (u32)(s->cyc - desde);
}
