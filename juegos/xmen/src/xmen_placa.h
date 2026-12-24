/*
 * Control de la placa de X-Men: reset, cuadro, IRQ y perro guardián. Los números se midieron en MAME 0.289 (ver
 * juegos/xmen/ficha.md): el fotograma dura 270336 ciclos del 68000 (264 líneas de 1024), empieza en el vblank (línea 240) y
 * pide la IRQ de nivel 3; en la línea 0, 24 líneas después, pide la de nivel 5. Las dos solo si el K052109 tiene las IRQ
 * habilitadas, y quedan pedidas hasta que el 68000 las atiende.
 */
#ifndef XMEN_PLACA_H
#define XMEN_PLACA_H

#include "xmen.h"

#define XM_LINEAS           264u
#define XM_CICLOS_LINEA     1024u
#define XM_CICLOS_WATCHDOG  48000000u       /* 3 s */

/* Ciclo del 68000 en que empieza la línea n (contada desde el vblank) del fotograma k (contado desde el reset). La cuenta es
 * exacta, pero MAME trunca el periodo en attosegundos y sus líneas quedan una pizca antes: es el ciclo anterior, como en Snow
 * Bros (docs/ALTA-JUEGO.md) */
static inline u64 xmen_ciclo_de(u64 k, u32 n)
{
    const u64 x = (k * XM_LINEAS + n) * XM_CICLOS_LINEA;
    return x ? x - 1u : 0;
}

/* Enciende la placa: memorias a cero, entradas sueltas, la EEPROM con `nv` (128 bytes) o la de fábrica del set (NULL) y el
 * reset del 68000. No toca las ROM */
void xmen_encender(Xmen *g, const u8 *nv);

/* El reinicio de la placa (el del perro guardián): la CPU y los chips vuelven a empezar; las memorias no cambian */
void xmen_reiniciar(Xmen *g);

/* Corre un fotograma de vídeo entero */
void xmen_cuadro(Xmen *g);

/* Lo que xmen_cuadro hace antes de correr el 68000 (quien corre el 68000 por su cuenta lo llama y luego cuenta el cuadro) */
void xmen_cuadro_inicio(Xmen *g);

/* Se llama tras cada instrucción del 68000 (lo pasa m68k_run): pide las IRQ del cuadro, decide cuál ve el 68000, toma la
 * muestra del oráculo y mira el perro guardián. Devuelve 1 al terminar el fotograma */
int xmen_despues(Xmen *g);

/* El toque al perro guardián (lo llama el bus) */
void xmen_perro(Xmen *g);

#endif
