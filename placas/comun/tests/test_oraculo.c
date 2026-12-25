/*
 * El volcado del oráculo (placas/comun/src/oraculo.h) con dos placas inventadas: la cabecera y las líneas salen de lo declarado,
 * y lo que no se declaró no se anota. Recibe una carpeta donde puede escribir.
 */
#include <stdio.h>
#include <string.h>

#include "oraculo.h"

static int fallos, hechas;
#define OK(c) do { hechas++; if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static int placa, otra;         /* solo cuenta su dirección */
static uint8_t ram[8] = { 1, 2, 3, 4, 5, 6, 7, 8 }, zram[4];
static char ruta[600], leido[8192];

static const char *leer(const char *r)
{
    FILE *f = fopen(r, "rb");
    const size_t n = f ? fread(leido, 1, sizeof leido - 1, f) : 0;
    if (f) fclose(f);
    leido[n] = 0;
    return leido;
}

/* Lo que hace una placa tras cada instrucción (oraculo.h) */
static void tras_instruccion(const void *g)
{
    if (oraculo_toca(g) && oraculo_cabe()) oraculo_muestra();
}

static const OraculoObserva OBSERVA[] = {
    { 'W', "main", 0x100000, 0x100003, 0 },
    { 'W', "main", 0x200000, 0x200001, 2 },
    { 'R', "main", 0x300000, 0x300001, 0 },
    { 'W', "audio", 0xF800, 0xF801, 0 },
};

static OraculoForma forma_de_prueba(void)
{
    OraculoForma f = { .juego = "prueba", .set = "pruebaj", .nivel = 4, .vector = 0x1234, .nota = "una nota", .entrada = "moneda",
                       .observa = OBSERVA, .n_observa = 4 };
    oraculo_region(&f, "ram", "main", 0x100000, sizeof ram, ram, 1);
    oraculo_region(&f, "zram", "audio", 0x8000, sizeof zram, zram, 0);
    return f;
}

static void volcado(void)
{
    OraculoForma f = forma_de_prueba();
    OK(!oraculo_activo);
    OK(oraculo_abrir(ruta, &f, &placa, 0) == 0 && oraculo_activo);

    oraculo_escritura(&placa, 0x100000, 0xABCD, 0xFFFF);    /* antes del primer cuadro: cuadro 0 */
    oraculo_escritura(&placa, 0x100002, 0xAB00, 0xFF00);    /* un byte par y uno impar */
    oraculo_escritura(&placa, 0x100002, 0x00CD, 0x00FF);
    oraculo_escritura(&placa, 0x100004, 0x1111, 0xFFFF);    /* no está declarada */
    oraculo_lectura(&placa, 0x100000, 0x2222, 2);           /* las lecturas de ahí, tampoco */
    oraculo_escritura(&otra, 0x100000, 0x3333, 0xFFFF);     /* la otra placa no escribe */

    oraculo_irq(&placa, 2);                                 /* esa IRQ no marca el cuadro */
    tras_instruccion(&placa);
    oraculo_irq(&otra, 4);
    tras_instruccion(&otra);
    tras_instruccion(&placa);
    oraculo_irq(&placa, 4);
    tras_instruccion(&otra);
    tras_instruccion(&placa);                               /* cuadro 1 */
    tras_instruccion(&placa);                               /* una muestra por entrada */

    oraculo_lectura(&placa, 0xFF300001, 0x4466, 1);         /* 24 bits de dirección */
    oraculo_lectura(&placa, 0x300000, 0x4466, 2);
    for (int i = 0; i < 4; i++) oraculo_escritura(&placa, 0x200000, (uint16_t)i, 0xFFFF);       /* primeras 2 */
    oraculo_audio(&placa, 0xF801, 0x7F);
    oraculo_audio(&placa, 0xF802, 0x7F);
    ram[0] = 9;
    oraculo_irq(&placa, 4);
    tras_instruccion(&placa);                               /* cuadro 2 */
    OK(!oraculo_hecho());
    oraculo_cerrar(7);
    OK(!oraculo_activo);
    oraculo_cerrar(8);                                      /* ya estaba cerrado */

    OK(!strcmp(leer(ruta),
        "# oraculo 1\n# juego prueba\n# set pruebaj\n# emisor recomp pruebarun\n# irq main 001234\n# hash adler32\n"
        "# region ram main 100000 8\n# region zram audio 8000 4\n# nota una nota\n# entrada moneda\n"
        "# observa W main 100000 100003\n# observa W main 200000 200001 primeras 2\n# observa R main 300000 300001\n"
        "# observa W audio f800 f801\n"
        "W 0 main 100000 abcd\nW 0 main 100002 ab\nW 0 main 100003 cd\n"
        "H 1 00800025 00040001\n"
        "R 1 main 300001 66\nR 1 main 300000 4466\nW 1 main 200000 0000\nW 1 main 200000 0001\nW 1 audio f801 7f\n"
        "H 2 00c0002d 00040001\n"
        "# fin cuadros 2 fotogramas 7\n"));
    ram[0] = 1;
}

/* Con un máximo, el volcado queda hecho en la entrada siguiente a la última: así los sucesos del último cuadro están enteros */
static void maximo(const char *carpeta)
{
    OraculoForma f = forma_de_prueba();
    char bin[700];
    f.programa = "otro";
    f.sin_vector = 1;
    f.nota = f.entrada = NULL;
    f.n_observa = 1;
    zram[0] = 0x55;                                         /* si se colara en los binarios, se vería */
    OK(oraculo_abrir(ruta, &f, &placa, 2) == 0);
    oraculo_binarios(carpeta);
    for (int i = 0; i < 3; i++) {
        OK(!oraculo_hecho() && oraculo_anota(&placa) && !oraculo_anota(&otra));
        oraculo_irq(&placa, 4);
        tras_instruccion(&placa);
        oraculo_escritura(&placa, 0x100000, (uint16_t)i, 0xFFFF);
    }
    OK(oraculo_hecho() && !oraculo_anota(&placa));
    oraculo_cerrar(3);
    oraculo_binarios(NULL);
    leer(ruta);
    OK(strstr(leido, "# emisor recomp otro\n# hash") != NULL);
    OK(strstr(leido, "W 2 main 100000 0001\n# fin cuadros 2 fotogramas 3\n") != NULL);
    OK(!strstr(leido, "nota") && !strstr(leido, "audio f800"));
    /* los binarios llevan solo las regiones que lo piden */
    snprintf(bin, sizeof bin, "%s/cuadro_00002.bin", carpeta);
    OK(!memcmp(leer(bin), ram, sizeof ram) && leido[sizeof ram] == 0);
    snprintf(bin, sizeof bin, "%s/cuadro_00003.bin", carpeta);
    OK(leer(bin)[0] == 0);
    zram[0] = 0;
}

/* Una CPU principal de 16 bits de dirección, como el Z80: 4 cifras en todo, y escrituras de un byte */
static void de_16_bits(void)
{
    static const OraculoObserva OBS[] = { { 'W', "main", 0x5000, 0x5001, 0 }, { 'R', "main", 0x5040, 0x5040, 0 } };
    OraculoForma f = { .juego = "prueba", .set = "prueba", .de_16_bits = 1, .nivel = 1, .vector = 0x38, .observa = OBS, .n_observa = 2 };
    oraculo_region(&f, "ram", "main", 0x4000, sizeof ram, ram, 0);
    OK(oraculo_abrir(ruta, &f, &placa, 0) == 0);
    oraculo_escritura8(&placa, 0x5001, 0xAB);
    oraculo_escritura8(&placa, 0x5002, 0xAB);
    oraculo_escritura8(&otra, 0x5001, 0xAB);
    oraculo_lectura(&placa, 0x5040, 0xCD, 1);
    oraculo_irq(&placa, 1);
    tras_instruccion(&placa);
    oraculo_cerrar(1);
    OK(!strcmp(leer(ruta),
        "# oraculo 1\n# juego prueba\n# set prueba\n# emisor recomp pruebarun\n# irq main 0038\n# hash adler32\n"
        "# region ram main 4000 8\n# observa W main 5000 5001\n# observa R main 5040 5040\n"
        "W 0 main 5001 ab\nR 0 main 5040 cd\nH 1 00800025\n# fin cuadros 1 fotogramas 1\n"));
}

static void limites(const char *carpeta)
{
    OraculoForma f = forma_de_prueba();
    char mal[700];
    snprintf(mal, sizeof mal, "%s/no_existe/x.txt", carpeta);
    OK(oraculo_abrir(mal, &f, &placa, 0) != 0 && !oraculo_activo);
    f.n_observa = ORACULO_OBSERVA + 1;
    OK(oraculo_abrir(ruta, &f, &placa, 0) != 0 && !oraculo_activo);
    f = forma_de_prueba();
    while (f.n_regiones < ORACULO_REGIONES) oraculo_region(&f, "x", "main", 0, 1, ram, 0);
    OK(oraculo_abrir(ruta, &f, &placa, 0) == 0);
    oraculo_cerrar(0);
    for (int i = 0; i < 3; i++) oraculo_region(&f, "x", "main", 0, 1, ram, 0);      /* las que no caben no se pierden en silencio */
    OK(oraculo_abrir(ruta, &f, &placa, 0) != 0 && !oraculo_activo);
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    snprintf(ruta, sizeof ruta, "%s/volcado.txt", argv[1]);
    volcado();
    de_16_bits();
    maximo(argv[1]);
    limites(argv[1]);
    printf("%d comprobaciones, %d fallos\n", hechas, fallos);
    return fallos != 0;
}
