/*
 * El cuadro de la placa konami-tmnt2 con el código recompilado. Solo se enlaza con el código que genera kt2recomp: el intérprete
 * del núcleo (nucleos/m68k) no lo necesita.
 */
#include "kt2_recomp.h"
#include "kt2_sonido.h"

void kt2_cuadro_nativo(Kt2 *g)
{
    kt2_cuadro_inicio(g);
    m68k_run_hybrid(g, kt2_despues, m68k_nativo);
    kt2_audio_hasta(g, g->cyc);    /* igual que kt2_cuadro: el audio llega hasta el final del cuadro */
    g->cuadros++;
}
