/*
 * sscheck: comprueba los cuatro archivos del programa de ssriders (CRC-32 y SHA-1 de MAME), los
 * carga en el bus de la placa, hace el reset y corre unas instrucciones como humo.
 *
 *   sscheck <carpeta del set ssriders> [pasos]
 *
 * Los archivos no salen de tu equipo: solo se leen para calcular sus sumas.
 */
#include <stdio.h>
#include <stdlib.h>

#include "ss.h"
#include "ss_load.h"

static Ss placa;    /* 768 KB de ROM y 16 KB de RAM: static para no llenar la pila */

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "uso: sscheck <carpeta del set ssriders> [pasos]\n");
        return 2;
    }
    long pasos = argc > 2 ? strtol(argv[2], NULL, 10) : 2000;

    char err[256];
    if (ss_cargar_programa(&placa, argv[1], err, sizeof err) != 0) {
        fprintf(stderr, "FALLA: %s\n", err);
        return 1;
    }
    puts("programa: 4 archivos con CRC-32 y SHA-1 de MAME: OK");

    ss_reset(&placa);
    printf("reset: SSP=%08lX PC=%08lX\n", (unsigned long)placa.cpu.a[7], (unsigned long)placa.cpu.pc);
    if (placa.cpu.pc >= SS_ROM_SIZE) {
        fprintf(stderr, "FALLA: el PC inicial cae fuera de la ROM\n");
        return 1;
    }

    long n = 0;
    for (; n < pasos; n++) m68k_step(&placa);
    printf("%ld instrucciones: PC=%08lX ciclos=%llu accesos sin dispositivo=%u\n", n,
           (unsigned long)placa.cpu.pc, (unsigned long long)placa.cyc, placa.unmapped);
    return 0;
}
