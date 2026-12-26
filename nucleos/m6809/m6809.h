/*
 * El Motorola MC6809 y, en modo emulación, el Hitachi HD6309, que entonces es un 6809 con los mismos ciclos. Los llevan muchas placas de los
 * ochenta (Double Dragon, los dos).
 *
 * La placa pone un m6809_host.h con el nombre de su estructura (M6809_HOST) y el de su cabecera (M6809_HOST_HEADER), y tres funciones: el
 * bus y las lecturas sin efectos. De su estructura se usa cpu (M6809), cyc y trace. Si la CPU es un HD6309, define además M6809_ES_6309.
 *
 * cyc avanza dentro de la instrucción: al leer o escribir un dato, cyc es el ciclo en que se hace ese acceso, el mismo de MAME.
 *
 * Una placa con dos CPU de estas compila m6809.c otra vez para la segunda, con otra estructura y otros nombres (ver PROCEDENCIA.md).
 */
#ifndef M6809_H
#define M6809_H

#include <stddef.h>
#include <stdint.h>

#include "m6809_host.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Las banderas de cc */
enum { M9_C = 0x01, M9_V = 0x02, M9_Z = 0x04, M9_N = 0x08, M9_I = 0x10, M9_H = 0x20, M9_F = 0x40, M9_E = 0x80 };

typedef struct {
    uint8_t  a, b, dp, cc;
    uint16_t x, y, u, s, pc;
    uint8_t  irq, firq;         /* el nivel de esas líneas */
    uint8_t  nmi_linea;         /* el de la NMI, que se atiende por flanco: cuando sube... */
    uint8_t  nmi;               /* ...queda una por atender */
    uint8_t  lds;               /* 1: ya se puso S, y desde ahí oye la NMI */
    uint8_t  espera;            /* M9_EN_SYNC o M9_EN_CWAI: parada hasta que llegue una interrupción */
    uint8_t  cambio;            /* lo pone la placa si esta instrucción cambió de banco: el código recompilado vuelve al despachador */
    uint8_t  ilegal;            /* 1: pasó por un código que esta CPU no tiene, o que solo hace un HD6309 */
    uint16_t ilegal_pc;         /* y dónde estaba el primero */
    uint8_t  juntos;            /* cuántos ciclos seguidos gastó de golpe la última vez (JUNTOS, en m6809_ops.h)... */
    uint64_t juntos_hasta;      /* ...y lo que valía cyc al terminar */
} M6809;

enum { M9_EN_SYNC = 1, M9_EN_CWAI = 2 };

/* Para repartir el tiempo entre varias CPU como MAME (placas/comun/src/reparto.h). La CPU corre hasta el primer acceso que no cabe en su tramo:
 * si el tramo es de `ciclos` ciclos contados desde el encendido, dice en cuál se para de verdad. Es ese mismo, salvo que caiga en medio de unos
 * que gasta de golpe: entonces los termina */
static inline uint64_t m6809_se_para_en(const M6809 *k, uint64_t ciclos)
{
    const uint64_t cyc = ciclos + 1u, juntos = k->juntos & 15u, antes = k->juntos >> 4;
    if (cyc >= k->juntos_hasta || cyc + juntos + antes <= k->juntos_hasta) return ciclos;
    if (cyc + juntos > k->juntos_hasta) return k->juntos_hasta - 1u;
    return cyc + juntos == k->juntos_hasta ? ciclos : k->juntos_hasta - juntos - 1u;
}

struct M6809_HOST;

/* --- Lo que define la placa --- */

uint8_t m6809_leer(struct M6809_HOST *g, uint16_t a);
void    m6809_escribir(struct M6809_HOST *g, uint16_t a, uint8_t v);
/* El byte de código o de vector que hay en esa dirección, sin tocar nada */
uint8_t m6809_ver(const struct M6809_HOST *g, uint16_t a);

/* --- La tabla de instrucciones y el decodificador (m6809.c) --- */

/* Los modos */
enum {
    M9_ILEGAL,
    M9_INH,         /* sin operando */
    M9_IMM8, M9_IMM16,
    M9_PB,          /* un byte con registros: PSHS, PULS, EXG, TFR... */
    M9_REL8, M9_REL16,
    M9_IDX, M9_DIR, M9_EXT      /* los que calculan una dirección; el último, el que la trae */
};

/* A dónde sigue */
enum {
    M9_SIGUE,       /* a la de después */
    M9_RAMA,        /* a la de después o a su destino */
    M9_SALTO, M9_LLAMADA, M9_RETORNO,
    M9_PILA,        /* a la de después, salvo que su byte de registros nombre al PC */
    M9_ESPERA       /* se para: a la de después o a un manejador */
};

/* Las formas de la dirección efectiva */
enum {
    M9_INVALIDO, M9_EXTENDIDO, M9_DIRECTO, M9_POSINC1, M9_POSINC2, M9_PREDEC1, M9_PREDEC2, M9_DESP5, M9_DESP8, M9_DESP16, M9_CERO,
    M9_CON_A, M9_CON_B, M9_CON_D,
    M9_CORCHETES    /* [dirección]: el extendido indirecto */
};

/* Los registros con los que indexa */
enum { M9_NINGUNO, M9_X, M9_Y, M9_U, M9_S, M9_PC };

typedef struct {
    const char *nombre;
    uint8_t modo, sigue;
    const char *codigo;         /* qué hace, en C: con las macros de m6809_ops.h. Lo usa el recompilador */
} M6809Op;

/* Las de una página, tras el prefijo 10 (desde 0x100) y tras el prefijo 11 (desde 0x200) */
extern const M6809Op m6809_op[0x300];

typedef struct {
    uint16_t pc;                /* dónde empieza */
    uint16_t op;                /* su lugar en m6809_op */
    uint8_t  modo, largo;       /* el largo, con el prefijo */
    uint8_t  pb;                /* el byte de registros o el del modo indexado */
    uint8_t  forma, reg, indirecto;     /* de la dirección efectiva */
    uint16_t dato;              /* el inmediato, el desplazamiento o la dirección */
    uint16_t base_pc;           /* con el PC de índice, desde dónde cuenta */
    uint16_t destino;           /* de un salto relativo */
} M6809Ins;

/* Lo más que ocupa una instrucción */
#define M9_LARGO 5

/* Decodifica la de `b`, que está en `pc`. Devuelve su largo; una ilegal mide 1, o 2 con su prefijo */
int m6809_decodificar(const uint8_t b[M9_LARGO], uint16_t pc, M6809Ins *in);

/* ¿Puede cambiar el PC una PULS, PULU, EXG o TFR con ese byte? */
int m6809_toca_pc(uint16_t op, uint8_t pb);

void m6809_desensamblar(const M6809Ins *in, char *dst, size_t n);

/* --- La CPU --- */

/* El reset: el PC sale de FFFE, y las interrupciones quedan cerradas. Los ciclos que tarda los cuenta quien la llama (M9_ARRANQUE) */
void m6809_reiniciar(struct M6809_HOST *g);
/* Con el reset en el ciclo 0, el valor de cyc con el que empieza la primera instrucción */
#define M9_ARRANQUE 5u

/* El nivel de la línea de la NMI. Las otras dos se ponen en su campo */
void m6809_linea_nmi(M6809 *k, int nivel);

/* Una instrucción con el intérprete, sin mirar las interrupciones. 0 si es ilegal (se la salta) */
int m6809_interpretar(struct M6809_HOST *g);

/* Entra en la NMI, la FIRQ o la IRQ si toca, también desde SYNC y CWAI. Devuelve cuál (M9_LA_IRQ...), o 0 */
enum { M9_LA_IRQ = 1, M9_LA_FIRQ = 2, M9_LA_NMI = 3 };
int m6809_entrar(struct M6809_HOST *g);

/* ¿Hay algo que atender antes de la siguiente instrucción? Es la misma regla que m6809_entrar */
static inline int m6809_por_atender(const M6809 *k)
{
    return k->nmi || (k->firq && !(k->cc & M9_F)) || (k->irq && !(k->cc & M9_I)) || (k->espera == M9_EN_SYNC && (k->firq || k->irq));
}

#ifdef __cplusplus
}
#endif

#endif
