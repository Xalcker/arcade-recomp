/*
 * Pruebas de E/S, protección, IRQ y watchdog (sin ROMs reales): los puertos, la regla de bytes del
 * K052109, la cadena completa vblank -> IRQ 4 -> manejador -> reconocimiento (con un programa en RAM)
 * y el watchdog de 3 s.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kt2.h"
#include "kt2_io.h"
#include "kt2_placa.h"

static int fallos = 0;

#define CHECK(c) do { \
        if (!(c)) { fprintf(stderr, "FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); fallos++; } \
    } while (0)

static void palabra_rom(Kt2 *g, u32 a, u16 v)
{
    g->rom[a] = (u8)(v >> 8);
    g->rom[a + 1] = (u8)v;
}

static void palabra_ram(Kt2 *g, u32 a, u16 v)
{
    g->ram[a - KT2_RAM_BASE] = (u8)(v >> 8);
    g->ram[a - KT2_RAM_BASE + 1] = (u8)v;
}

/* Puertos y EEPROM en reposo, botones, monedas y el bit de vblank */
static void prueba_puertos(void)
{
    Kt2 *g = calloc(1, sizeof *g);
    CHECK(g != NULL);
    if (!g) return;
    er5911_init(&g->eeprom, NULL);

    /* P1 en reposo: todo sin pulsar (activo bajo); el byte alto no existe */
    CHECK(m68k_rd16(g, 0x1C0000) == 0x00FF);
    kt2_pulsar(g, 0, 0x80, 1);                                   /* START1 */
    CHECK(m68k_rd16(g, 0x1C0000) == 0x007F);
    kt2_pulsar(g, 0, 0x80, 0);
    CHECK(m68k_rd8(g, 0x1C0001) == 0xFF);                        /* el valor está en el byte impar */

    /* Monedas: moneda 1 (bit 0) activa en baja */
    kt2_pulsar_monedas(g, 0x01, 1);
    CHECK(m68k_rd16(g, 0x1C0100) == 0x00FE);
    kt2_pulsar_monedas(g, 0x01, 0);
    CHECK(m68k_rd16(g, 0x1C0100) == 0x00FF);

    /* Puerto de la EEPROM en reposo: DO=1, RDY=1, bits 4-6 y 7 sin pulsar (1); bit 3 (NVBLK) a 1 fuera del
     * vblank y 0 durante él. Con el bit 7 a 1 en reposo, el valor es 0xFB fuera del vblank y 0xF3 dentro: de la línea
     * 240 a la 16 del cuadro siguiente, como en MAME */
    g->plan.inicio = 0;
    g->cyc = 100;
    CHECK(m68k_rd16(g, 0x1C0102) == 0x00F3);
    g->cyc = 16u * KT2_CICLOS_LINEA;
    CHECK(m68k_rd16(g, 0x1C0102) == 0x00FB);
    g->cyc = KT2_CICLOS_VBLANK + 10;
    CHECK(m68k_rd16(g, 0x1C0102) == 0x00F3);
    g->servicio = 1;                                            /* servicio pulsado: bit 7 a 0 */
    CHECK((m68k_rd16(g, 0x1C0102) & 0x80) == 0);
    g->servicio = 0;

    free(g);
}

/* El chip K052109: el byte par es la mitad baja del índice de palabra; el impar, la otra mitad (A13 = UDS) */
static void prueba_k52109(void)
{
    Kt2 *g = calloc(1, sizeof *g);
    CHECK(g != NULL);
    if (!g) return;

    /* Byte par en 0x603A00 (registro 0x1D00): bit 2 a 1 habilita la IRQ */
    m68k_wr8(g, 0x603A00, 0x04);
    CHECK(g->irq_k52109 == 0x04);
    /* Byte impar en 0x603A01: va a la otra mitad del chip, no al registro */
    m68k_wr8(g, 0x603A01, 0x55);
    CHECK(g->k52109[0x1D00 + 0x2000] == 0x55);
    CHECK(g->irq_k52109 == 0x04);
    /* Escritura de palabra: solo llega el byte alto (MAME: word writes only affect the MSB) */
    m68k_wr16(g, 0x603A00, 0x0800);
    CHECK(g->irq_k52109 == 0x08);
    /* Lectura de palabra: byte alto del chip, byte bajo a cero */
    CHECK(m68k_rd16(g, 0x603A00) == 0x0800);
    CHECK(m68k_rd8(g, 0x603A00) == 0x08);
    CHECK(m68k_rd8(g, 0x603A01) == 0x55);

    free(g);
}

/* Protección 0x1C0800: los comandos que conoce la simulación y uno desconocido */
static void prueba_proteccion(void)
{
    Kt2 *g = calloc(1, sizeof *g);
    CHECK(g != NULL);
    if (!g) return;

    palabra_ram(g, 0x1058FC, 0x100B);
    CHECK(m68k_rd16(g, 0x1C0800) == 0x0064);

    palabra_ram(g, 0x1058FC, 0x6003);
    palabra_ram(g, 0x105A0A, 0x007B);                           /* & 0x0F = 0x0B */
    CHECK(m68k_rd16(g, 0x1C0800) == 0x000B);

    palabra_ram(g, 0x1058FC, 0x1234);
    CHECK(m68k_rd16(g, 0x1C0800) == 0xFFFF);
    CHECK(g->est_prot_desconocida == 1);
    CHECK(g->prot_cmd == 0x1234);

    free(g);
}

/* Programa en RAM: sube la máscara de interrupciones y espera. El manejador de nivel 4 reconoce la IRQ
 * escribiendo 0 y luego 4 en 0x603A00 (bajar y volver a subir el bit 2), y RTE. */
static void prueba_irq_y_cuadros(void)
{
    Kt2 *g = calloc(1, sizeof *g);
    CHECK(g != NULL);
    if (!g) return;

    /* Vectores: SSP = 0x107000, PC = 0x104000; nivel 4 (vector 28) apunta a 0x000200 */
    palabra_rom(g, 0x0000, 0x0010);
    palabra_rom(g, 0x0002, 0x7000);
    palabra_rom(g, 0x0004, 0x0010);
    palabra_rom(g, 0x0006, 0x4000);
    palabra_rom(g, 0x0070, 0x0000);
    palabra_rom(g, 0x0072, 0x0200);

    /* Manejador en 0x000200: move.b #0,$603A00; move.b #4,$603A00; rte */
    static const u16 manejador[] = {
        0x13FC, 0x0000, 0x0060, 0x3A00,
        0x13FC, 0x0004, 0x0060, 0x3A00,
        0x4E73
    };
    for (size_t i = 0; i < sizeof manejador / sizeof manejador[0]; i++)
        palabra_rom(g, 0x200 + 2 * (u32)i, manejador[i]);

    /* Programa en RAM 0x104000: move #$2000,sr; bra.s * (espera) */
    palabra_ram(g, 0x104000, 0x46FC);
    palabra_ram(g, 0x104002, 0x2000);
    palabra_ram(g, 0x104004, 0x60FE);

    kt2_encender(g, NULL);
    m68k_wr8(g, 0x603A00, 0x04);                                /* habilita la IRQ de vblank */

    for (int k = 0; k < 3; k++) {
        m68k_wr16(g, 0x1C0400, 0);                              /* el juego toca el watchdog cada cuadro */
        plan_cuadro(g);
    }
    CHECK(g->cuadros == 3);
    CHECK(g->plan.pedidas[4] == 3);
    CHECK(g->est_irq_ack == 3);
    CHECK(g->exc_count[VEC_AUTO1 + 3] == 3);                    /* nivel 4 atendido tres veces */
    CHECK(g->cpu.ipl == 0);
    CHECK(g->plan.reinicios == 0);
    CHECK(g->cpu.pc >= KT2_RAM_BASE && g->cpu.pc < KT2_RAM_BASE + 0x10);

    free(g);
}

/* Sin tocar el watchdog durante más de 3 s de juego, la placa se reinicia */
static void prueba_watchdog(void)
{
    Kt2 *g = calloc(1, sizeof *g);
    CHECK(g != NULL);
    if (!g) return;

    palabra_rom(g, 0x0000, 0x0010);
    palabra_rom(g, 0x0002, 0x7000);
    palabra_rom(g, 0x0004, 0x0010);
    palabra_rom(g, 0x0006, 0x4000);
    palabra_ram(g, 0x104000, 0x60FE);                           /* bra.s * */
    kt2_encender(g, NULL);

    /* 3 s = 48 000 000 ciclos: unos 178 cuadros; 200 cuadros sin tocarlo dan al menos un reinicio */
    for (int k = 0; k < 200; k++) plan_cuadro(g);
    CHECK(g->plan.reinicios >= 1);

    free(g);
}

int main(void)
{
    CHECK(bus_error(&m68k_mapa) == NULL);
    prueba_puertos();
    prueba_k52109();
    prueba_proteccion();
    prueba_irq_y_cuadros();
    prueba_watchdog();

    if (fallos) {
        fprintf(stderr, "test_io: %d fallos\n", fallos);
        return 1;
    }
    puts("test_io: OK");
    return 0;
}
