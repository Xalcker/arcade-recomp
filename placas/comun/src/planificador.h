/*
 * El planificador: el tiempo de las placas con 68000. De la tabla de la máquina (arcade_maquina.h) saca en qué ciclo empieza cada
 * línea de la pantalla, y con eso corre cada cuadro, pide las IRQ en su línea, decide cuál ve el 68000 y vigila el perro
 * guardián. Una placa nueva dice sus líneas y sus IRQ en la tabla; no escribe su propio bucle.
 *
 * El ciclo 0 es el encendido, y ahí mismo cae el vblank «cero», que no se ve: como en MAME, el primero de verdad llega un cuadro
 * después. Cada línea se cuenta desde el encendido y no desde la anterior, así que nada se va corriendo.
 *
 * La placa:
 *   - lleva en su estructura un campo `Planificador plan`, y además cpu, cyc, cuadros (los terminados), jb, exc_count, unmapped,
 *     ult_sin_dispositivo, met_c0 y los tres de m68k_tiempo.h (ins_ini, ins_op e irq_hasta);
 *   - define plan_placa, con lo que solo ella sabe hacer (abajo);
 *   - llama a plan_encender al encender y a plan_reiniciar al reiniciar;
 *   - avisa desde su bus con plan_perro_tocar y, si alguna IRQ la suelta el juego, con plan_irq_soltar.
 *
 * planificador.c se compila con el tipo de cada placa (M68K_HOST, como nucleos/m68k y run.c). La cabecera de la placa puede
 * definir, antes de incluir esta:
 *
 *   PLAN_SIN_TIEMPOS_DE_MAME      la placa no usa m68k_tiempo.h ni lleva sus campos: las IRQ se ven al acabar la instrucción en la
 *                                 que se piden, y la entrada dura lo que cuenta el núcleo;
 *   PLAN_TRAS_INSTRUCCION(g)      lo que la placa hace tras cada instrucción, antes de decidir nada. Sale caro: casi todas se
 *                                 ahorran esto poniendo sus chips al día solo cuando alguien los mira.
 */
#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H

#include <stdint.h>

#include "arcade_maquina.h"
#include "m68k.h"

struct M68K_HOST;

typedef struct Planificador {
    /* Lo que no es del estado guardado: sale de la máquina del set o es de quien usa la placa. La placa lo aparta con
     * ESTADO_APARTE(e, g->plan.fijo) */
    struct {
        const ArcadeMaquina *maquina;
        uint64_t ciclos, entre;     /* una línea dura ciclos / entre ciclos del 68000 */
        int pizca;                  /* 1: en MAME las líneas caen una pizca antes de su hora exacta (ver ciclo_de_la_linea) */
        uint32_t primera;           /* las líneas que hay del encendido al primer cuadro */
        struct { uint32_t linea; uint8_t nivel; } evento[ARCADE_IRQS + 1];     /* por orden, contadas desde que empieza el cuadro.
                                                                                * Nivel 0: el vblank */
        int eventos;
        uint8_t sueltas;            /* bit n = la línea de nivel n la suelta la CPU al atenderla */
        uint64_t perro;             /* los ciclos que aguanta el perro guardián */

        /* Para medir (NULL si no se usan) */
        void (*al_tocar_perro)(struct M68K_HOST *g);
        void (*al_atender)(struct M68K_HOST *g, int nivel);
    } fijo;

    uint64_t proximo;               /* antes de este ciclo no hay nada que decidir: es lo único que se mira en casi todas las
                                     * instrucciones. 0: hay que mirar tras cada una */
    uint64_t inicio, fin;           /* los ciclos en que empieza y termina el cuadro. Los de la tabla: la instrucción que los cruza
                                     * acaba después */
    int evento;                     /* el siguiente de este cuadro */
    uint64_t evento_ciclo;          /* y su ciclo */
    uint64_t irq_ciclo[8];          /* en qué ciclo se pidió cada nivel */
    uint8_t irq_pend;               /* bit n = la línea de nivel n está pedida */
    uint8_t entrada;                /* 1 si el paso que acaba de terminar fue la entrada a una IRQ */
    uint8_t reinicio;               /* 1 si el último plan_despues reinició la placa: el código recompilado salta al PC nuevo */
    uint8_t perro_armado;
    uint64_t perro_ciclo;           /* el del último toque */

    /* Estadística */
    uint32_t reinicios;             /* los que hizo el perro guardián */
    uint32_t pedidas[8], atendidas[8];      /* IRQ de cada nivel */
} Planificador;

/* Lo que cada placa hace a su manera. NULL en lo que no necesite */
typedef struct {
    /* El perro guardián: reinicia la placa entera (con plan_reiniciar para el 68000). Obligatoria con perro_ms */
    void (*reiniciar)(struct M68K_HOST *g);
    void (*cuadro)(struct M68K_HOST *g);        /* al empezar cada cuadro, también el primero */
    void (*vblank)(struct M68K_HOST *g);        /* al empezar el vblank, antes de pedir su IRQ */
    /* ¿Se pide la IRQ de ese nivel? Es para las placas en las que el juego las apaga en un chip. NULL: siempre */
    int (*irq_abierta)(const struct M68K_HOST *g, int nivel);
    void (*fin)(struct M68K_HOST *g);           /* al terminar el cuadro: lo que la placa lleva con retraso */
    /* Con un volcado abierto (oraculo.h): tras cada instrucción, y al reconocer una IRQ, con el ciclo en que termina */
    void (*volcado)(struct M68K_HOST *g);
    void (*volcado_iack)(struct M68K_HOST *g, uint64_t fin_iack);
} PlanPlaca;

extern const PlanPlaca plan_placa;

/* Enciende: los contadores a cero, la máquina del set y el reset del 68000. La memoria, las ROM y los chips son de la placa, que
 * ya los tiene puestos (el reset lee sus vectores) */
void plan_encender(struct M68K_HOST *g, const ArcadeMaquina *maquina);

/* El reset del 68000: ni IRQ pedidas ni perro guardián, que se arma con el primer toque, como en MAME. El cuadro sigue */
void plan_reiniciar(struct M68K_HOST *g);

/* Corre un cuadro con el intérprete. Con el código recompilado, plan_cuadro_nativo (planificador_recomp.h) */
void plan_cuadro(struct M68K_HOST *g);

/* Las dos partes de plan_cuadro, para quien corra el 68000 por su cuenta; después cuenta el cuadro en g->cuadros. plan_despues va
 * tras cada instrucción (es el `after` de m68k_run) y devuelve 1 al terminar el cuadro */
void plan_cuadro_inicio(struct M68K_HOST *g);
int plan_despues(struct M68K_HOST *g);

/* Lo que avisa el bus */
void plan_perro_tocar(struct M68K_HOST *g);
void plan_irq_soltar(struct M68K_HOST *g, int nivel);

/* El ciclo en que empieza la línea n del cuadro k (los dos desde 0; n, contada desde que empieza el cuadro) */
uint64_t plan_ciclo(const Planificador *p, uint64_t k, uint32_t n);

/* ¿Llevan el tiempo igual las dos placas? NULL si es así; si no, qué difiere (es de --mode validate) */
const char *plan_comparar(const struct M68K_HOST *a, const struct M68K_HOST *b);

#endif
