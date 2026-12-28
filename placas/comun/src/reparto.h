/*
 * El reparto del tiempo entre varias CPU, como lo hace MAME. Es para las placas en las que dos o más se esperan por una memoria común, un
 * pestillo o una línea: ahí lo que ve cada una depende de cuándo corren las otras, y para que el volcado salga igual hay que correrlas en
 * los mismos tramos. Una placa con una sola CPU, o cuya segunda CPU solo recibe órdenes, no lo necesita.
 *
 * MAME avanza en tramos: desde `base` hasta la hora del siguiente reloj, o hasta un plazo fijo si llega antes. En cada tramo corre las CPU
 * una detrás de otra, y luego atiende los relojes vencidos. Si una CPU le cambia algo a otra, el tramo se corta ahí, las que faltan corren
 * hasta esa hora y entonces se hace el cambio. Las horas son attosegundos enteros módulo 2^64: solo se comparan las cercanas.
 *
 * La CPU principal (la 0) no la corre el reparto: la corre el planificador, instrucción por instrucción. La placa pone plan_placa.exacta y
 * plan_placa.reparto, y entonces:
 *
 *   - deja una alarma (plan_alarma) donde termina la parte de la principal en este tramo. `limite` son los ciclos que lleva hechos ahí; en las
 *     CPU cuyo cyc dice cuándo termina cada acceso (la familia del 6809), el primero que ya no cabe es el de cyc = limite + 1. Al sonar
 *     llama a reparto_tramo, que corre a las demás, atiende los relojes y empieza el tramo siguiente, y la pone en el nuevo límite;
 *   - su bus llama a PLAN_AL_DIA antes de cada acceso a algo que no sea ROM, y a reparto_acceso antes de los que puedan pedir algo;
 *   - pide los cambios con reparto_linea y reparto_avisar, que cortan el tramo: después, la alarma se pone otra vez.
 *
 * No sabe de qué CPU ni de qué chips se trata: eso lo dice la RepartoPlaca.
 */
#ifndef REPARTO_H
#define REPARTO_H

#include <stdint.h>

#define REPARTO_CPUS    4
#define REPARTO_RELOJES 10
#define REPARTO_LINEAS  10
#define REPARTO_AVISOS  16      /* cambios pedidos que todavía no se hacen */
#define REPARTO_COLA    16      /* y cuántos caben en una misma línea */

#define REPARTO_SEGUNDO 1000000000000000000u

/* Lo que pone la placa. `g` es su estructura, la que se le dio a reparto_tramo */
typedef struct {
    /* Corre la CPU `n` (de la 1 en adelante) `ciclos` ciclos desde donde iba, y dice cuántos corrió de verdad: más, si solo para entre
     * instrucciones, o menos, si algo de lo que hizo cortó el tramo (reparto_cortado) */
    uint32_t (*correr)(void *g, int n, uint32_t ciclos);
    void (*reloj)(void *g, int n, uint64_t hora);           /* venció ese reloj (reparto_reloj) */
    void (*linea)(void *g, int n, int estado);              /* esa línea cambia ahora (reparto_linea) */
    void (*aviso)(void *g, int que, int32_t dato);          /* llegó ese aviso (reparto_avisar) */
} RepartoPlaca;

typedef struct {
    uint64_t as_ciclo;          /* lo que dura un ciclo */
    uint64_t ciclos;            /* los que lleva desde el encendido, también parada */
    uint32_t entre;             /* para dividir, MAME usa los 31 bits altos: as_ciclo >> corre */
    uint8_t  corre;
    uint8_t  parada;            /* las razones por las que no ejecuta en este tramo, cada una un bit */
    uint8_t  parada_sig;        /* las que valdrán en el que viene */
} RepartoCpu;

typedef struct {
    uint64_t hora;
    uint32_t orden;             /* de dos a la misma hora, primero el que se puso antes */
    int32_t  dato;
    uint8_t  puesto;
    uint8_t  tipo, cual;        /* de los avisos: si es una línea o un aviso de la placa, y cuál */
} RepartoReloj;

typedef struct {
    RepartoCpu cpu[REPARTO_CPUS];
    int32_t  cpus;
    uint32_t orden;             /* el del siguiente reloj que se ponga */
    uint64_t plazo;             /* lo más que dura un tramo */
    uint64_t base, objetivo;    /* el tramo de ahora */
    uint64_t limite;            /* los ciclos que la principal lleva hechos cuando termina su parte */
    uint64_t ahora;             /* la hora del acceso en curso o de lo que se está atendiendo */
    uint64_t acceso;            /* si es un acceso de la principal, el ciclo en que termina */
    RepartoReloj reloj[REPARTO_RELOJES + REPARTO_AVISOS];
    struct { uint8_t n, estado[REPARTO_COLA]; } cola[REPARTO_LINEAS];
    uint64_t corto, corto_hasta;        /* reparto_perfecto: lo que duran los tramos, y hasta cuándo */
    uint8_t  hay_corto, en_corto;
    int8_t   primero;           /* el reloj que vence antes, o -1. Los avisos van detrás de los relojes */
    uint8_t  corrio;            /* 1 si a la principal le toca algún ciclo en este tramo */
    uint8_t  corriendo;         /* la CPU de la que son los accesos; REPARTO_NADIE mientras se atiende un reloj */
    uint8_t  corte;             /* 1 si la que está corriendo cortó el tramo */
} Reparto;
#define REPARTO_NADIE 0xFF

/* Enciende: los relojes de las `cpus`, en el orden en que MAME las corre, y el plazo que pide la máquina (set_maximum_quantum), en veces por
 * segundo. Después la placa pone sus relojes y llama a reparto_empezar, que calcula el primer límite */
void reparto_encender(Reparto *r, int cpus, const uint32_t *hz, uint32_t plazo_hz);
void reparto_empezar(Reparto *r);

/* La principal ya hizo su parte y lleva `hechos` ciclos: `limite`, o más si se pasó. Corre a las demás, atiende los relojes y empieza el tramo
 * siguiente. Una CPU que se pasa no acorta el tramo de las otras, y una que no llega, sí: por eso importa el ciclo exacto */
void reparto_tramo(Reparto *r, const RepartoPlaca *p, void *g, uint64_t hechos);

/* La hora a la que termina ese ciclo de esa CPU */
static inline uint64_t reparto_hora(const Reparto *r, int cpu, uint64_t ciclo) { return ciclo * r->cpu[cpu].as_ciclo; }
/* ¿Es `a` antes que `b`? */
static inline int reparto_antes(uint64_t a, uint64_t b) { return (int64_t)(a - b) < 0; }

/* La CPU que está corriendo hace un acceso que para MAME termina en el ciclo `ciclo` de los suyos: lo que pida, cae a esa hora */
static inline void reparto_acceso(Reparto *r, uint64_t ciclo)
{
    r->acceso = ciclo;
    r->ahora = reparto_hora(r, r->corriendo, ciclo);
}
/* ¿Cortó el tramo la CPU que está corriendo? */
static inline int reparto_cortado(const Reparto *r) { return r->corte; }

/* Un reloj de la placa, de 0 a REPARTO_RELOJES - 1 */
void reparto_reloj(Reparto *r, int n, uint64_t hora);
void reparto_sin_reloj(Reparto *r, int n);

/* El mismo reloj, puesto por la CPU que está corriendo (tras reparto_acceso): si queda antes que todos los demás, le corta el tramo, como en
 * MAME */
void reparto_reloj_cpu(Reparto *r, int n, uint64_t hora);

/* Como perfect_quantum de MAME: durante `dura` desde ahora, los tramos no pasan de `plazo` (los dos en attosegundos) */
void reparto_perfecto(Reparto *r, uint64_t plazo, uint64_t dura);

/* Cambia una línea de cualquier CPU, a la hora de ahora. Si ya había cambios esperando en ella, sale con ellos, como en MAME */
void reparto_linea(Reparto *r, int linea, int estado);
/* Lo mismo con cualquier otra cosa: un pestillo, el modo de un chip */
void reparto_avisar(Reparto *r, int que, int32_t dato);

/* Detiene o suelta una CPU desde el tramo que viene. Mientras, su tiempo pasa sin que ejecute nada */
static inline void reparto_parar(Reparto *r, int cpu, int razon) { r->cpu[cpu].parada_sig |= (uint8_t)razon; }
static inline void reparto_soltar(Reparto *r, int cpu, int razon) { r->cpu[cpu].parada_sig &= (uint8_t)~razon; }
static inline int reparto_parada(const Reparto *r, int cpu, int razones) { return r->cpu[cpu].parada_sig & razones; }

#endif
