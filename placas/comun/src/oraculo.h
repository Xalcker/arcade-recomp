/*
 * Volcado por cuadro del oráculo (formato v1, docs/ORACULO.md): el mismo que escribe en MAME ../mame/volcado_cuadros.lua.
 *
 * Un cuadro es cada entrada de la CPU principal a la IRQ que la placa declara. La muestra se toma con el contexto ya apilado y antes de
 * la primera instrucción del manejador, que es lo que se ve justo tras la instrucción en que se atendió la IRQ.
 *
 * La placa declara qué se vuelca y qué se observa, y de esa misma tabla salen la cabecera, la línea H y el filtro de los
 * sucesos: lo que no está declarado no se anota. Lo único propio de una placa es a qué cuadro pertenece lo que hace su CPU de
 * sonido y cuándo se le mira la RAM; eso lo resuelve ella (<placa>_oraculo.c) antes de pedir la muestra.
 *
 * Hay un solo volcado abierto a la vez, el de la placa que se pasa a oraculo_abrir: lo que llega de otra se ignora (en
 * --mode validate hay dos).
 */
#ifndef ORACULO_H
#define ORACULO_H

#include <stdint.h>

typedef struct {
    const char *nombre;         /* «ram», «ram_sin_pila»... */
    const char *cpu;            /* "main", "audio" u otra, como "sub" */
    uint32_t dir, tam;
    const uint8_t *datos;       /* de dónde se leen al tomar la muestra */
    int binario;                /* 1: va también en cuadro_NNNNN.bin (oraculo_binarios) */
} OraculoRegion;

typedef struct {
    char tipo;                  /* 'W' o 'R' */
    const char *cpu;
    uint32_t desde, hasta;      /* incluidos; en el 68000, de una dirección par a una impar */
    unsigned primeras;          /* cuántas se anotan (0 = todas) */
} OraculoObserva;

#define ORACULO_REGIONES 12
#define ORACULO_OBSERVA  16

typedef struct {
    const char *juego, *set;
    const char *programa;       /* quién lo escribe; NULL = «<juego>run» */
    int de_16_bits;             /* 1: las direcciones de la CPU principal son de 16 bits (un Z80) y van con 4 cifras */
    int nivel;                  /* la IRQ de la CPU principal que marca el cuadro */
    uint32_t vector;            /* su rutina */
    int sin_vector;             /* 1: la cabecera no la dice (Sunset Riders) */
    OraculoRegion regiones[ORACULO_REGIONES];
    int n_regiones;
    const char *nota, *entrada; /* líneas «# nota» y «# entrada», o NULL */
    const OraculoObserva *observa;      /* tiene que seguir viva mientras esté abierto */
    int n_observa;
} OraculoForma;

/* Agrega una región a la forma */
void oraculo_region(OraculoForma *forma, const char *nombre, const char *cpu, uint32_t dir, uint32_t tam, const uint8_t *datos,
                    int binario);

/* 1 con un volcado abierto: los ganchos de la placa lo miran antes de llamar a nada */
extern int oraculo_activo;

/* Abre `ruta` y escribe la cabecera. maximo: cuántos cuadros se anotan (0 = todos). 0 si va bien; si no,
 * -1: no se pudo crear, o la forma tiene más regiones o sucesos que los límites de arriba */
int  oraculo_abrir(const char *ruta, const OraculoForma *forma, const void *placa, uint64_t maximo);
/* Escribe el pie y cierra; sin volcado abierto no hace nada. fotogramas: los de vídeo que terminó la placa */
void oraculo_cerrar(uint64_t fotogramas);
int  oraculo_hecho(void);       /* ¿ya se anotaron los cuadros pedidos? */
int  oraculo_anota(const void *placa);      /* ¿es la placa del volcado y todavía no está hecho? */
/* Además del volcado, en cada muestra escribe carpeta/cuadro_NNNNN.bin con las regiones marcadas `binario`, como MAME_BINARIOS=1
 * del volcado de MAME: sirve para ver qué bytes se separan. La carpeta tiene que existir; NULL lo apaga */
void oraculo_binarios(const char *carpeta);

/* --- Ganchos --- */

/* La CPU principal atiende una interrupción (lo llama el planificador) */
void oraculo_irq(const void *placa, int nivel);

/*
 * Tras cada instrucción la placa hace:
 *
 *     if (!oraculo_toca(g)) return;       1 si acaba de entrar en la IRQ del cuadro
 *     ...                                 lo que todavía es del cuadro anterior
 *     if (!oraculo_cabe()) return;        0 si ya se anotaron todos los pedidos: el volcado queda hecho
 *     ...                                 deja en su sitio los datos de las regiones que calcula
 *     oraculo_muestra();                  cuenta el cuadro y escribe la línea H
 */
int  oraculo_toca(const void *placa);
int  oraculo_cabe(void);
void oraculo_muestra(void);

/* Escritura del 68000: `a` alineada a palabra y `mascara`, los bytes que cuentan (0xFF00, 0x00FF o 0xFFFF) */
void oraculo_escritura(const void *placa, uint32_t a, uint16_t dato, uint16_t mascara);
/* La de una CPU principal de 8 bits */
void oraculo_escritura8(const void *placa, uint32_t a, uint8_t dato);
/* Lectura de la CPU principal: `a` es la dirección del acceso y `bytes` su ancho (1 o 2) */
void oraculo_lectura(const void *placa, uint32_t a, uint16_t valor, int bytes);
/* Escritura de la CPU de sonido, en el cuadro que lleva el volcado en este momento */
void oraculo_audio(const void *placa, uint16_t dir, uint8_t dato);
/* La de cualquier otra CPU de 8 bits, por el nombre que lleva en la forma */
void oraculo_escritura_de(const void *placa, const char *cpu, uint16_t dir, uint8_t dato);

#endif
