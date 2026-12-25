/*
 * Los juegos del repo y sus sets, como los dicen los juegos/<id>/juego.json. No abre archivos: se le da el texto de cada uno.
 */
#ifndef ARCADE_CATALOGO_H
#define ARCADE_CATALOGO_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    const char *nombre;
    const char **tambien;       /* los otros nombres con los que lo busca el cargador: el que tiene en el padre, por ejemplo */
    int n_tambien;
    uint32_t tam, crc;
} CatRom;

typedef struct {
    const char *set, *padre;    /* padre: NULL si es el padre */
    const char *anio, *fabricante, *titulo;
    int jugadores, botones;
    int sin_volcado;            /* cuántas de sus ROM no tiene volcadas MAME: si faltan, puede no arrancar */
    CatRom *roms;
    int n_roms;
} CatSet;

typedef struct {
    const char *id;             /* el del juego y el de su set padre, que es sets[0] */
    CatSet *sets;
    int n;
    void *datos;                /* de aquí son los textos */
} CatJuego;

typedef struct {
    CatJuego *juego;
    int n;
} Catalogo;

/* Agrega el juego de un juego.json. `id`: el nombre de su carpeta. 0 si va bien; si no, 1 y el motivo en err */
int catalogo_agregar(Catalogo *c, const char *id, const char *texto, char *err, size_t errn);
/* Los juegos por su título, y los sets de cada uno por su nombre con el padre primero */
void catalogo_ordenar(Catalogo *c);
void catalogo_libre(Catalogo *c);

/* 0 si existe ese set, con su sitio */
int catalogo_buscar(const Catalogo *c, const char *set, int *juego, int *i);
/* 1 si el nombre o el título del set contienen ese texto, sin distinguir mayúsculas */
int catalogo_coincide(const CatSet *s, const char *texto);

/* El título sin lo que va entre paréntesis al final, que es lo que distingue a un set de otro */
void catalogo_titulo_corto(const CatSet *s, char *dst, size_t n);
/* Lo que distingue a un set dentro de su juego: lo que va entre paréntesis si el título es el del padre, o su título entero */
void catalogo_version(const CatJuego *j, const CatSet *s, char *dst, size_t n);

#endif
