/*
 * OKI MSM5205 (ver msm5205.h).
 */
#include "msm5205.h"

#include "../oki_adpcm/oki_adpcm.h"

void msm5205_iniciar(Msm5205 *m) { *m = (Msm5205){ 0 }; }

void msm5205_tomar(Msm5205 *m)
{
    if (m->callado) {
        m->senal = 0;
        m->paso = 0;
    } else m->senal = oki_adpcm(m->senal, &m->paso, m->dato);
}
