/* Pruebas del envoltorio de estados (estado.h) */
#include <stdio.h>
#include <string.h>

#include "estado.h"

static int fallos;
#define OK(c) do { if (!(c)) { printf("FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); fallos++; } } while (0)

#define TAM 4096
static uint8_t datos[TAM], vuelta[TAM], est[TAM + 64];

/* Empaqueta y desempaqueta los primeros n bytes de `datos` y comprueba que vuelven iguales */
static size_t ida_y_vuelta(size_t n)
{
    char err[128];
    size_t m = estado_empaquetar(est, sizeof est, 0x31u, 2u, 0x1234u, datos, n);
    OK(m > 0 && m <= estado_cota(n));
    memset(vuelta, 0xAA, sizeof vuelta);
    OK(!estado_desempaquetar(vuelta, n, est, m, 0x31u, 2u, 0x1234u, err, sizeof err));
    OK(!memcmp(vuelta, datos, n));
    OK(n == TAM || vuelta[n] == 0xAA);          /* no escribe de más */
    return m;
}

static void patrones(void)
{
    memset(datos, 0, sizeof datos);
    OK(ida_y_vuelta(TAM) < 64);                 /* todo ceros: casi nada */
    ida_y_vuelta(0);
    ida_y_vuelta(1);
    for (int i = 0; i < TAM; i++) datos[i] = (uint8_t)(i * 7 + 1);
    ida_y_vuelta(TAM);
    /* rachas de todas las longitudes alrededor del mínimo, al principio, en medio y al final */
    for (int largo = 1; largo <= 40; largo++) {
        for (int i = 0; i < TAM; i++) datos[i] = 1;
        memset(datos, 0, (size_t)largo);
        memset(datos + 100, 0, (size_t)largo);
        memset(datos + 300 - largo, 0, (size_t)largo);
        ida_y_vuelta(300);
    }
    /* el peor caso de crecimiento: tramos de un byte entre rachas justas */
    memset(datos, 0, sizeof datos);
    for (int i = 0; i < TAM; i += 17) datos[i] = 1;
    ida_y_vuelta(TAM);
}

/* Cada cosa que no cuadra se rechaza */
static void rechazos(void)
{
    char err[128];
    for (int i = 0; i < 200; i++) datos[i] = (uint8_t)(i % 30);
    size_t m = estado_empaquetar(est, sizeof est, 0x31u, 2u, 0x1234u, datos, 200);
    OK(!estado_empaquetar(est, estado_cota(200) - 1, 0x31u, 2u, 0x1234u, datos, 200));
    m = estado_empaquetar(est, sizeof est, 0x31u, 2u, 0x1234u, datos, 200);
#define RECHAZA(n_, tam_, magia_, ver_, crc_) OK(estado_desempaquetar(vuelta, n_, est, tam_, magia_, ver_, crc_, err, sizeof err) == 1)
    RECHAZA(200, m, 0x32u, 2u, 0x1234u);
    RECHAZA(200, m, 0x31u, 3u, 0x1234u);
    RECHAZA(201, m, 0x31u, 2u, 0x1234u);
    RECHAZA(200, m, 0x31u, 2u, 0x1235u);
    RECHAZA(200, m - 1, 0x31u, 2u, 0x1234u);
    RECHAZA(200, 10, 0x31u, 2u, 0x1234u);
    est[m - 1] ^= 1;
    RECHAZA(200, m, 0x31u, 2u, 0x1234u);
}

int main(void)
{
    patrones();
    rechazos();
    if (fallos) { printf("estado: %d fallos\n", fallos); return 1; }
    printf("estado: ok\n");
    return 0;
}
