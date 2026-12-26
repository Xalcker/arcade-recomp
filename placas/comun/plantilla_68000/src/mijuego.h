/*
 * @TITULO@ (@FABRICANTE@, @ANIO@): el estado de la placa que ve el 68000. El núcleo común (nucleos/m68k) lo toma por
 * M68K_HOST_HEADER (m68k_host.h). El mapa está en la ficha (juegos/mijuego/ficha.md) y se midió en MAME 0.289 (@DRIVER@).
 */
#ifndef MIJUEGO_H
#define MIJUEGO_H

#include <stddef.h>
#include <stdint.h>

#include "m68k.h"
#include "m68k_vectores.h"
#include "metrica.h"
#include "planificador.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* Las ROM */
@ROM_TAMS@

/* POR COMPLETAR (G1): la RAM de trabajo, y aparte cada memoria que ve el 68000 (paleta, sprites, mapas de losetas...) */
#define MIJUEGO_RAM_BASE   @RAM_BASE@u
#define MIJUEGO_RAM_TAM    0x4000u

#define MIJUEGO_RELOJ      @RELOJ@u
#define MIJUEGO_AUD_HZ     48000u               /* la salida, estéreo */
#define MIJUEGO_IRQ_CUADRO 4                    /* POR COMPLETAR (G2): el nivel de la IRQ que marca el cuadro del oráculo */

typedef struct Mijuego {
    M68k cpu;                   /* registros del 68000 */
    u64  cyc;                   /* ciclos del 68000 desde el reset */
    void *jb;                   /* jmp_buf del paso actual (el error de dirección vuelve ahí) */
    u32  exc_count[VEC_COUNT];  /* excepciones atendidas por vector (estadística) */
    u32 *trace;                 /* NULL: sin traza de código */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* la última de esas direcciones (para diagnóstico) */

    u8   ram[MIJUEGO_RAM_TAM];

    /* E/S, activa alta */
    u8   mando[4];              /* bits 0-3 = arriba, abajo, izquierda, derecha; 4 en adelante = B1, B2... */
    u8   monedas, start;        /* bit j = la del jugador j */

    /* El tiempo */
    u64  cuadros;               /* fotogramas de vídeo terminados */
    Planificador plan;          /* el cuadro, las IRQ y el perro guardián (placas/comun) */
    u64  irq_hasta;             /* hasta qué ciclo ve una IRQ la instrucción que terminó */
    u64  ins_ini;               /* ciclo en que empezó la instrucción en curso */
    u16  ins_op;                /* su código */
    u64  met_c0;                /* ciclo en que empezó lo que el código recompilado aún no ha anotado en la métrica */

    void (*al_leer_vector)(struct Mijuego *g, int nivel);       /* para medir; NULL si no se usa */

    /* Las ROM van al final: el estado guardado copia lo que hay antes */
@ROM_CAMPOS@
} Mijuego;

/* Las esperas no cambian nada: el bus ya cuenta sus 4 ciclos por acceso */
static inline void m68k_idle(Mijuego *g, uint32_t n) { g->cyc += n; }

#endif
