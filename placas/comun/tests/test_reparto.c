/*
 * El reparto del tiempo entre varias CPU (src/reparto.c), con tres CPU inventadas: la principal, de 3 MHz, y dos de 1.5 MHz, que son las de
 * Double Dragon. Los tramos esperados están sacados a mano de cómo los corta MAME (device_scheduler::timeslice): un plazo de 1/60000 s son
 * 50 ciclos de la principal y 25 de las otras.
 */
#include <stdio.h>
#include <string.h>

#include "reparto.h"

static int hechas, fallos;
#define OK(c) do { hechas++; if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static Reparto r;
static char anotado[256];
static int de_mas[3];           /* ciclos que cada una corre de más */
static int pide_en = -1;        /* la 1 pide un cambio en ese ciclo suyo, y para ahí */

static void anotar(const char *que, int n, unsigned dato)
{
    const size_t l = strlen(anotado);
    snprintf(anotado + l, sizeof anotado - l, "%s%d:%u ", que, n, dato);
}

static uint32_t correr(void *g, int n, uint32_t ciclos)
{
    (void)g;
    anotar("c", n, ciclos);
    if (n == 1 && pide_en >= 0 && r.cpu[1].ciclos + ciclos >= (unsigned)pide_en) {
        reparto_acceso(&r, (unsigned)pide_en);
        reparto_avisar(&r, 7, 70);
        OK(reparto_cortado(&r));
        const uint32_t corrio = (uint32_t)((unsigned)pide_en - r.cpu[1].ciclos);
        pide_en = -1;
        return corrio;
    }
    return ciclos + (uint32_t)de_mas[n];
}
static void reloj(void *g, int n, uint64_t hora)
{
    (void)g;
    OK(hora == r.ahora && !reparto_antes(r.base, hora));
    anotar("r", n, 0);
    if (n == 2) reparto_linea(&r, 4, 1);        /* un reloj que cambia una línea: a la misma hora, y detrás de los que ya estaban */
}
static void linea(void *g, int n, int estado) { (void)g; anotar("l", n, (unsigned)estado); }
static void aviso(void *g, int que, int32_t dato) { (void)g; anotar("a", que, (unsigned)dato); }
static const RepartoPlaca PLACA = { correr, reloj, linea, aviso };

static void encender(void)
{
    static const uint32_t HZ[] = { 3000000, 1500000, 1500000 };
    memset(anotado, 0, sizeof anotado);
    memset(de_mas, 0, sizeof de_mas);
    reparto_encender(&r, 3, HZ, 60000);
}
static void tramo(void)
{
    memset(anotado, 0, sizeof anotado);
    reparto_tramo(&r, &PLACA, NULL, r.limite + (unsigned)de_mas[0]);
}

static void los_plazos(void)
{
    encender();
    OK(r.cpu[0].as_ciclo == 333333333333u && r.cpu[1].as_ciclo == 666666666666u && r.plazo == 16666666666666u);
    reparto_empezar(&r);
    OK(r.limite == 50);
    tramo();
    /* 50 ciclos de la principal son 16666666666650: una pizca antes del plazo, y ahí termina el tramo */
    OK(!strcmp(anotado, "c1:25 c2:25 ") && r.base == 50u * 333333333333u && r.limite == 100);
    /* La que se pasa corre menos en el siguiente */
    de_mas[1] = 3;
    tramo();
    de_mas[1] = 0;
    OK(!strcmp(anotado, "c1:25 c2:25 ") && r.cpu[1].ciclos == 53);
    tramo();
    OK(!strcmp(anotado, "c1:22 c2:25 ") && r.cpu[1].ciclos == 75 && r.limite == 200);
    /* Si la principal se pasó dos ciclos, en el tramo que sigue, de ciclo y medio, no corre: no lo acorta, y el reloj vence ahí mismo */
    encender();
    reparto_reloj(&r, 0, 103u * 333333333333u / 2u);
    reparto_empezar(&r);
    de_mas[0] = 2;
    tramo();
    OK(!strcmp(anotado, "c1:25 c2:25 ") && r.base == 25u * 666666666666u && r.cpu[0].ciclos == 52 && !r.corrio && r.limite == 52);
    de_mas[0] = 0;
    tramo();
    OK(!strcmp(anotado, "r0:0 ") && r.limite == 101);
}

static void los_relojes(void)
{
    encender();
    reparto_reloj(&r, 0, 64000000000000u / 10);         /* 19.2 ciclos de la principal */
    reparto_reloj(&r, 2, 20u * 333333333333u);
    reparto_reloj(&r, 1, 20u * 333333333333u);
    reparto_empezar(&r);
    OK(r.limite == 19);
    tramo();
    /* La principal no llega al reloj, así que el tramo termina antes y todavía no vence */
    OK(!strcmp(anotado, "c1:9 c2:9 ") && r.base == 9u * 666666666666u);
    /* En el que sigue no le cabe ni un ciclo a nadie: vence sin que corra nada */
    OK(!r.corrio && r.limite == 19);
    tramo();
    OK(!strcmp(anotado, "r0:0 ") && r.limite == 20 && r.corrio);
    tramo();
    OK(!strcmp(anotado, "c1:1 c2:1 r2:0 r1:0 l4:1 ") && r.limite == 70);
    reparto_reloj(&r, 3, 21u * 333333333333u);
    reparto_sin_reloj(&r, 3);
    OK(r.primero < 0);
}

static void los_cambios(void)
{
    /* La principal pide uno en el acceso que termina en el ciclo 11: las otras corren hasta ahí y entonces se hace */
    encender();
    reparto_empezar(&r);
    reparto_acceso(&r, 11);
    reparto_linea(&r, 3, 1);
    reparto_linea(&r, 3, 0);
    reparto_linea(&r, 5, 1);
    OK(r.limite == 11);
    tramo();
    OK(!strcmp(anotado, "c1:5 c2:5 ") && r.base == 5u * 666666666666u && !r.corrio);
    tramo();
    OK(!strcmp(anotado, "l3:1 l3:0 l5:1 ") && r.base == 11u * 333333333333u && r.limite == 61);
    /* Y vuelve a correr desde ahí */
    tramo();
    OK(!strcmp(anotado, "c1:25 c2:25 ") && r.cpu[0].ciclos == 61 && r.cpu[1].ciclos == 30);

    /* Lo pide la 1, que corta el suyo: la principal ya corrió el tramo entero, y la 2 corre lo mismo que ella */
    encender();
    reparto_empezar(&r);
    pide_en = 10;
    tramo();
    OK(!strcmp(anotado, "c1:25 c2:10 a7:70 ") && r.base == 10u * 666666666666u && r.cpu[0].ciclos == 50 && r.limite == 70);
}

/* Un reloj que pone la CPU que corre le corta el tramo solo si queda antes que todos */
static void el_reloj_de_la_cpu(void)
{
    encender();
    reparto_empezar(&r);
    reparto_acceso(&r, 11);
    reparto_reloj_cpu(&r, 0, 20u * 333333333333u);
    OK(r.limite == 11);
    tramo();
    OK(!strcmp(anotado, "c1:5 c2:5 ") && r.limite == 20);
    reparto_acceso(&r, 12);
    reparto_reloj_cpu(&r, 1, 30u * 333333333333u);      /* hay otro antes: no corta */
    OK(r.limite == 20);
    tramo();
    OK(!strcmp(anotado, "c1:5 c2:5 r0:0 ") && r.limite == 30);
}

/* Los tramos cortos (el perfect_quantum de MAME) entran al atender algo y se van al atender algo pasado su plazo */
static void los_tramos_cortos(void)
{
    encender();
    reparto_empezar(&r);
    reparto_acceso(&r, 11);
    reparto_avisar(&r, 7, 70);
    reparto_perfecto(&r, 666666666666u, 20u * 333333333333u);    /* tramos de 2 ciclos hasta el ciclo 31 */
    tramo();
    OK(r.limite == 11);                 /* todavía no se atendió nada */
    tramo();
    OK(!strcmp(anotado, "a7:70 ") && r.limite == 13);
    reparto_reloj(&r, 0, 40u * 333333333333u);
    int cortos = 0;
    do {
        tramo();
        cortos++;
    } while (!strstr(anotado, "r0:0") && cortos < 100);
    OK(cortos > 10 && r.limite == 90);  /* de nuevo, el plazo de siempre */
}

/* Una parada deja pasar su tiempo y corre después de las otras; se nota desde el tramo que viene */
static void las_paradas(void)
{
    encender();
    reparto_empezar(&r);
    reparto_parar(&r, 1, 1);
    reparto_parar(&r, 1, 2);
    OK(reparto_parada(&r, 1, 1) && !r.cpu[1].parada);
    tramo();
    OK(!strcmp(anotado, "c1:25 c2:25 "));
    tramo();
    OK(!strcmp(anotado, "c2:25 ") && r.cpu[1].ciclos == 50);
    reparto_soltar(&r, 1, 1);
    tramo();
    OK(!strcmp(anotado, "c2:25 ") && r.cpu[1].ciclos == 75);
    reparto_soltar(&r, 1, 2);
    tramo();
    tramo();
    OK(!strcmp(anotado, "c1:25 c2:25 ") && r.cpu[1].ciclos == 125);
}

/* Las horas dan la vuelta a los 18.4 segundos, y no se nota */
static void mucho_despues(void)
{
    encender();
    reparto_empezar(&r);
    for (long i = 0; i < 60000L * 40; i++) {
        anotado[0] = 0;
        reparto_tramo(&r, &PLACA, NULL, r.limite);
    }
    OK(!strcmp(anotado, "c1:25 c2:25 ") && r.cpu[0].ciclos == 120000000u && r.cpu[1].ciclos == 60000000u && r.cpu[2].ciclos == 60000000u);
}

int main(void)
{
    los_plazos();
    los_relojes();
    los_cambios();
    el_reloj_de_la_cpu();
    los_tramos_cortos();
    las_paradas();
    mucho_despues();
    printf("%d comprobaciones, %d fallos\n", hechas, fallos);
    return fallos != 0;
}
