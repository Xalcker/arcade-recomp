/*
 * El rebobinado (../src/rebobinado.c) con una placa de mentira cuyo estado depende de todas las entradas: retroceder tiene que dar
 * exactamente el estado que hubo en ese cuadro. Sale con 1 si algo falla.
 */
#include <stdio.h>
#include <string.h>

#include "rebobinado.h"

static int fallos, total;
#define CHECK(cond, que) do { total++; if (!(cond)) { fallos++; printf("FALLA (línea %d): %s\n", __LINE__, que); } } while (0)

typedef struct { uint32_t cuadro, mezcla; } Placa;

static Placa placa;
static Placa historia[4000];          /* cómo estaba tras cada cuadro */

static void correr(const ArcadeEntradas *e)
{
    placa.cuadro++;
    placa.mezcla = placa.mezcla * 1000003u + e->jugador[0] * 7u + e->monedas + 1u;
}

static void jugar(Rebobinado *r, int cuadros)
{
    for (int i = 0; i < cuadros; i++) {
        ArcadeEntradas e;
        memset(&e, 0, sizeof e);
        e.jugador[0] = (uint16_t)(placa.cuadro * 37u);
        e.monedas = (uint8_t)(placa.cuadro % 3);
        correr(&e);
        historia[placa.cuadro] = placa;
        if (rebobinado_cuadro(r, &e)) rebobinado_guardar(r, (const uint8_t *)&placa, sizeof placa);
    }
}

/* Un paso atrás como lo hace la ventana; 0 si no se pudo */
static int atras(Rebobinado *r)
{
    const uint8_t *estado;
    const ArcadeEntradas *entradas;
    size_t n;
    int cuantas;
    if (!rebobinado_atras(r, &estado, &n, &entradas, &cuantas)) return 0;
    if (n != sizeof placa) return 0;
    memcpy(&placa, estado, n);
    for (int i = 0; i < cuantas; i++) correr(&entradas[i]);
    return 1;
}

static int como_entonces(uint32_t cuadro)
{
    return placa.cuadro == cuadro && !memcmp(&placa, &historia[cuadro], sizeof placa);
}

int main(void)
{
    Rebobinado *r = rebobinado_nuevo(4, 1u << 20);
    CHECK(r != NULL, "se crea");
    if (!r) return 1;
    CHECK(!atras(r), "sin historia no retrocede");

    jugar(r, 102);                               /* instantáneas en 4, 8 ... 100 y dos cuadros más */
    CHECK(rebobinado_cuantas(r) == 25, "una instantánea cada cuatro cuadros");
    CHECK(atras(r) && como_entonces(100), "con cuadros sueltos, vuelve a la última instantánea");
    CHECK(atras(r) && como_entonces(96), "después, a la de antes");
    CHECK(atras(r) && como_entonces(92), "y a la anterior");

    jugar(r, 6);                                 /* se sigue desde 92 con entradas nuevas */
    CHECK(atras(r) && como_entonces(96), "tras seguir, retrocede por la historia nueva");
    CHECK(atras(r) && como_entonces(92), "y empalma con la vieja");

    int pasos = 0;
    while (atras(r)) pasos++;
    CHECK(pasos == 21 && como_entonces(8), "llega hasta la segunda instantánea (la primera solo sirve de base)");

    rebobinado_olvidar(r);
    CHECK(rebobinado_cuantas(r) == 0 && !atras(r), "olvidar");
    rebobinado_libre(r);

    r = rebobinado_nuevo(4, 10 * sizeof placa);  /* presupuesto para diez */
    memset(&placa, 0, sizeof placa);
    jugar(r, 400);
    CHECK(rebobinado_cuantas(r) == 10, "al llenarse olvida lo más viejo");
    pasos = 0;
    while (atras(r)) pasos++;
    CHECK(pasos == 8 && como_entonces(368), "lo que queda sigue encadenado");
    rebobinado_libre(r);

    r = rebobinado_nuevo(4, 1);                  /* no cabe ni una */
    jugar(r, 40);
    CHECK(rebobinado_cuantas(r) == 0 && !atras(r), "un estado más grande que el presupuesto no se guarda");
    rebobinado_libre(r);
    CHECK(rebobinado_nuevo(0, 100) == NULL, "cada 0 cuadros no vale");

    printf("test_rebobinado: %d comprobaciones, %d fallos\n", total, fallos);
    return fallos != 0;
}
