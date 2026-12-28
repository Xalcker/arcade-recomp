/*
 * El programa que corre un juego sin ventana (<id>run), igual para todas las placas del chasis: con el intérprete, con el código
 * recompilado o con los dos a la vez, escribe el volcado del oráculo, el audio, las capturas y el estado guardado, y mide lo que
 * se compara con MAME. Con --comprobar no corre el juego: comprueba las ROM. `<id>run --ayuda` dice todas sus opciones.
 *
 * El main está en run.c, que se compila con el tipo de cada placa y con su CPU principal (cpu.h). La placa
 * define run_placa: cómo se carga, qué entradas de prueba tiene, qué compara además de la CPU y las opciones que solo tienen
 * sentido en ella. El cuadro lo corre el planificador (planificador.h). En CMake, arcade_run(<id>run <id>_core tools/<placa>run.c).
 *
 * De la estructura de la placa usa cpu, cyc, cuadros, plan, rom, ram, trace, unmapped, ult_sin_dispositivo y lo que pide su CPU.
 */
#ifndef RUN_H
#define RUN_H

#include <stddef.h>
#include <stdint.h>

#include "cpu.h"
#include PLACA_HEADER

#include "estado_placa.h"
#include "roms.h"

/* Cómo se corre (--mode) */
enum { RUN_INTERP, RUN_RECOMP, RUN_VALIDATE };
extern int run_modo;

/* Lo que se pidió, para las funciones de la placa */
typedef struct {
    const char *carpeta;        /* la del set padre, o NULL con --imagen */
    const char *imagen;         /* una imagen cruda del programa de la CPU, o NULL */
    const char *set;            /* «imagen» con --imagen, si no se da otro nombre */
    const char *wav, *png;      /* dónde van el audio y las capturas; NULL si no se piden */
    unsigned seed;
    int jugadores;
} RunOpciones;

/* Una opción propia de la placa */
enum { RUN_SI, RUN_NUM, RUN_HEX, RUN_TEXTO };
typedef struct {
    const char *nombre;         /* "--dsw1" */
    int tipo;
    void *valor;                /* int * con RUN_SI, long * con RUN_NUM y RUN_HEX, const char ** con RUN_TEXTO */
    int si;                     /* RUN_SI: lo que deja en `valor` */
    const char *dato;           /* cómo se llama su dato en la ayuda; NULL con RUN_SI */
    const char *ayuda;
} RunOpcion;

/* Una entrada de prueba. `poner` deja los mandos como los ve el fotograma k (desde 0), que depende solo de k, de la semilla y
 * de los jugadores: es la misma regla que repite el guion de MAME */
typedef struct {
    const char *opcion;         /* "--avanzar"; NULL en la primera, la de la ficha, que es la de por omisión */
    const char *ayuda;
    int varios;                 /* 1: mueve a todos los --jugadores; 0: es solo del primero */
    void (*poner)(struct PLACA *g, long k, const RunOpciones *o);
} RunEntrada;

/* Una región de ROM dentro de la estructura de la placa, con el nombre que tiene en la ficha y en MAME:
 * RUN_REGION("audiocpu", zrom) */
typedef struct {
    const char *nombre;
    size_t desde, tam;
} RunRegion;
#define RUN_REGION(nombre, campo) \
    { nombre, offsetof(struct PLACA, campo), sizeof ((struct PLACA *)0)->campo }

typedef struct {
    /* --- Lo que dice toda placa --- */
    const ArcadeSets *sets;     /* la tabla del juego: de ahí salen la imagen, el audio, las IRQ y los jugadores de cada set */
    const char *programa;       /* NULL = «<id>run» */
    const char *set_recomp;     /* el set del código recompilado, o NULL si el programa no lo lleva */
    long frames;                /* cuántos fotogramas corre si no se dice */
    uint32_t ram_base;          /* dónde ve la CPU la RAM de trabajo (g->ram) */
    const RunEntrada *entradas;
    int n_entradas;

    /* Carga el set (o la imagen) y enciende la placa. nvram: lo de --nvram (nvram_tam bytes) o NULL. 0 si va bien; si no, 1 y
     * un mensaje en err */
    int (*cargar)(struct PLACA *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn);
    void (*cuadro_nativo)(struct PLACA *g);             /* plan_cuadro_nativo, o NULL sin código recompilado */
    /* Qué difiere entre las dos corridas de --mode validate, o NULL. La CPU, la RAM de trabajo, los ciclos, el planificador y los
     * contadores comunes ya están comparados */
    const char *(*comparar)(const struct PLACA *a, const struct PLACA *b);
    int (*oraculo)(struct PLACA *g, const char *ruta, const char *set, uint64_t maximo);
    void (*estado)(struct PLACA *g, EstadoPlaca *e);
    size_t (*audio)(struct PLACA *g, int16_t *muestras, size_t max);            /* estéreo; cuántas entregó */
    const uint8_t *(*dibujar)(struct PLACA *g, long k);         /* la imagen al terminar el fotograma k, o NULL si no hay */
    void (*resumen)(const struct PLACA *g, const char *set);            /* lo suyo, tras la línea común */

    /* --- Lo que solo tienen algunas: NULL (o 0) si no, y sus opciones no existen --- */
    const char *(*revisar)(const RunOpciones *o);       /* qué está mal de lo que se pidió, o NULL */
    int (*video)(struct PLACA *g, const RunOpciones *o, char *err, size_t errn);        /* antes de la primera imagen */
    void (*antes)(struct PLACA *g, long k);             /* antes de cada fotograma, después de la entrada */
    void (*terminar)(struct PLACA *g);                  /* completa lo que la placa lleva con retraso, si no se guarda el estado */
    /* Engancha run_vector en su bus, para medir la IRQ al leer el vector, como el script de MAME. NULL: al atenderla */
    void (*medir_irq)(struct PLACA *g);
    uint8_t *(*nvram)(struct PLACA *g);                 /* la memoria que se conserva al apagar, o NULL si ese set no la tiene */
    uint32_t nvram_tam;
    uint8_t *(*interruptor)(struct PLACA *g, int banco);        /* el byte de ese banco de interruptores (ArcadeSets.bancos) */
    const char *letras;         /* con qué letras se escribe una partida grabada (--partida): "abid" si solo hay palanca */
    const RunOpcion *opciones;
    int n_opciones;
    const RunRegion *regiones;                          /* las ROM que no son de la CPU principal, para --volcar */
    int n_regiones;
} RunPlaca;

extern const RunPlaca run_placa;

/* La partida grabada de --partida, para una entrada (RunEntrada.poner): qué letra le toca al fotograma k, como su posición en
 * run_placa.letras. Cada una dura RUN_LETRA fotogramas. -1 si ya se acabó o si no se dio ninguna. La misma regla, para MAME, está en
 * placas/comun/mame/entrada.lua (E.partida) */
#define RUN_LETRA 8
int run_letra(long k);

/* Lo que medir_irq engancha: la CPU leyó el vector de la IRQ, así que el PC de la instrucción que no corrió ya está en la pila.
 * Anota una línea «n ciclo pc», con el nivel detrás de n si el juego usa más de uno */
void run_vector(struct PLACA *g, int nivel);

#endif
