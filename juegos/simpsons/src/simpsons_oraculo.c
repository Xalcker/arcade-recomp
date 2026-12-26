/*
 * El volcado del oráculo en The Simpsons. Ver simpsons_oraculo.h y docs/ORACULO.md.
 */
#include "konami.h"
#include "simpsons_oraculo.h"

static u8 zram[sizeof ((Simpsons *)0)->zram];

static const OraculoObserva OBSERVA[] = {
    { 'W', "main",  0x1FC0, 0x1FC2, 0 },        /* las monedas, la EEPROM y la ventana de vídeo */
    { 'W', "main",  0x1FC6, 0x1FC7, 0 },        /* el código y el parámetro del sonido, en el K053260 */
    { 'R', "main",  0x1FC4, 0x1FC4, 0 },        /* pide la IRQ del Z80 */
    { 'R', "main",  0x1F80, 0x1F93, 64 },       /* las primeras lecturas de los puertos: el estado inicial */
    { 'R', "main",  0x1FCA, 0x1FCA, 64 },       /* y del perro guardián */
    { 'W', "audio", 0xF800, 0xF801, 0 },
    { 'W', "audio", 0xFA00, 0xFA00, 0 },
    { 'W', "audio", 0xFC00, 0xFC2F, 0 },
};

int simpsons_oraculo_abrir(Simpsons *g, const char *ruta, const char *set, u64 maximo)
{
    OraculoForma f = {
        .juego = "simpsons", .set = set, .de_16_bits = 1, .nivel = KON_LA_IRQ,
        .vector = (u32)konami_ver(g, 0xFFF8) << 8 | konami_ver(g, 0xFFF9),
        .entrada = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha",
        .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
    };
    oraculo_region(&f, "ram", "main", SI_RAM_BASE, SI_RAM_TAM, g->ram, 1);
    oraculo_region(&f, "zram", "audio", 0xF000, sizeof zram, zram, 1);
    oraculo_region(&f, "ram_sin_pila", "main", SI_RAM_BASE, SI_PILA_DESDE - SI_RAM_BASE, g->ram, 0);
    return oraculo_abrir(ruta, &f, g, maximo);
}

void simpsons_oraculo_despues(Simpsons *g)
{
    if (!oraculo_toca(g) || !oraculo_cabe()) return;
    ks_foto(g, g->cyc * SI_CICLO - 1u, zram);
    oraculo_muestra();
}
