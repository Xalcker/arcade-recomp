/*
 * El driver de X-Men para la ventana común (frontal/arcade_juego.h), sin ventana.
 *
 *   test_driver                      sin ROM: el contrato y que abrir sin ROM falle con su mensaje
 *   test_driver CARPETA_DE_ROMS      arranca, mete moneda y Start, juega, guarda el estado, sigue, lo carga y comprueba que
 *                                    seguir da lo mismo (imagen, audio y estado); y que la EEPROM se recupera al encender
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"
#include "crc32.h"

static int fallos;
#define OK(c) do { if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t audio_crc;
static size_t audio_muestras;

/* Los cuadros [desde, hasta): moneda en 300-302 de cada 600 y Start en 330-332, y desde el 400 P1 camina a un lado y a otro,
 * golpea y salta */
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
    return crc32_calcular(arcade_juego.imagen(m), (size_t)arcade_juego.ancho * arcade_juego.alto * sizeof(uint32_t));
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
    OK(arcade_juego.ancho == 304 && arcade_juego.alto == 224 && arcade_juego.botones == 3);
    OK(arcade_juego.cuadros_por_segundo > 59.18 && arcade_juego.cuadros_por_segundo < 59.19);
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
    correr(m, 100, 2100);                        /* la partida empieza hacia el cuadro 1600 */
    OK(imagen_crc(m) != portada);

    size_t n0, n1, n2;
    uint8_t *antes = estado(m, &n0);
    audio_crc = 0;
    audio_muestras = 0;
    correr(m, 2100, 2400);
    const uint32_t img1 = imagen_crc(m), son1 = audio_crc;
    const size_t muestras1 = audio_muestras;
    uint8_t *despues = estado(m, &n1);
    OK(muestras1 > 200000);                     /* 300 cuadros son unas 243 000 muestras */

    OK(arcade_juego.estado_cargar(m, antes, n0, err, sizeof err) == 0);
    audio_crc = 0;
    audio_muestras = 0;
    correr(m, 2100, 2400);
    uint8_t *otra = estado(m, &n2);
    OK(imagen_crc(m) == img1);
    OK(audio_crc == son1 && audio_muestras == muestras1);
    OK(n2 == n1 && despues && otra && !memcmp(despues, otra, n1));

    /* un estado dañado, truncado o de otro programa se rechaza sin tocar la placa */
    antes[n0 / 2] ^= 1;
    OK(arcade_juego.estado_cargar(m, antes, n0, err, sizeof err) == 1);
    antes[n0 / 2] ^= 1;
    OK(arcade_juego.estado_cargar(m, antes, n0 / 2, err, sizeof err) == 1);
    void *clon = arcade_juego.abrir(argv[1], "xmenj", 0, err, sizeof err);
    if (clon) {
        arcade_juego.encender(clon, NULL, 0);
        OK(arcade_juego.estado_cargar(clon, antes, n0, err, sizeof err) == 1);
        arcade_juego.cerrar(clon);
    } else {
        printf("sin el clon xmenj, no se prueba el estado de otro programa\n");
    }
    size_t n3;
    uint8_t *intacto = estado(m, &n3);
    OK(n3 == n2 && intacto && !memcmp(intacto, otra, n2));
    free(intacto);

    /* la EEPROM se guarda al salir y vuelve al encender */
    uint8_t nv[128], nv2[128];
    OK(arcade_juego.nv(m, nv, sizeof nv) == sizeof nv);
    nv[100] ^= 0x5A;
    arcade_juego.encender(m, nv, sizeof nv);
    OK(arcade_juego.nv(m, nv2, sizeof nv2) == sizeof nv2 && !memcmp(nv, nv2, sizeof nv));

    /* el reinicio vuelve a arrancar y el interruptor de prueba conmuta */
    arcade_juego.reiniciar(m);
    correr(m, 2400, 2500);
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
