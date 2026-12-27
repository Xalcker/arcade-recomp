/*
 * El driver de un juego con placa propia (su driver.c, para la ventana común: frontal/arcade_juego.h), sin ventana. Solo usa el
 * contrato, así que es la misma prueba para todos: la compilan arcade_placa_propia (placa_propia.cmake) y compuertas.py.
 *
 *   test_driver                    sin ROM: el contrato y que abrir sin ROM falle con su mensaje
 *   test_driver CARPETA [CUADROS]  arranca, mete moneda y Start, juega hasta CUADROS (2100), guarda el estado, sigue, lo carga y
 *                                  comprueba que seguir da lo mismo (imagen, audio y estado); que un estado dañado o de otro programa
 *                                  se rechaza, que lo que se conserva al apagar vuelve al encender y que el reinicio vuelve a arrancar.
 *                                  Y los interruptores DIP de cada set (driver_dips.h)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"
#include "crc32.h"
#include "driver_dips.h"
#include "roms.h"

static int fallos;
#define OK(c) do { if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t audio_crc;
static size_t audio_muestras;

/* Los cuadros [desde, hasta): moneda en 300-302 de cada 600 y Start en 330-332, y desde el 400 el jugador 1 camina a un lado y a
 * otro y usa los botones 1 y 2 */
static void correr(void *m, long desde, long hasta)
{
    static int16_t a[2 * 4096];
    for (long k = desde; k < hasta; k++) {
        ArcadeEntradas e;
        memset(&e, 0, sizeof e);
        e.monedas = k % 600 >= 300 && k % 600 < 303;
        if (k % 600 >= 330 && k % 600 < 333) e.jugador[0] |= ARCADE_START;
        if (k >= 400) {
            e.jugador[0] |= (k / 90) % 2 ? ARCADE_IZQ : ARCADE_DER;
            if (k % 48 < 6) e.jugador[0] |= ARCADE_B2;
            if (k % 8 < 4) e.jugador[0] |= ARCADE_B1;
        }
        arcade_juego.cuadro(m, &e);
        for (size_t n; (n = arcade_juego.audio(m, a, 4096)) > 0; audio_muestras += n) {
            uint32_t par[2];
            par[0] = audio_crc;
            par[1] = crc32_calcular(a, n * 2 * sizeof a[0]);
            audio_crc = crc32_calcular(par, sizeof par);
        }
    }
}

static uint32_t imagen_crc(void *m)
{
    const ArcadeMaquina *q = arcade_juego.sets->sets[0].maquina;
    return crc32_calcular(arcade_juego.imagen(m), (size_t)q->ancho * (size_t)q->alto * sizeof(uint32_t));
}

static uint8_t *estado(void *m, size_t *n)
{
    const size_t cabe = arcade_juego.estado_tam(m);
    uint8_t *b = malloc(cabe);
    *n = b ? arcade_juego.estado_guardar(m, b, cabe) : 0;
    OK(*n > 0);
    return b;
}

/* ¿Lleva el set algún archivo del programa de la CPU principal (la región 0) que el padre no? */
static int otro_programa(const ArcadeSet *s)
{
    const ArcadeSet *padre = &arcade_juego.sets->sets[0];
    for (int i = 0; i < s->n; i++) {
        int esta = s->trozos[i].region != 0;
        for (int j = 0; j < padre->n && !esta; j++) esta = padre->trozos[j].crc == s->trozos[i].crc;
        if (!esta) return 1;
    }
    return 0;
}

/* El estado de otro programa se rechaza. Se prueba con el primer clon que lo tenga distinto y esté en la carpeta */
static void estado_ajeno(const char *carpeta, const uint8_t *b, size_t n)
{
    char err[1200] = "";
    for (int i = 1; i < arcade_juego.sets->n; i++) {
        const ArcadeSet *s = &arcade_juego.sets->sets[i];
        void *clon = otro_programa(s) ? arcade_juego.abrir(carpeta, s->set, 0, err, sizeof err) : NULL;
        if (!clon) continue;
        arcade_juego.encender(clon, NULL, 0);
        OK(arcade_juego.estado_cargar(clon, b, n, err, sizeof err) == 1);
        arcade_juego.cerrar(clon);
        return;
    }
    printf("sin un clon con otro programa, no se prueba su estado\n");
}

int main(int argc, char **argv)
{
    char err[1200] = "";
    if (argc > 3) { fprintf(stderr, "uso: test_driver [CARPETA [CUADROS]]\n"); return 2; }
    OK(arcade_set(arcade_juego.sets, arcade_juego.set, err, sizeof err) != NULL);
    OK(arcade_juego.abrir("no_existe", arcade_juego.set, 0, err, sizeof err) == NULL && err[0]);
    if (argc < 2) {
        fallos += interruptores_mal("no_existe");
        printf("test_driver (sin ROM): %d fallos\n", fallos);
        return fallos != 0;
    }
    const long jugando = argc > 2 ? strtol(argv[2], NULL, 10) : 2100;
    void *m = arcade_juego.abrir(argv[1], arcade_juego.set, 0, err, sizeof err);
    if (!m) { printf("no se pudo abrir: %s\n", err); return 1; }
    arcade_juego.encender(m, NULL, 0);
    correr(m, 0, 100);
    const uint32_t portada = imagen_crc(m);
    correr(m, 100, jugando);
    OK(imagen_crc(m) != portada);

    size_t n0, n1, n2, n3;
    uint8_t *antes = estado(m, &n0);
    audio_crc = 0;
    audio_muestras = 0;
    correr(m, jugando, jugando + 300);
    const uint32_t img1 = imagen_crc(m), son1 = audio_crc;
    const size_t muestras1 = audio_muestras;
    uint8_t *despues = estado(m, &n1);
    const ArcadeMaquina *q = arcade_juego.sets->sets[0].maquina;
    OK((double)muestras1 > 0.9 * 300 * q->audio_hz / arcade_cuadros_por_segundo(q));

    OK(arcade_juego.estado_cargar(m, antes, n0, err, sizeof err) == 0);
    audio_crc = 0;
    audio_muestras = 0;
    correr(m, jugando, jugando + 300);
    uint8_t *otra = estado(m, &n2);
    OK(imagen_crc(m) == img1);
    OK(audio_crc == son1 && audio_muestras == muestras1);
    OK(n2 == n1 && despues && otra && !memcmp(despues, otra, n1));

    /* un estado dañado, truncado o de otro programa se rechaza sin tocar la placa */
    antes[n0 / 2] ^= 1;
    OK(arcade_juego.estado_cargar(m, antes, n0, err, sizeof err) == 1);
    antes[n0 / 2] ^= 1;
    OK(arcade_juego.estado_cargar(m, antes, n0 / 2, err, sizeof err) == 1);
    estado_ajeno(argv[1], antes, n0);
    uint8_t *intacto = estado(m, &n3);
    OK(n3 == n2 && intacto && !memcmp(intacto, otra, n2));

    /* la memoria que se conserva al apagar, si la hay, se guarda al salir y vuelve al encender */
    static uint8_t nv[65536], nv2[sizeof nv];
    const size_t nn = arcade_juego.nv(m, nv, sizeof nv);
    if (nn) {
        nv[nn * 3 / 4] ^= 0x5A;
        arcade_juego.encender(m, nv, nn);
        OK(arcade_juego.nv(m, nv2, sizeof nv2) == nn && !memcmp(nv, nv2, nn));
    }

    /* el reinicio vuelve a arrancar y el interruptor de prueba, si lo hay, conmuta */
    arcade_juego.reiniciar(m);
    correr(m, jugando + 300, jugando + 400);
    if (arcade_juego.servicio) {
        const int puesto = arcade_juego.servicio(m);
        OK(arcade_juego.servicio(m) == !puesto);
    }

    fallos += interruptores_mal(argv[1]);

    char linea[200] = "";
    if (arcade_juego.resumen) arcade_juego.resumen(m, linea, sizeof linea);
    printf("%s\n", linea);
    printf("test_driver: %s, %zu y %zu bytes de estado, %d fallos\n",
           arcade_juego.recompilado(m) ? "recompilado" : "intérprete", n0, n1, fallos);
    free(antes);
    free(despues);
    free(otra);
    free(intacto);
    arcade_juego.cerrar(m);
    return fallos != 0;
}
