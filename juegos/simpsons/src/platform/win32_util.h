/* Utilidades compartidas por los módulos Win32 (plataforma y launcher). */
#ifndef WIN32_UTIL_H
#define WIN32_UTIL_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>

/* Conversión UTF-8 <-> UTF-16. w32_wide devuelve memoria que se libera con free(). */
wchar_t *w32_wide(const char *s);
void w32_utf8(const wchar_t *w, char *out, int outlen);

/* Traduce un código PK_* a tecla virtual de Windows y viceversa. */
int w32_pk_to_vk(int pk);
int w32_vk_to_pk(int vk, LPARAM lp);

#endif
