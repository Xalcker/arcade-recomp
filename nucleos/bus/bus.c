/*
 * El bus del 68000 desde la tabla de la placa (bus.h). Se compila con el tipo de cada placa, como nucleos/m68k. Cada acceso
 * cuesta 4 ciclos. De la estructura de la placa usa cyc, unmapped y ult_sin_dispositivo.
 *
 * La ROM y la RAM van por páginas de 256 bytes: con una cuenta se llega al byte. Lo demás (E/S, zonas que no llenan una página,
 * memoria con una función de por medio) busca su fila en la tabla. Las páginas son pequeñas para que en ella solo queden los
 * vectores de una placa que mira su lectura: con 4 KB arrastraban el código que Snow Bros y X-Men tienen después.
 */
#include "bus.h"
#include M68K_HOST_HEADER

#define PAG_BITS  8
#define PAG_BYTES (1u << PAG_BITS)
#define PAGS      (0x1000000u >> PAG_BITS)

/* Por página, lo que hay que sumar a la dirección para tener el desplazamiento del byte en la estructura de la placa; 0, por
 * la tabla. Salen del mapa, que es constante, así que valen para cualquier placa del programa y no van en su estado. Empiezan
 * en 0: el primer acceso va por la tabla y las arma */
static int32_t pag_leer[PAGS], pag_escribir[PAGS];
static int armadas;

static void armar(void)
{
    for (int i = 0; i < m68k_mapa.n; i++) {
        const BusRango *r = &m68k_mapa.rangos[i];
        if (r->tipo != BUS_TIPO_ROM && r->tipo != BUS_TIPO_RAM) continue;
        for (uint32_t p = (r->ini + PAG_BYTES - 1) >> PAG_BITS; (p + 1) << PAG_BITS <= r->fin + 1; p++) {
            if (!r->leer) pag_leer[p] = (int32_t)r->mem - (int32_t)r->ini;
            if (!r->escribir && r->tipo == BUS_TIPO_RAM) pag_escribir[p] = (int32_t)r->mem - (int32_t)r->ini;
        }
    }
    armadas = 1;
}

static inline uint8_t *byte_de(struct M68K_HOST *g, int32_t pag, uint32_t a) { return (uint8_t *)g + (pag + (int32_t)a); }

static inline uint16_t be16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }

static const BusRango *fila(uint32_t a)
{
    if (!armadas) armar();
    return bus_rango(&m68k_mapa, a);
}

/* La memoria de la fila en `a`, o NULL si no tiene (o si su puntero está sin poner) */
static uint8_t *memoria(struct M68K_HOST *g, const BusRango *r, uint32_t a)
{
    uint8_t *m = (uint8_t *)g + r->mem;
    if (r->tipo == BUS_TIPO_ES) return NULL;
    if (r->tipo == BUS_TIPO_RAM_PTR) {
        m = *(uint8_t **)(void *)m;
        if (!m) return NULL;
        m += r->desp;
    }
    return m + (a - r->ini);
}

void bus_sin_dispositivo(struct M68K_HOST *g, uint32_t a)
{
    g->unmapped++;
    g->ult_sin_dispositivo = a;
}

/* La palabra de `a` por la tabla; `r`, su fila */
static uint16_t leer_tabla(struct M68K_HOST *g, const BusRango *r, uint32_t a, uint16_t mascara)
{
    if (r && r->leer) return r->leer(g, a, mascara);
    const uint8_t *p = r ? memoria(g, r, a & ~1u) : NULL;
    if (p) return be16(p);
    bus_sin_dispositivo(g, a);
    return m68k_mapa.vacio;
}

static void escribir_tabla(struct M68K_HOST *g, uint32_t a, uint16_t dato, uint16_t mascara)
{
    const BusRango *r = fila(a);
    uint8_t *p = r ? memoria(g, r, a & ~1u) : NULL;
    if (!p && !(r && r->escribir)) {
        bus_sin_dispositivo(g, a);
        return;
    }
    if (p && r->tipo != BUS_TIPO_ROM) {
        if (mascara & BUS_PAR) p[0] = (uint8_t)(dato >> 8);
        if (mascara & BUS_IMPAR) p[1] = (uint8_t)dato;
    }
    if (!p && m68k_mapa.al_escribir) m68k_mapa.al_escribir(g, a, dato, mascara);
    if (r->escribir) r->escribir(g, a, dato, mascara);
}

static int se_anota(const BusRango *r) { return m68k_mapa.al_leer && r && r->tipo == BUS_TIPO_ES && r->leer; }

uint16_t m68k_fetch(struct M68K_HOST *g, uint32_t a)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    const int32_t pag = pag_leer[a >> PAG_BITS];
    if (pag) return be16(byte_de(g, pag, a & ~1u));
    return leer_tabla(g, fila(a), a, BUS_PALABRA);
}

uint16_t m68k_rd16(struct M68K_HOST *g, uint32_t a)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    const int32_t pag = pag_leer[a >> PAG_BITS];
    if (pag) return be16(byte_de(g, pag, a & ~1u));
    const BusRango *r = fila(a);
    const uint16_t v = leer_tabla(g, r, a, BUS_PALABRA);
    if (se_anota(r)) m68k_mapa.al_leer(g, a, v, 2);
    return v;
}

uint8_t m68k_rd8(struct M68K_HOST *g, uint32_t a)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    const int32_t pag = pag_leer[a >> PAG_BITS];
    if (pag) return *byte_de(g, pag, a);
    const BusRango *r = fila(a);
    const uint16_t palabra = leer_tabla(g, r, a, a & 1 ? BUS_IMPAR : BUS_PAR);
    const uint8_t v = (uint8_t)(a & 1 ? palabra : palabra >> 8);
    if (se_anota(r)) m68k_mapa.al_leer(g, a, v, 1);
    return v;
}

void m68k_wr16(struct M68K_HOST *g, uint32_t a, uint16_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    const int32_t pag = pag_escribir[a >> PAG_BITS];
    if (!pag) { escribir_tabla(g, a, v, BUS_PALABRA); return; }
    uint8_t *p = byte_de(g, pag, a & ~1u);
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

void m68k_wr8(struct M68K_HOST *g, uint32_t a, uint8_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    const int32_t pag = pag_escribir[a >> PAG_BITS];
    if (pag) *byte_de(g, pag, a) = v;
    else escribir_tabla(g, a, (uint16_t)(a & 1 ? v : v << 8), a & 1 ? BUS_IMPAR : BUS_PAR);
}

/* Solo mira la memoria: ni ciclos, ni cuentas, ni las funciones de las filas. El PC puede traer la mitad alta de un salto */
uint16_t m68k_peek16(struct M68K_HOST *g, uint32_t a)
{
    a &= 0xFFFFFEu;
    const int32_t pag = pag_leer[a >> PAG_BITS];
    if (pag) return be16(byte_de(g, pag, a));
    const BusRango *r = fila(a);
    const uint8_t *p = r ? memoria(g, r, a) : NULL;
    return p ? be16(p) : m68k_mapa.vacio;
}

const char *bus_error(const BusMapa *m)
{
    for (int i = 0; i < m->n; i++) {
        const BusRango *r = &m->rangos[i];
        if (r->ini > r->fin || r->fin > 0xFFFFFFu) return "una fila acaba antes de empezar o pasa de 24 bits";
        if ((r->ini & 1) || !(r->fin & 1)) return "una fila no empieza en una dirección par y acaba en una impar";
        if (i && r->ini <= m->rangos[i - 1].fin) return "las filas no están en orden o se solapan";
        if ((r->tipo == BUS_TIPO_ROM || r->tipo == BUS_TIPO_RAM) && r->mem + (r->fin - r->ini) >= sizeof *(struct M68K_HOST *)0)
            return "la memoria de una fila se sale de la estructura de la placa";
        if (r->tipo == BUS_TIPO_ES && !r->leer && !r->escribir) return "una fila de E/S no tiene ninguna función";
    }
    return NULL;
}
