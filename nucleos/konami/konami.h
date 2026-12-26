/*
 * La CPU Konami (052001, 052526 y 053248): la del 6809 con otros códigos de operación, un registro de seis líneas de banco y movimientos
 * de bloques. La llevan muchas placas de Konami de 1987 a 1991 (The Simpsons, Aliens, Vendetta...).
 *
 * La placa pone un konami_host.h con el nombre de su estructura (KONAMI_HOST) y el de su cabecera (KONAMI_HOST_HEADER), y cuatro
 * funciones: el bus, las lecturas sin efectos y las líneas de banco. De su estructura se usa cpu (Konami), cyc y trace.
 *
 * cyc avanza dentro de la instrucción: al leer o escribir un dato, cyc es el ciclo en que empieza ese acceso, el mismo de MAME.
 */
#ifndef KONAMI_H
#define KONAMI_H

#include <stddef.h>
#include <stdint.h>

#include "konami_host.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Las banderas de cc */
enum { KON_C = 0x01, KON_V = 0x02, KON_Z = 0x04, KON_N = 0x08, KON_I = 0x10, KON_H = 0x20, KON_F = 0x40, KON_E = 0x80 };

typedef struct {
    uint8_t  a, b, dp, cc;
    uint16_t x, y, u, s, pc;
    uint8_t  irq, firq;         /* el nivel de esas líneas */
    uint8_t  nmi;               /* 1: hay una NMI por atender */
    uint8_t  lds;               /* 1: ya se puso S, y desde ahí atiende la NMI */
    uint8_t  bloque;            /* 1: va a medias de un BMOVE, BSET o BSETW, y el PC sigue en él */
} Konami;

struct KONAMI_HOST;

/* --- Lo que define la placa --- */

uint8_t konami_leer(struct KONAMI_HOST *g, uint16_t a);
void    konami_escribir(struct KONAMI_HOST *g, uint16_t a, uint8_t v);
/* El byte de código o de vector que hay en esa dirección, sin tocar nada */
uint8_t konami_ver(const struct KONAMI_HOST *g, uint16_t a);
/* SETLN: las líneas de banco */
void    konami_lineas(struct KONAMI_HOST *g, uint8_t v);

/* --- La tabla de instrucciones y el decodificador (konami.c) --- */

/* Los modos */
enum {
    KON_ILEGAL,
    KON_INH,        /* sin operando */
    KON_IMM8, KON_IMM16,
    KON_PB,         /* un byte con registros: PSHS, PULS, EXG, TFR... */
    KON_CNT,        /* una cuenta de desplazamiento */
    KON_REL8, KON_REL16,
    KON_IDX         /* indexado: también la dirección extendida y la directa */
};

/* A dónde sigue */
enum {
    KON_SIGUE,      /* a la de después */
    KON_RAMA,       /* a la de después o a su destino */
    KON_SALTO, KON_LLAMADA, KON_RETORNO,
    KON_PILA,       /* a la de después, salvo que su byte de registros nombre al PC */
    KON_LINEAS,     /* a la de después, que puede haber cambiado de banco */
    KON_BLOQUE      /* a sí misma hasta que acaba, y a la de después */
};

/* Las formas del modo indexado */
enum {
    KON_INVALIDO, KON_EXT, KON_DIRECTO, KON_POSINC1, KON_POSINC2, KON_PREDEC1, KON_PREDEC2, KON_DESP8, KON_DESP16, KON_CERO,
    KON_CON_A, KON_CON_B, KON_CON_D
};

/* Los registros con los que indexa */
enum { KON_NINGUNO, KON_X, KON_Y, KON_U, KON_S, KON_PC };

typedef struct {
    const char *nombre;
    uint8_t modo, sigue;
    const char *codigo;         /* qué hace, en C: con las macros de konami_ops.h. Lo usa el recompilador */
} KonamiOp;

extern const KonamiOp konami_op[256];

typedef struct {
    uint16_t pc;                /* dónde empieza */
    uint8_t  op, modo, largo;
    uint8_t  pb;                /* su segundo byte */
    uint8_t  forma, reg, indirecto;     /* del modo indexado */
    uint16_t dato;              /* el inmediato, el desplazamiento o la dirección */
    uint16_t destino;           /* de un salto relativo */
} KonamiIns;

/* Lo más que ocupa una instrucción */
#define KON_LARGO 4

/* Decodifica la de `b`, que está en `pc`. Devuelve su largo; una ilegal mide 1 */
int konami_decodificar(const uint8_t b[KON_LARGO], uint16_t pc, KonamiIns *in);

/* ¿Puede cambiar el PC una PULS, PULU, EXG o TFR con ese byte? */
int konami_toca_pc(uint8_t op, uint8_t pb);

void konami_desensamblar(const KonamiIns *in, char *dst, size_t n);

/* --- La CPU --- */

/* El reset: el PC sale de FFFE, y las IRQ quedan cerradas */
void konami_reiniciar(struct KONAMI_HOST *g);

/* Una instrucción con el intérprete, sin mirar las IRQ; de un bloque, un elemento. 0 si es ilegal (se la salta) */
int konami_interpretar(struct KONAMI_HOST *g);

/* Pasa la instrucción sin hacerla: solo cuesta leerla */
void konami_saltar(struct KONAMI_HOST *g);

/* Entra en la NMI, la FIRQ o la IRQ si toca. Devuelve cuál (KON_LA_IRQ...), o 0 */
enum { KON_LA_IRQ = 1, KON_LA_FIRQ = 2, KON_LA_NMI = 3 };
int konami_entrar(struct KONAMI_HOST *g);

#ifdef __cplusplus
}
#endif

#endif
