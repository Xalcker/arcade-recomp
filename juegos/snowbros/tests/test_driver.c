/*
 * El driver de Snow Bros para la ventana común (frontal/arcade_juego.h), sin ventana.
 *
 *   test_driver                      sin ROM: el contrato y que abrir sin ROM falle con su mensaje
 *   test_driver CARPETA_DE_ROMS      arranca, mete moneda y Start, juega, guarda el estado, sigue, lo carga y comprueba que
 *                                    seguir da lo mismo (imagen, audio y estado)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"
#include "crc32.h"
#include "snowbros_load.h"

static int fallos;
#define OK(c) do { if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t audio_crc;
static size_t audio_muestras;

/* Los cuadros [desde, hasta): moneda en 300-302, Start en 330-332 y desde el 400 P1 camina de un lado al otro, salta y dispara */
static void correr(void *m, long desde, long hasta)
{
    static int16_t a[2 * 4096];
    for (long k = desde; k < hasta; k++) {
        ArcadeEntradas e;
        memset(&e, 0, sizeof e);
        e.monedas = k >= 300 && k < 303;
        if (k >= 330 && k < 333) e.jugador[0] |= ARCADE_START;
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
    return crc32_calcular(arcade_juego.imagen(m),
                          (size_t)snowbros_maquina.ancho * (size_t)snowbros_maquina.alto * sizeof(uint32_t));
}

static uint8_t *estado(void *m, size_t *n)
{
    const size_t cabe = arcade_juego.estado_tam(m);
    uint8_t *b = malloc(cabe);
    *n = b ? arcade_juego.estado_guardar(m, b, cabe) : 0;
    OK(*n > 0);
    return b;
}

int main(int argc, char **argv)
{
    char err[1200] = "";
    if (argc > 2) { fprintf(stderr, "uso: test_driver [CARPETA_DE_ROMS]\n"); return 2; }
    OK(arcade_juego.sets == &snowbros_roms && arcade_set(arcade_juego.sets, arcade_juego.set, err, sizeof err) != NULL);
    OK(arcade_juego.abrir("no_existe", arcade_juego.set, 0, err, sizeof err) == NULL && err[0]);
    if (argc < 2) {
        printf("test_driver (sin ROM): %d fallos\n", fallos);
        return fallos != 0;
    }
    void *m = arcade_juego.abrir(argv[1], arcade_juego.set, 0, err, sizeof err);
    if (!m) { printf("no se pudo abrir: %s\n", err); return 1; }
    arcade_juego.encender(m, NULL, 0);
    correr(m, 0, 100);
    const uint32_t portada = imagen_crc(m);
    correr(m, 100, 1500);
    OK(imagen_crc(m) != portada);

    size_t n0, n1, n2;
    uint8_t *antes = estado(m, &n0);
    audio_crc = 0;
    audio_muestras = 0;
    correr(m, 1500, 1800);
    const uint32_t img1 = imagen_crc(m), son1 = audio_crc;
    const size_t muestras1 = audio_muestras;
    uint8_t *despues = estado(m, &n1);
    OK(muestras1 > 200000);                     /* 300 cuadros son unas 250 000 muestras */

    OK(arcade_juego.estado_cargar(m, antes, n0, err, sizeof err) == 0);
    audio_crc = 0;
    audio_muestras = 0;
    correr(m, 1500, 1800);
    uint8_t *otra = estado(m, &n2);
    OK(imagen_crc(m) == img1);
    OK(audio_crc == son1 && audio_muestras == muestras1);
    OK(n2 == n1 && despues && otra && !memcmp(despues, otra, n1));

    /* el reinicio vuelve a arrancar y el interruptor de prueba conmuta */
    arcade_juego.reiniciar(m);
    correr(m, 1800, 1900);
    OK(arcade_juego.servicio(m) == 1);
    OK(arcade_juego.servicio(m) == 0);

    char linea[200] = "";
    arcade_juego.resumen(m, linea, sizeof linea);
    OK(!strcmp(linea, "reinicios por watchdog: 0"));

    printf("test_driver: %s, %zu y %zu bytes de estado, %d fallos\n",
           arcade_juego.recompilado(m) ? "recompilado" : "intérprete", n0, n1, fallos);
    free(antes);
    free(despues);
    free(otra);
    arcade_juego.cerrar(m);
    return fallos != 0;
}
