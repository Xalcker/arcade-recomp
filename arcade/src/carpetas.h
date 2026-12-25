/* La lista de carpetas de ROM: rutas en UTF-8 separadas por «;», como el rompath de MAME. Así se guarda en arcade.ini (roms=) */
#ifndef ARCADE_CARPETAS_H
#define ARCADE_CARPETAS_H

#include <stddef.h>

#define RUTA_MAX 1024

int carpetas_cuantas(const char *lista);
/* La i-ésima, contando desde 0. 0 si existe y cabe */
int carpetas_dame(const char *lista, int i, char *dst, size_t n);
/* La añade al final si no estaba. 0 si queda en la lista; 1 si está vacía, lleva un «;» o no cabe */
int carpetas_agregar(char *lista, size_t n, const char *ruta);
void carpetas_quitar(char *lista, int i);

#endif
