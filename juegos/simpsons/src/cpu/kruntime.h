/* Despachador de la CPU principal: bloques recompilados + intérprete opcional. */
#ifndef KRUNTIME_H
#define KRUNTIME_H

#include "konami_cpu.h"

enum {
    KMODE_RECOMP = 0,   /* solo código recompilado */
    KMODE_DISCOVER,     /* recompilado; lo que falte se interpreta y se registra */
    KMODE_INTERP,       /* solo intérprete (referencia) */
    KMODE_VALIDATE      /* recompilado comparado instrucción a instrucción con el intérprete */
};

/* Versiones recompiladas en este binario (CMake recompila las que encuentra en SIMPSONS_ROM_DIR).
 * kruntime_select_set elige la que usará kruntime_init; devuelve 0 o -1
 * si esa versión no está recompilada. Sin elección previa, kruntime_init usa «simpsons» o la primera. */
int kruntime_set_count(void);
const char *kruntime_set_id(int i);
int kruntime_has_set(const char *id);
int kruntime_total_blocks(void); /* bloques de todas las versiones (los compartidos cuentan en cada una) */
int kruntime_select_set(const char *id);
const char *kruntime_current_set(void);

/* Inicializa las tablas de despacho de la versión elegida. Devuelve el número de bloques. */
int kruntime_init(int mode);
int kruntime_mode(void);
int kruntime_has_interp(void);

void kcpu_run(KCpu *c, int cycles);

/* Error fatal (bloque faltante en modo puro, divergencia en validación). */
const char *kruntime_error(void);

/* Cobertura descubierta durante la ejecución. */
int kruntime_new_entries(void);
int kruntime_save_coverage(const char *path);
/* Llamar tras cargar un estado: si la CPU quedó a mitad de un bloque, se
 * interpreta hasta el siguiente (solo si se compiló con intérprete). */
void kruntime_resync(void);

/* Estadísticas */
uint64_t kruntime_blocks_run(void);
uint64_t kruntime_interp_insns(void);
uint64_t kruntime_validated(void);

uint8_t k_current_bank(void);
void k_force_bank(uint8_t b); /* solo para la validación */

#endif
