/*
 * El planificador: el tiempo de las placas del chasis. De la tabla de la máquina (arcade_maquina.h) saca en qué ciclo empieza cada
 * línea de la pantalla, y con eso corre cada cuadro, pide las IRQ en su línea, decide cuál ve la CPU principal (cpu.h) y vigila el
 * perro guardián. Una placa nueva dice sus líneas y sus IRQ en la tabla; no escribe su propio bucle.
 *
 * El ciclo 0 es el encendido, y ahí mismo cae el vblank «cero», que no se ve: como en MAME, el primero de verdad llega un cuadro
 * después. Cada línea se cuenta desde el encendido y no desde la anterior, así que nada se va corriendo.
 *
 * La placa:
 *   - lleva en su estructura un campo `Planificador plan`, y además cpu, cyc, cuadros (los terminados), unmapped,
 *     ult_sin_dispositivo y los que pide su CPU (cpu_68000.h, cpu_z80.h, cpu_konami.h o cpu_m6809.h);
 *   - define plan_placa, con lo que solo ella sabe hacer (abajo);
 *   - llama a plan_encender al encender y a plan_reiniciar al reiniciar;
 *   - avisa desde su bus con plan_perro_tocar y, si alguna IRQ la suelta el juego, con plan_irq_soltar.
 *
 * planificador.c se compila con el tipo de cada placa (PLACA, como run.c). La placa no hace nada tras cada instrucción: pone sus chips
 * al día solo cuando alguien los mira.
 */
#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H

#include <stdint.h>

#include "arcade_maquina.h"
#include "cpu.h"

typedef struct Planificador {
    /* Lo que no es del estado guardado: sale de la máquina del set o es de quien usa la placa. La placa lo aparta con
     * ESTADO_APARTE(e, g->plan.fijo) */
    struct {
        const ArcadeMaquina *maquina;
        uint64_t ciclos, entre;     /* una línea dura ciclos / entre ciclos de la CPU */
        int pizca;                  /* 1: en MAME las líneas caen una pizca antes de su hora exacta (ver ciclo_de_la_linea) */
        uint64_t as_ciclo, as_linea;        /* los attosegundos que duran en MAME un ciclo de la CPU y una línea */
        uint32_t primera;           /* las líneas que hay del encendido al primer cuadro */
        struct { uint32_t linea; uint8_t nivel; } evento[ARCADE_IRQS + 1];     /* por orden, contadas desde que empieza el cuadro.
                                                                                * Nivel 0: el vblank */
        int eventos;
        uint8_t sueltas;            /* bit n = la línea de nivel n la suelta la CPU al atenderla */
        uint64_t perro;             /* los ciclos que aguanta el perro guardián (con perro_ms) */

        /* Para medir (NULL si no se usan) */
        void (*al_tocar_perro)(struct PLACA *g);
        void (*al_atender)(struct PLACA *g, int nivel);
        /* Pone las entradas del cuadro siguiente (ver plan_mandos). NULL: solo cambian entre cuadro y cuadro */
        void (*al_cruzar)(struct PLACA *g);
    } fijo;

    uint64_t proximo;               /* antes de este ciclo no hay nada que decidir: es lo único que se mira en casi todas las
                                     * instrucciones. 0: hay que mirar tras cada una */
    uint64_t inicio, fin;           /* los ciclos en que empieza y termina el cuadro. Los de la tabla: la instrucción que los cruza
                                     * acaba después */
    int evento;                     /* el siguiente de este cuadro */
    int adelantados;                /* los del principio del cuadro que viene que ya se hicieron (plan_placa.exacta) */
    uint64_t evento_ciclo;          /* el ciclo del siguiente */
    uint64_t alarma;                /* el de plan_alarma; UINT64_MAX: no hay */
    uint64_t vblank_ciclo;          /* el del último vblank */
    uint64_t siguiente;             /* el primero de los dos, o el fin del cuadro (ver PLAN_AL_DIA) */
    uint64_t irq_ciclo[8];          /* en qué ciclo se pidió cada nivel */
    uint64_t irq_suelta[8];         /* y en cuál la soltó la CPU al atenderla: hasta ahí sigue puesta */
    uint8_t irq_pend;               /* bit n = la línea de nivel n está pedida */
    uint8_t entrada;                /* 1 si el paso que acaba de terminar fue la entrada a una IRQ */
    uint8_t reinicio;               /* 1 si el último plan_despues reinició la placa: el código recompilado salta al PC nuevo */
    uint8_t cruzado;                /* 1 si este cuadro ya tiene puestas las entradas del siguiente */
    uint8_t perro_armado;
    uint32_t perro_vblanks;         /* los que van desde el último toque o el reset: con perro_cuadros */
    uint64_t perro_ciclo;           /* el del último toque */

    /* Estadística */
    uint32_t reinicios;             /* los que hizo el perro guardián */
    uint32_t pedidas[8], atendidas[8];      /* IRQ de cada nivel */
} Planificador;

/* Lo que cada placa hace a su manera. NULL en lo que no necesite */
typedef struct {
    /* El perro guardián: reinicia la placa entera (con plan_reiniciar para la CPU). Obligatoria si la máquina lo tiene */
    void (*reiniciar)(struct PLACA *g);
    void (*cuadro)(struct PLACA *g);            /* al empezar cada cuadro, también el primero */
    void (*vblank)(struct PLACA *g);            /* al empezar el vblank, antes de pedir su IRQ */
    /* ¿Se pide la IRQ de ese nivel? Es para las placas en las que el juego las apaga en un chip. NULL: siempre */
    int (*irq_abierta)(const struct PLACA *g, int nivel);
    void (*fin)(struct PLACA *g);               /* al terminar el cuadro: lo que la placa lleva con retraso */
    void (*alarma)(struct PLACA *g);            /* cuando llega el ciclo que se pidió con plan_alarma */
    void (*atendida)(struct PLACA *g, uint64_t fin_iack);       /* al reconocer una IRQ, con el ciclo en que termina */
    /* 1: la CPU cuenta cada acceso en su ciclo y el bus usa PLAN_AL_DIA. Lo de la primera línea de un cuadro se hace al terminar el
     * anterior, antes de `fin`: la instrucción que cruza de uno a otro ya lo ve hecho */
    int exacta;
    /* 1: la placa no tiene más CPU que la principal ni más IRQ que la del vblank, como Pac-Man. MAME la corre entonces en tramos largos,
     * y en los primeros cuadros eso cambia en qué ciclo la detiene (ver una_pizca_antes) */
    int una_cpu;
    /* 1: el tiempo de las CPU lo reparte la placa como MAME (reparto.h). Las líneas caen entonces donde termina el tramo que llega hasta
     * ellas, con las horas en attosegundos enteros: en el primer acceso que ya no es de él */
    int reparto;
    /* Con un volcado abierto (oraculo.h): tras cada instrucción, y al reconocer una IRQ, con el ciclo en que termina */
    void (*volcado)(struct PLACA *g);
    void (*volcado_iack)(struct PLACA *g, uint64_t fin_iack);
} PlanPlaca;

extern const PlanPlaca plan_placa;

/* Enciende: los contadores a cero, la máquina del set y el reset de la CPU. La memoria, las ROM y los chips son de la placa, que
 * ya los tiene puestos (el reset lee sus vectores) */
void plan_encender(struct PLACA *g, const ArcadeMaquina *maquina);

/* El reset de la CPU: ni IRQ pedidas ni nada contado del perro guardián, que con perro_ms espera a su primer toque, como en MAME. El
 * cuadro sigue */
void plan_reiniciar(struct PLACA *g);

/* Corre un cuadro con el intérprete. Con el código recompilado, plan_cuadro_nativo (planificador_recomp.h) */
void plan_cuadro(struct PLACA *g);

/* Las dos partes de plan_cuadro, para quien corra la CPU por su cuenta; después cuenta el cuadro en g->cuadros. plan_despues va
 * tras cada instrucción (es el `despues` de cpu_correr) y devuelve 1 al terminar el cuadro */
void plan_cuadro_inicio(struct PLACA *g);
int plan_despues(struct PLACA *g);

/* Lo que avisa el bus */
void plan_perro_tocar(struct PLACA *g);
void plan_irq_soltar(struct PLACA *g, int nivel);

/* Para una IRQ que no sale en una línea de la tabla: en ese ciclo se llama a plan_placa.alarma, que puede pedirla con plan_irq_pedir. Hay
 * una sola alarma, y la función puede poner la siguiente */
void plan_alarma(struct PLACA *g, uint64_t ciclo);
void plan_irq_pedir(struct PLACA *g, int nivel, uint64_t ciclo);

/* Hace lo que ya tocaba en el ciclo del acceso que está en curso. Con plan_placa.exacta, el bus lo llama antes de tocar algo que cambia
 * con una línea de la pantalla o con la alarma */
#define PLAN_AL_DIA(g) do { if ((g)->cyc >= (g)->plan.siguiente) plan_al_dia(g); } while (0)
void plan_al_dia(struct PLACA *g);

/* El juego está leyendo los mandos. En MAME cambian justo al terminar el cuadro, y aquí la instrucción que cruza el fin acaba en este:
 * si los lee después, ya ve los del siguiente. Devuelve 1 si es así */
int plan_mandos(struct PLACA *g);

/* El ciclo en que empieza la línea n del cuadro k (los dos desde 0; n, contada desde que empieza el cuadro) */
uint64_t plan_ciclo(const Planificador *p, uint64_t k, uint32_t n);

/* En qué muestra de un chip que las da a `hz` cae el ciclo t de una CPU que va a `reloj`, según la hora que le pone MAME */
uint64_t plan_muestra(uint64_t t, uint32_t hz, uint32_t reloj);

/* ¿Llevan el tiempo igual las dos placas? NULL si es así; si no, qué difiere (es de --mode validate) */
const char *plan_comparar(const struct PLACA *a, const struct PLACA *b);

#endif
