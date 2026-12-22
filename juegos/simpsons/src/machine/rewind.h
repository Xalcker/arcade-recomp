/*
 * Rebobinado: guarda instantáneas comprimidas de la máquina cada pocos cuadros
 * y permite retroceder por ellas.
 *
 * Diseño:
 *  - Cada REWIND_INTERVAL cuadros se toma un estado completo (savestate).
 *  - Solo se conserva completo el más reciente; cada instantánea anterior se
 *    guarda como diferencia (XOR byte a byte con ceros comprimidos por tramos)
 *    que, aplicada al estado más nuevo, da el anterior. Así el anillo puede
 *    descartar lo más viejo sin necesitar cuadros clave.
 *  - El cuadro de video (258 KB) NO se guarda: se regenera. Para ello cada
 *    diferencia guarda también las entradas de los cuadros que separan las dos
 *    instantáneas, y al retroceder se carga la instantánea previa y se vuelve a
 *    correr ese tramo. La máquina es determinista, así que el resultado es
 *    idéntico bit a bit al estado original (imagen y audio incluidos).
 *  - Sin código de plataforma: solo usa la máquina y savestate.
 */
#ifndef REWIND_H
#define REWIND_H

#include <stddef.h>
#include <stdint.h>
#include "simpsons.h"

/* Cuadros entre instantáneas (y cuadros que se reconstruyen en cada paso atrás). */
#define REWIND_INTERVAL 2

/* Presupuesto de memoria del anillo de diferencias (sin contar ~1 MB fijo). */
#define REWIND_DEFAULT_BUDGET ((size_t)32 << 20)

typedef struct Rewind Rewind;

/* budget: bytes del anillo de diferencias. NULL si no hay memoria. */
Rewind *rewind_create(size_t budget);
void rewind_destroy(Rewind *r);
/* Olvida todo el historial (partida nueva, reinicio, estado cargado). */
void rewind_clear(Rewind *r);

/* Llamar después de cada machine_run_frame (con m->in = entradas de ese cuadro).
 * No hacer nada mientras se rebobina. */
void rewind_record(Rewind *r, const Machine *m);

/* Retrocede una instantánea y deja en m el estado resultante (cuadro incluido).
 * Devuelve 1 si retrocedió, 0 si ya no hay historial. */
int rewind_step(Rewind *r, Machine *m);
/* Termina el rebobinado: la partida sigue desde el estado actual de m. */
void rewind_resume(Rewind *r, const Machine *m);
int rewind_active(const Rewind *r);

/* Estadísticas */
int rewind_count(const Rewind *r);          /* instantáneas retrocedibles */
double rewind_seconds(const Rewind *r);     /* segundos de juego cubiertos */
size_t rewind_ring_used(const Rewind *r);   /* bytes ocupados en el anillo */
size_t rewind_memory(const Rewind *r);      /* memoria total reservada */

#endif
