/*
 * Pruebas de la EEPROM ER5911 común (nucleos/er5911), sin ROM de ningún juego: el protocolo de las tres líneas (CS, CLK y DI)
 * con lo que el juego manda por el puerto, comando a comando.
 *
 *   clang -std=c99 -Wall -Wextra -o test_er5911 test_er5911.c eeprom_er5911.c && ./test_er5911
 */
#include <stdio.h>

#include "eeprom_er5911.h"

static Er5911 e;
static uint64_t t;      /* el «ciclo» de las líneas: cada cambio llega en uno nuevo */

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

static void cs(int v) { er5911_cs(&e, v, ++t); }
static void pulso(int di) { er5911_di(&e, di); er5911_clk(&e, 1, ++t); er5911_clk(&e, 0, ++t); }

/* CS arriba, y el bit de inicio en un ciclo posterior al de la subida de CS */
static void inicio(void) { cs(0); cs(1); t += 2; pulso(1); }

/* Los bits de comando: dos de operación y los de dirección (nueve; en la 93C46, siete), el más alto primero */
static int bits_dir = 9;
static void comando(unsigned op, unsigned dir)
{
    unsigned v = (op << bits_dir) | (dir & ((1u << bits_dir) - 1u));
    for (int b = bits_dir + 1; b >= 0; b--) pulso((int)((v >> b) & 1u));
}

static int leer(unsigned dir)
{
    inicio();
    comando(2, dir);
    CHECK(er5911_do(&e) == 0, "tras el comando READ, DO vale 0 (el bit ficticio)");
    int v = 0;
    for (int i = 0; i < 8; i++) {
        pulso(1);                       /* DI en 1 mientras se lee */
        v = (v << 1) | er5911_do(&e);
    }
    cs(0);
    return v;
}

static void escribir(unsigned dir, unsigned valor)
{
    inicio();
    comando(1, dir);
    for (int b = 7; b >= 0; b--) pulso((int)((valor >> b) & 1u));
    cs(0);
}

static void ewen(void) { inicio(); comando(0, 0x180); cs(0); }
static void ewds(void) { inicio(); comando(0, 0x000); cs(0); }
static void eral(void) { inicio(); comando(0, 0x100); cs(0); }

static void arrancar(void)
{
    uint8_t imagen[ER5911_CELDAS];
    for (int i = 0; i < ER5911_CELDAS; i++) imagen[i] = (uint8_t)(i ^ 0x5A);
    er5911_init(&e, imagen);
    t = 0;
}

/* Espera a que la 93C46 acabe de grabar y devuelve cuántos ciclos estuvo ocupada, contados desde el último bit que recibió (el que
 * empieza a grabar, que fue dos ciclos antes de que bajara CS) */
static uint64_t ocupada(void)
{
    const uint64_t desde = t - 2;
    cs(1);
    while (!er5911_do_93c46(&e, t)) t++;
    const uint64_t n = t - desde;
    cs(0);
    return n;
}

/* La 93C46 de 8 bits, en una placa de 12 MHz */
static void probar_93c46(void)
{
    uint8_t imagen[ER5911_CELDAS];
    for (int i = 0; i < ER5911_CELDAS; i++) imagen[i] = (uint8_t)(i ^ 0x5A);
    er5911_init_93c46(&e, imagen, 12000);
    t = 0;
    bits_dir = 7;
    CHECK(er5911_do_93c46(&e, t) == 1, "93C46: en reposo, DO vale 1");
    CHECK(leer(0) == 0x5A && leer(127) == (127 ^ 0x5A), "93C46: READ con siete bits de dirección");

    escribir(3, 0xA5);
    CHECK(leer(3) == (3 ^ 0x5A), "93C46: arranca bloqueada");
    inicio(); comando(0, 0x60); cs(0);                      /* EWEN */
    escribir(3, 0xA5);
    CHECK(e.datos[3] == 0xA5, "93C46: WRITE");
    CHECK(ocupada() == 21000, "93C46: WRITE tarda 1750 microsegundos");
    CHECK(leer(3) == 0xA5 && leer(2) == (2 ^ 0x5A), "93C46: y solo cambia esa celda");

    /* Mientras graba, no atiende */
    escribir(4, 0x11);
    escribir(5, 0x22);
    CHECK(e.datos[4] == 0x11 && e.datos[5] == (5 ^ 0x5A), "93C46: lo que llega mientras graba se pierde");
    t += 21000;

    inicio(); comando(3, 3); cs(0);
    CHECK(e.datos[3] == 0xFF && e.datos[4] == 0x11 && e.n_op[6] == 1, "93C46: la operación 11 borra una celda");
    CHECK(ocupada() == 12000, "93C46: ERASE tarda 1000 microsegundos");

    inicio(); comando(0, 0x20);                             /* WRAL */
    for (int b = 7; b >= 0; b--) pulso(0x3C >> b & 1);
    cs(0);
    CHECK(e.datos[3] == 0x3C && e.datos[4] == 0x10 && e.datos[0] == 0x18, "93C46: WRAL graba en todas sobre lo que hay");
    CHECK(ocupada() == 96000, "93C46: WRAL tarda 8000 microsegundos");

    inicio(); comando(0, 0x40); cs(0);                      /* ERAL */
    CHECK(e.datos[0] == 0xFF && e.datos[127] == 0xFF, "93C46: ERAL borra todo");
    CHECK(ocupada() == 96000, "93C46: ERAL tarda 8000 microsegundos");

    inicio(); comando(0, 0x00); cs(0);                      /* EWDS */
    inicio(); comando(3, 9); cs(0);
    escribir(9, 0);
    inicio(); comando(0, 0x20);
    for (int b = 7; b >= 0; b--) pulso(0);
    cs(0);
    CHECK(leer(9) == 0xFF, "93C46: bloqueada, ni ERASE, ni WRITE ni WRAL cambian nada");
    bits_dir = 9;
}

int main(void)
{
    /* El estado en reposo */
    arrancar();
    CHECK(er5911_do(&e) == 1 && er5911_rdy(&e) == 1, "en reposo, DO y RDY valen 1");

    /* READ de varias celdas, la última incluida */
    CHECK(leer(0) == 0x5A && leer(5) == (5 ^ 0x5A) && leer(127) == (127 ^ 0x5A), "READ de las celdas 0, 5 y 127");
    CHECK(e.n_op[0] == 3, "tres operaciones READ contadas");

    /* Sin EWEN no se escribe: la EEPROM arranca bloqueada */
    escribir(3, 0xA5);
    CHECK(leer(3) == (3 ^ 0x5A), "WRITE sin EWEN: no se graba");

    /* EWEN y WRITE: se graba, y solo esa celda */
    ewen();
    escribir(3, 0xA5);
    CHECK(leer(3) == 0xA5 && leer(2) == (2 ^ 0x5A) && leer(4) == (4 ^ 0x5A), "EWEN y WRITE: la celda 3 vale A5 y las de al lado, igual");
    escribir(127, 0x00);
    CHECK(leer(127) == 0x00, "la última celda también se escribe");

    /* EWDS vuelve a bloquear */
    ewds();
    escribir(3, 0x11);
    CHECK(leer(3) == 0xA5, "WRITE tras EWDS: no se graba");

    /* ERAL: solo desbloqueada */
    eral();
    CHECK(leer(3) == 0xA5 && leer(10) == (10 ^ 0x5A), "ERAL bloqueada: no borra");
    ewen();
    eral();
    CHECK(leer(3) == 0xFF && leer(10) == 0xFF && leer(127) == 0xFF, "ERAL desbloqueada: todo vale FF");

    /* El reinicio de la placa bloquea otra vez, sin tocar los datos */
    ewen();
    escribir(9, 0x42);
    CHECK(leer(9) == 0x42, "con EWEN, WRITE");
    er5911_reset(&e);
    escribir(9, 0x99);
    CHECK(leer(9) == 0x42, "tras el reinicio la EEPROM está bloqueada y conserva los datos");

    /* El bit de inicio en el mismo ciclo que la subida de CS no cuenta */
    arrancar();
    cs(0);
    cs(1);
    er5911_di(&e, 1);
    er5911_clk(&e, 1, t);               /* el mismo ciclo que la subida de CS */
    er5911_clk(&e, 0, ++t);
    comando(2, 7);                       /* sin bit de inicio válido, esto no es un comando */
    CHECK(er5911_do(&e) == 1, "sin bit de inicio válido no hay READ (DO sigue en 1)");
    cs(0);
    CHECK(leer(7) == (7 ^ 0x5A), "y después un comando bien hecho funciona");

    /* CS que baja a mitad de un comando: vuelve a la espera */
    inicio();
    pulso(1); pulso(0); pulso(1);        /* tres bits de un comando */
    cs(0);
    CHECK(leer(1) == (1 ^ 0x5A), "un CS que baja a mitad de comando lo descarta");

    /* La placa que mide la escritura interna se entera de que empieza */
    ewen();
    inicio(); comando(1, 4);
    for (int i = 7; i >= 0; i--) { CHECK(!er5911_escribiendo(&e), "todavía no llegó el dato entero"); pulso((0x33 >> i) & 1); }
    CHECK(er5911_escribiendo(&e), "con el último bit empieza la escritura");
    cs(0);
    CHECK(!er5911_escribiendo(&e) && leer(4) == 0x33, "y al bajar CS ya no");

    /* Imagen nula: borrada */
    er5911_init(&e, NULL);
    t = 0;
    CHECK(leer(0) == 0xFF && leer(100) == 0xFF, "sin imagen, todas las celdas valen FF");

    probar_93c46();

    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
