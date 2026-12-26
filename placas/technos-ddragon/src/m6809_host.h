/* Lo que el núcleo del 6809 (nucleos/m6809) toma de la placa: el tipo de su estructura y su cabecera. La principal es un HD6309E, que no divide
 * el reloj que le entra. Un juego cuyo sonido lleva también un 6809 compila el núcleo otra vez, con lo suyo en lugar de esto */
#ifndef DD_M6809_HOST_H
#define DD_M6809_HOST_H

#define M6809_HOST        Dd
#define M6809_HOST_HEADER "dd.h"

#define M6809_ES_6309
#define M6809_RELOJ_ENTRE 1u

#endif
