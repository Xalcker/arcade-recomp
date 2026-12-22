/*
 * Konami 053248 ("KONAMI-2") — descripción del juego de instrucciones.
 *
 * Este módulo lo comparten el recompilador estático (tools/recomp) y el
 * runtime (intérprete de referencia / descubrimiento). Contiene:
 *   - la tabla de 256 opcodes (nombre, modo de direccionamiento, flujo),
 *   - el decodificador de instrucciones y del postbyte indexado,
 *   - la plantilla de semántica en C de cada opcode (la usa solo el
 *     generador de código, que produce tanto el intérprete como los
 *     bloques recompilados a partir de la misma fuente).
 *
 * Basado en la documentación del comportamiento de MAME (BSD-3-Clause).
 */
#ifndef KONAMI_ISA_H
#define KONAMI_ISA_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Modos de direccionamiento */
enum {
    KM_ILL = 0, /* opcode ilegal */
    KM_INH,     /* inherente */
    KM_IMM8,    /* inmediato de 8 bits */
    KM_IMM16,   /* inmediato de 16 bits */
    KM_IDX,     /* indexado (postbyte + bytes extra) */
    KM_PB,      /* postbyte de registros (PSH/PUL/EXG/TFR) */
    KM_CNT,     /* cuenta inmediata de desplazamiento */
    KM_REL8,    /* relativo de 8 bits */
    KM_REL16    /* relativo de 16 bits */
};

/* Registro base del modo indexado */
enum { KR_NONE = 0, KR_X, KR_Y, KR_U, KR_S, KR_PC };

/* Tipo de modo indexado */
enum {
    KI_INVALID = 0,
    KI_POSTINC1, KI_POSTINC2, KI_PREDEC1, KI_PREDEC2,
    KI_OFF8, KI_OFF16, KI_ZERO,
    KI_ACCA, KI_ACCB, KI_ACCD,
    KI_EXT, KI_DIRECT
};

/* Clase de flujo de control */
enum {
    KF_NONE = 0,  /* sigue a la siguiente instrucción */
    KF_BRANCH,    /* salto condicional a destino estático */
    KF_JUMP,      /* salto incondicional (estático si el EA es constante) */
    KF_CALL,      /* llamada (BSR/LBSR/JSR) */
    KF_RET,       /* RTS / RTI: destino dinámico */
    KF_PUL,       /* PULS/PULU/EXG/TFR: dinámico solo si toca PC */
    KF_SETLN,     /* cambio de banco: termina el bloque */
    KF_LOOP,      /* DBJNZ / DXJNZ (condicional) */
    KF_ILLEGAL
};

typedef struct KOpInfo {
    const char *name;
    uint8_t mode;
    uint8_t flow;
    const char *sem;  /* plantilla de semántica en C */
    const char *cond; /* condición para saltos (NULL si no aplica) */
} KOpInfo;

extern const KOpInfo k_opinfo[256];

typedef struct KInsn {
    uint16_t pc;     /* dirección de la instrucción */
    uint8_t op;
    uint8_t mode;
    uint8_t len;     /* longitud total en bytes */
    uint8_t post;    /* postbyte (IDX/PB) o cuenta (CNT) */
    uint8_t ikind;   /* KI_* */
    uint8_t ireg;    /* KR_* */
    uint8_t ind;     /* 1 = indirecto */
    uint16_t imm;    /* inmediato / desplazamiento / dirección extendida */
    uint16_t target; /* destino de saltos relativos */
} KInsn;

/* Decodifica una instrucción. 'b' apunta a al menos 6 bytes desde 'pc'.
 * Devuelve la longitud (>=1). */
int k_decode(const uint8_t *b, uint16_t pc, KInsn *in);

/* Decodifica solo el postbyte indexado. Devuelve el número de bytes extra. */
int k_idx_info(uint8_t p, uint8_t *kind, uint8_t *reg, uint8_t *ind);

/* Ciclos de CPU (modelo aproximado de MAME) de una instrucción. */
int k_cycles(const KInsn *in);

/* Texto de desensamblado (para trazas y comentarios del código generado). */
void k_disasm(const KInsn *in, char *out, int outlen);

#ifdef __cplusplus
}
#endif

#endif
