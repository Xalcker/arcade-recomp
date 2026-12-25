/*
 * Un lector de JSON pequeño, para los juego.json. Deja un árbol: cada valor es un nodo y los de una lista o un objeto van
 * enlazados, en su orden.
 */
#ifndef ARCADE_JSON_H
#define ARCADE_JSON_H

#include <stddef.h>

typedef enum { JSON_NULO, JSON_LOGICO, JSON_NUMERO, JSON_TEXTO, JSON_LISTA, JSON_OBJETO } JsonTipo;

typedef struct Json {
    JsonTipo tipo;
    char *clave;                /* la suya, si está dentro de un objeto */
    char *texto;                /* UTF-8, de un JSON_TEXTO */
    double numero;              /* de un JSON_NUMERO; 0 o 1 de un JSON_LOGICO */
    struct Json *hijo, *sigue;  /* el primero de una lista o de un objeto; el que va después de este */
} Json;

/* El árbol del texto (terminado en 0), o NULL con el motivo y la línea en err */
Json *json_leer(const char *texto, char *err, size_t errn);
void json_libre(Json *j);

/* El valor de una clave de un objeto, o NULL */
const Json *json_de(const Json *objeto, const char *clave);
/* El texto o el entero de esa clave; si no está o es de otro tipo, NULL y `si_no` */
const char *json_texto(const Json *objeto, const char *clave);
long json_entero(const Json *objeto, const char *clave, long si_no);

#endif
