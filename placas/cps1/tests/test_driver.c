/*
 * El driver de CPS1 para la ventana común (frontal/arcade_juego.h), sin ventana y con las ROM de un juego: arranca, mete moneda y
 * Start, juega, guarda el estado, sigue, lo carga y comprueba que seguir da lo mismo (imagen, audio y estado). Lo compila la
 * prueba de cada juego con su driver.c y su tabla de sets.
 *
 *   test_driver CARPETA_DE_ROMS
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"
#include "crc32.h"
#include "../../comun/tests/driver_dips.h"

static int fallos;
#define OK(c) do { if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t audio_crc;
static size_t audio_muestras;

/* Los cuadros [desde, hasta): moneda en 600-602 (antes, algunos juegos siguen arrancando), un solo Start en 1000-1002 (los SF2
 * tardan en hacerle caso, y en sfzch un Start de más pone pausa) y desde el 1100 P1 camina a la derecha y pega, que así también
 * elige luchador */
static void correr(void *m, long desde, long hasta)
{
    static int16_t a[2 * 4096];
    for (long k = desde; k < hasta; k++) {
        ArcadeEntradas e;
        memset(&e, 0, sizeof e);
        e.monedas = k >= 600 && k < 603;
        if (k >= 1000 && k < 1003) e.jugador[0] |= ARCADE_START;
        if (k >= 1100) e.jugador[0] |= k % 200 < 90 ? ARCADE_DER : (k % 8 < 3 ? ARCADE_B1 : 0);
        arcade_juego.cuadro(m, &e);
        for (size_t n; (n = arcade_juego.audio(m, a, 4096)) > 0; audio_muestras += n) {
            static uint32_t par[2];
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

int main(int argc, char **argv)
{
    char err[1200] = "";
    if (argc != 2) { fprintf(stderr, "uso: test_driver CARPETA_DE_ROMS\n"); return 2; }
    void *m = arcade_juego.abrir(argv[1], arcade_juego.set, 0, err, sizeof err);
    if (!m) { printf("no se pudo abrir: %s\n", err); return 1; }
    arcade_juego.encender(m, NULL, 0);
    correr(m, 0, 100);
    const uint32_t portada = imagen_crc(m);
    correr(m, 100, 2400);
    OK(imagen_crc(m) != portada);

    size_t n0, n1, n2;
    uint8_t *antes = estado(m, &n0);
    audio_crc = 0;
    audio_muestras = 0;
    correr(m, 2400, 2700);
    const uint32_t img1 = imagen_crc(m), son1 = audio_crc;
    const size_t muestras1 = audio_muestras;
    uint8_t *despues = estado(m, &n1);
    OK(muestras1 > 200000);                     /* 300 cuadros son unas 241 000 muestras */

    OK(arcade_juego.estado_cargar(m, antes, n0, err, sizeof err) == 0);
    audio_crc = 0;
    audio_muestras = 0;
    correr(m, 2400, 2700);
    OK(imagen_crc(m) == img1);
    OK(audio_crc == son1 && audio_muestras == muestras1);
    uint8_t *otra = estado(m, &n2);
    OK(n2 == n1 && !memcmp(otra, despues, n1));
    free(otra);

    /* un estado truncado se rechaza y la placa sigue igual */
    OK(arcade_juego.estado_cargar(m, antes, n0 / 2, err, sizeof err) == 1 && err[0]);
    otra = estado(m, &n2);
    OK(n2 == n1 && !memcmp(otra, despues, n1));

    if (arcade_juego.servicio) {                /* el CPS Changer no tiene interruptor */
        /* reiniciar y cargar un estado no lo mueven: cada vez, conmutar de nuevo lo encuentra puesto */
        OK(arcade_juego.servicio(m) == 1);
        arcade_juego.reiniciar(m);
        OK(arcade_juego.servicio(m) == 0);
        OK(arcade_juego.servicio(m) == 1);
        OK(arcade_juego.estado_cargar(m, antes, n0, err, sizeof err) == 0);
        OK(arcade_juego.servicio(m) == 0);
    }
    OK(!arcade_juego.error(m));

    /* la EEPROM, en los que la tienen: el juego la ha llenado, reiniciar no la toca y vuelve al encender; sin nada guardado, borrada */
    static uint8_t nv[256], nv2[sizeof nv], borrada[sizeof nv];
    memset(borrada, 0xFF, sizeof borrada);
    const size_t nn = arcade_juego.nv(m, nv, sizeof nv);
    if (nn) {
        OK(memcmp(nv, borrada, nn));
        OK(arcade_juego.nv(m, nv2, nn - 1) == 0);
        arcade_juego.reiniciar(m);
        OK(arcade_juego.nv(m, nv2, sizeof nv2) == nn && !memcmp(nv, nv2, nn));
        nv[nn / 2] ^= 0x5A;
        arcade_juego.encender(m, nv, nn);
        OK(arcade_juego.nv(m, nv2, sizeof nv2) == nn && !memcmp(nv, nv2, nn));
        arcade_juego.encender(m, nv, nn - 1);
        OK(arcade_juego.nv(m, nv2, sizeof nv2) == nn && !memcmp(borrada, nv2, nn));
    }
    arcade_juego.encender(m, NULL, 0);
    correr(m, 0, 100);
    OK(imagen_crc(m) == portada);
    arcade_juego.reiniciar(m);
    correr(m, 0, 100);
    OK(imagen_crc(m) == portada);

    printf("estado: %u bytes\n", (unsigned)n0);
    free(antes);
    free(despues);
    free(otra);
    arcade_juego.cerrar(m);
    fallos += interruptores_mal(argv[1]);
    if (fallos) { printf("test_driver: %d fallos\n", fallos); return 1; }
    printf("test_driver: ok\n");
    return 0;
}
