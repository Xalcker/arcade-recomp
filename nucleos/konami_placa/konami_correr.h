/*
 * La CPU Konami como CPU principal de una placa: el bucle que la corre, igual con el intérprete que con el código recompilado. El bucle es el
 * de toda la familia del 6809 (nucleos/familia6809/familia6809_correr.h): konami_atender, konami_paso y konami_correr.
 *
 * El konami_host.h de la placa define KONAMI_HOST (su estructura) y KONAMI_HOST_HEADER (su cabecera). De la estructura usa cpu (Konami),
 * cyc y trace: NULL, o una casilla por byte de rom. La placa pone también konami_en_rom, y el chasis, konami_int_ack.
 */
#ifndef KONAMI_CORRER_H
#define KONAMI_CORRER_H

#include "konami.h"
#include KONAMI_HOST_HEADER

#include "metrica.h"

#define KON_SIN_ROM 0xFFFFFFFFu

/* ¿Hay algo que atender antes de la siguiente instrucción? Es la misma regla que konami_entrar */
static inline int konami_por_atender(const Konami *k)
{
    return !k->bloque && ((k->nmi && k->lds) || (k->firq && !(k->cc & KON_F)) || (k->irq && !(k->cc & KON_I)));
}

#define F6809_C(n) konami_##n
#define F6809_C_HOST struct KONAMI_HOST
#define F6809_C_SIN_ROM KON_SIN_ROM
#define F6809_C_NMI KON_LA_NMI
#define F6809_C_EMPIEZA(k) (!(k)->bloque)
#define F6809_C_PARADA(k) 0
#define F6809_C_TRAS(k) ((void)0)
#include "../familia6809/familia6809_correr.h"

#endif
