/*
 * sscheck: comprueba los cuatro archivos del programa de ssriders (CRC-32 y SHA-1 de MAME), los
 * carga en el bus de la placa, hace el reset y corre cuadros del arcade. Al final imprime lo que
 * midió el criterio de F2: lecturas desconocidas de la protección, reinicios del watchdog, IRQ y
 * el contenido de la EEPROM.
 *
 *   sscheck <carpeta del set ssriders> [cuadros]     (por defecto, 600 cuadros, unos 10 s de juego)
 *
 * Los archivos no salen de tu equipo: solo se leen para calcular sus sumas y cargarse en memoria.
 */
#include <stdio.h>
#include <stdlib.h>

#include "ss.h"
#include "ss_io.h"
#include "ss_load.h"
#include "ss_placa.h"

/* Contador de créditos del juego: lo sube cada moneda (medido en F2; ver docs/PLAN.md) */
#define SS_CREDITOS_RAM 0x104044u

static Ss placa;    /* 768 KB de ROM y otros tantos de memoria de dispositivos: static para no llenar la pila */

static void imprime_eeprom(const Ss *g)
{
    printf("EEPROM (128 bytes, tras la corrida):\n");
    for (int i = 0; i < ER5911_CELDAS; i += 16) {
        printf("  %02X: ", i);
        for (int j = 0; j < 16; j++) printf("%02X ", g->eeprom.datos[i + j]);
        printf("\n");
    }
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "uso: sscheck <carpeta del set ssriders> [cuadros]\n");
        return 2;
    }
    long cuadros = argc > 2 ? strtol(argv[2], NULL, 10) : 600;

    char err[256];
    if (ss_cargar_programa(&placa, argv[1], err, sizeof err) != 0) {
        fprintf(stderr, "FALLA: %s\n", err);
        return 1;
    }
    puts("programa: 4 archivos con CRC-32 y SHA-1 de MAME: OK");
    if (ss_cargar_sonido(&placa, argv[1], err, sizeof err) != 0) {
        fprintf(stderr, "FALLA: %s\n", err);
        return 1;
    }
    puts("sonido: 064e01.2f con CRC-32 y SHA-1 de MAME: OK");

    u8 eeprom[128];              /* la imagen de fábrica sale de tu ROM (ss_load.c): sin ella, el juego no arranca */
    if (ss_eeprom_de_fabrica(&placa, eeprom) != 0) {
        fprintf(stderr, "FALLA: la ROM no tiene la imagen de fábrica de la EEPROM esperada (otra revisión)\n");
        return 1;
    }
    puts("EEPROM: imagen de fábrica calculada desde la ROM");
    ss_encender(&placa, eeprom);
    printf("encendido: SSP=%08lX PC=%08lX\n", (unsigned long)placa.cpu.a[7], (unsigned long)placa.cpu.pc);
    if (placa.cpu.pc >= SS_ROM_SIZE) {
        fprintf(stderr, "FALLA: el PC inicial cae fuera de la ROM\n");
        return 1;
    }

    for (long k = 0; k < cuadros; k++) ss_cuadro(&placa);

    printf("%lu cuadros, %llu ciclos (%.2f s de juego a 16 MHz); PC=%08lX\n", (unsigned long)placa.cuadros,
           (unsigned long long)placa.cyc, (double)placa.cyc / 16000000.0, (unsigned long)placa.cpu.pc);
    printf("IRQ 4 emitidas: %lu, reconocidas: %lu; escrituras a 0x1D00 del K052109: %lu",
           (unsigned long)placa.est_irq, (unsigned long)placa.est_irq_ack, (unsigned long)placa.est_irq_reg_w);
    if (placa.est_irq_reg_w)
        printf(" (última: PC=%06lX valor=%02lX)", (unsigned long)placa.irq_reg_pc, (unsigned long)placa.irq_reg_val);
    printf("\n");
    printf("watchdog: toques %lu, reinicios %lu\n", (unsigned long)placa.est_wd_toques,
           (unsigned long)placa.est_wd_reset);
    printf("protección 0x1C0800: lecturas %lu, desconocidas %lu", (unsigned long)placa.est_prot_lecturas,
           (unsigned long)placa.est_prot_desconocida);
    if (placa.est_prot_desconocida)
        printf(" (última: PC=%08lX comando=%04lX)", (unsigned long)placa.prot_pc, (unsigned long)placa.prot_cmd);
    printf("\nprioridad de sprites (0x1C0802, F4): %lu escrituras\n", (unsigned long)placa.est_prot_prio);
    printf("sonido del 68000 (0x5C0600-0x5C0605): %lu accesos; IRQ del Z80 pedidas %lu, aceptadas %lu\n",
           (unsigned long)placa.est_sonido, (unsigned long)placa.est_z80_irq, (unsigned long)placa.est_z80_irq_acep);
    printf("Z80: PC=%04X, %llu T; NMI pendientes %lu; latch leída %lu veces, estado escrito %lu veces; "
           "YM2151 %lu accesos; sin dispositivo %lu (última %04X)\n",
           (unsigned)placa.z80.pc, (unsigned long long)(placa.zreloj / 2), (unsigned long)placa.est_z80_nmi,
           (unsigned long)placa.est_z80_latch, (unsigned long)placa.est_z80_estado, (unsigned long)placa.est_z80_ym,
           (unsigned long)placa.est_z80_sin_dispositivo, (unsigned)placa.z80_ult_sin_dispositivo);
    printf("E/S sin lógica (F4/F5): %lu accesos; sin dispositivo: %u (última en %06lX)\n",
           (unsigned long)placa.est_sin_logica, placa.unmapped, (unsigned long)placa.ult_sin_dispositivo);
    printf("EEPROM: READ %lu, WRITE %lu, EWEN %lu, EWDS %lu, ERAL %lu, no válidos %lu, direcciones >127 %lu\n",
           (unsigned long)placa.eeprom.n_op[0], (unsigned long)placa.eeprom.n_op[1],
           (unsigned long)placa.eeprom.n_op[2], (unsigned long)placa.eeprom.n_op[3],
           (unsigned long)placa.eeprom.n_op[4], (unsigned long)placa.eeprom.n_op[5],
           (unsigned long)placa.eeprom.n_dir_fuera);
    imprime_eeprom(&placa);

    /* Criterio de F2 (docs/PLAN.md): sin lecturas desconocidas de 0x1C0800, sin reinicios del watchdog, y la
     * lógica de créditos del juego corre: el contador de créditos (RAM 0x104044) sube con una moneda. Eso prueba
     * la lógica, no la imagen de la pantalla: la pantalla se mira con el vídeo en F4. */
    int ok_bus = placa.est_prot_desconocida == 0 && placa.est_wd_reset == 0 && placa.est_irq > 0;
    u8 creditos_antes = placa.ram[SS_CREDITOS_RAM - SS_RAM_BASE];
    ss_pulsar_monedas(&placa, 0x01, 1);
    for (int k = 0; k < 3; k++) ss_cuadro(&placa);
    ss_pulsar_monedas(&placa, 0x01, 0);
    for (int k = 0; k < 120; k++) ss_cuadro(&placa);
    u8 creditos_despues = placa.ram[SS_CREDITOS_RAM - SS_RAM_BASE];
    int ok_creditos = creditos_despues == (u8)(creditos_antes + 1);
    printf("créditos: contador en 0x%06lX %u -> %u tras una moneda: %s\n", (unsigned long)SS_CREDITOS_RAM,
           creditos_antes, creditos_despues, ok_creditos ? "sube" : "no sube");
    int ok = ok_bus && ok_creditos;
    printf("criterio de F2 (sin protección desconocida, sin reinicios, con IRQ, con créditos): %s\n",
           ok ? "OK" : "PENDIENTE");
    return 0;
}
