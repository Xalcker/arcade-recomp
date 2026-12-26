/*
 * Los ajustes de la EEPROM (ver simpsons_ajustes.h). Lo que hay en ella, leído del programa (banco 2F: la lee en 6915, la escribe en 68F1,
 * la suma en 6A91 y los valores de fábrica están en 7D36) y comprobado con su modo de prueba:
 *
 *   00-67   relleno: su autoprueba escribe «byte = dirección»
 *   68      0; el juego no lo muestra
 *   69      las monedas por crédito, un número de la tabla de E3EB
 *   6A-6B   0
 *   6C-72   los demás ajustes (abajo)
 *   73-7D   relleno
 *   7E-7F   la suma de 00-7D, en 16 bits
 */
#include <string.h>

#include "simpsons_ajustes.h"

#define SUMA 0x7E

static const char *const NO_SI[] = { "No", "Sí" };
static const char *const DIFICULTAD[] = { "Fácil", "Normal", "Difícil", "Muy difícil" };
static const char *const JUGADORES[] = {
    "1 jugador", "2 jugadores", "3 jugadores", "4 jugadores", "5 jugadores", "6 jugadores", "7 jugadores"
};
static const char *const MONEDAS[] = {
    "1 mon = 1 créd", "1 mon = 2 créd", "1 mon = 3 créd", "1 mon = 4 créd", "1 mon = 5 créd", "1 mon = 6 créd", "1 mon = 7 créd",
    "2 mon = 1 créd", "2 mon = 3 créd", "2 mon = 5 créd", "3 mon = 1 créd", "3 mon = 2 créd", "3 mon = 4 créd", "4 mon = 1 créd",
    "4 mon = 3 créd", "4 mon = 5 créd"
};
static const char *const PREMIUM[] = { "No", "+1 mon", "+2 mon", "+3 mon", "+4 mon", "+5 mon" };
static const char *const SONIDO[] = { "Mono", "Estéreo" };
static const char *const START[] = { "Sin botones", "Con botones" };

#define AJUSTE(clave, nombre, valores, donde) { clave, nombre, valores, sizeof valores / sizeof valores[0], donde }
const SimpsonsAjuste simpsons_ajuste[SI_AJUSTES] = {
    AJUSTE("dificultad", "Dificultad", DIFICULTAD, 0x6C),
    AJUSTE("jugadores", "Jugadores", JUGADORES, 0x6D),
    AJUSTE("monedas", "Monedas", MONEDAS, 0x69),
    AJUSTE("inicio_premium", "Inicio premium", PREMIUM, 0x72),
    AJUSTE("sonido_atraccion", "Sonido en atracción", NO_SI, 0x6E),
    AJUSTE("pantalla_volteada", "Pantalla volteada", NO_SI, 0x6F),
    AJUSTE("salida_sonido", "Salida de sonido", SONIDO, 0x71),
    AJUSTE("boton_start", "Botón Start", START, 0x70),
};

int simpsons_ajuste_leer(const u8 *nv, int i)
{
    const SimpsonsAjuste *a = &simpsons_ajuste[i];
    return nv[a->donde] < a->n ? nv[a->donde] : a->n - 1;
}

void simpsons_ajuste_poner(u8 *nv, int i, int valor)
{
    const SimpsonsAjuste *a = &simpsons_ajuste[i];
    unsigned suma = 0;
    nv[a->donde] = (u8)(valor < 0 ? 0 : valor < a->n ? valor : a->n - 1);
    for (int b = 0; b < SUMA; b++) suma += nv[b];
    nv[SUMA] = (u8)(suma >> 8);
    nv[SUMA + 1] = (u8)suma;
}

int simpsons_nv_vale(const u8 *nv)
{
    unsigned i = 0;
    while (i < SI_NV_TAM && nv[i] == 0xFF) i++;
    return i < SI_NV_TAM;
}
