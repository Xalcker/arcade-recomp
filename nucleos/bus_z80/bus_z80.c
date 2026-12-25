/*
 * El bus del Z80 desde las tablas de la placa (bus_z80.h). Se compila con el tipo de cada placa, como nucleos/z80. De la estructura
 * de la placa usa unmapped y ult_sin_dispositivo. Los ciclos no se cuentan aquí: los da cada instrucción (nucleos/z80).
 *
 * La ROM y la RAM van por páginas de 256 bytes: con una cuenta se llega al byte. Lo demás busca su fila en la tabla.
 */
#include "bus_z80.h"
#include Z80_HOST_HEADER

#define PAG_BITS  8
#define PAG_BYTES (1u << PAG_BITS)
#define PAGS      (0x10000u >> PAG_BITS)

/* Por página, 1 + el desplazamiento de su primer byte en la estructura de la placa; 0, por la tabla. Salen del mapa, que es
 * constante, así que valen para cualquier placa del programa y no van en su estado. Empiezan en 0: el primer acceso va por la tabla
 * y las arma */
static uint32_t pag_leer[PAGS], pag_escribir[PAGS];
static int armadas;

static void armar(void)
{
    for (unsigned p = 0; p < PAGS; p++) {
        const uint16_t a = (uint16_t)(p << PAG_BITS);
        uint16_t b;
        const BusZ80Rango *r = bus_z80_rango(&z80_mapa, a, &b);
        /* Una página entera de memoria seguida: la fila la cubre toda y su espejo no toca los bits de dentro */
        if (!r || r->tipo == BUS_Z80_TIPO_ES || (r->espejo & (PAG_BYTES - 1u)) || (z80_mapa.mascara & (PAG_BYTES - 1u)) != PAG_BYTES - 1u ||
            b + (PAG_BYTES - 1u) > r->fin) continue;
        pag_leer[p] = 1u + r->mem + (uint32_t)(b - r->ini);
        if (r->tipo == BUS_Z80_TIPO_RAM && !r->escribir) pag_escribir[p] = pag_leer[p];
    }
    armadas = 1;
}

void bus_z80_sin_dispositivo(struct Z80_HOST *g, uint16_t a)
{
    g->unmapped++;
    g->ult_sin_dispositivo = a;
}

void bus_z80_nada(struct Z80_HOST *g, uint16_t a, uint8_t dato)
{
    (void)g;
    (void)a;
    (void)dato;
}

static uint8_t leer(struct Z80_HOST *g, const BusZ80Mapa *m, uint16_t a)
{
    uint16_t b;
    const BusZ80Rango *r = bus_z80_rango(m, a, &b);
    if (r && r->tipo != BUS_Z80_TIPO_ES) return ((const uint8_t *)g + r->mem)[b - r->ini];
    if (r && r->leer) {
        const uint8_t v = r->leer(g, b);
        if (m->al_leer) m->al_leer(g, (uint16_t)(a & m->mascara), v);
        return v;
    }
    bus_z80_sin_dispositivo(g, a);
    return m->vacio;
}

static void escribir(struct Z80_HOST *g, const BusZ80Mapa *m, uint16_t a, uint8_t v)
{
    uint16_t b;
    const BusZ80Rango *r = bus_z80_rango(m, a, &b);
    if (!r || (r->tipo != BUS_Z80_TIPO_RAM && !r->escribir)) {
        bus_z80_sin_dispositivo(g, a);
        return;
    }
    if (r->tipo == BUS_Z80_TIPO_RAM) ((uint8_t *)g + r->mem)[b - r->ini] = v;
    if (!r->escribir) return;
    if (r->tipo == BUS_Z80_TIPO_ES && m->al_escribir) m->al_escribir(g, (uint16_t)(a & m->mascara), v);
    r->escribir(g, b, v);
}

uint8_t z80_read(struct Z80_HOST *g, uint16_t a)
{
    const uint32_t pag = pag_leer[a >> PAG_BITS];
    if (pag) return ((const uint8_t *)g + (pag - 1u))[a & (PAG_BYTES - 1u)];
    if (!armadas) armar();
    return leer(g, &z80_mapa, a);
}

void z80_write(struct Z80_HOST *g, uint16_t a, uint8_t v)
{
    const uint32_t pag = pag_escribir[a >> PAG_BITS];
    if (pag) {
        ((uint8_t *)g + (pag - 1u))[a & (PAG_BYTES - 1u)] = v;
        return;
    }
    if (!armadas) armar();
    escribir(g, &z80_mapa, a, v);
}

uint8_t z80_in(struct Z80_HOST *g, uint16_t puerto) { return leer(g, &z80_puertos, puerto); }
void z80_out(struct Z80_HOST *g, uint16_t puerto, uint8_t v) { escribir(g, &z80_puertos, puerto, v); }

uint8_t bus_z80_ver(const struct Z80_HOST *g, uint16_t a)
{
    uint16_t b;
    const BusZ80Rango *r = bus_z80_rango(&z80_mapa, a, &b);
    return r && r->tipo != BUS_Z80_TIPO_ES ? ((const uint8_t *)g + r->mem)[b - r->ini] : z80_mapa.vacio;
}

const char *bus_z80_error(const BusZ80Mapa *m)
{
    if (!m->mascara) return "el mapa no dice cuántos bits tiene la dirección (mascara)";
    for (int i = 0; i < m->n; i++) {
        const BusZ80Rango *r = &m->rangos[i];
        if (r->ini > r->fin) return "una fila acaba antes de empezar";
        if ((r->ini | r->fin | r->espejo) & ~m->mascara) return "una fila pasa de los bits de la dirección";
        if (i && r->ini <= m->rangos[i - 1].fin) return "las filas no están en orden";
        if (r->tipo != BUS_Z80_TIPO_ES && r->mem + (uint32_t)(r->fin - r->ini) >= sizeof(struct Z80_HOST))
            return "la memoria de una fila se sale de la estructura de la placa";
        if (r->tipo == BUS_Z80_TIPO_ES && !r->leer && !r->escribir) return "una fila de E/S no tiene ninguna función";
        for (uint32_t a = r->ini; a <= r->fin; a++)
            if (a & r->espejo) return "el espejo de una fila tiene bits que cambian dentro de ella";
    }
    for (uint32_t a = 0; a <= m->mascara; a++) {
        int filas = 0;
        for (int i = 0; i < m->n; i++) {
            const uint16_t b = (uint16_t)(a & ~m->rangos[i].espejo);
            filas += b >= m->rangos[i].ini && b <= m->rangos[i].fin;
        }
        if (filas > 1) return "una dirección cae en dos filas";
    }
    return NULL;
}
