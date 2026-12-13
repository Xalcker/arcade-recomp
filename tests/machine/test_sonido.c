/*
 * Pruebas del sonido (sin ROMs reales): los latches y el estado entre el 68000 y el Z80, la IRQ del Z80
 * pedida por el kludge 0x5C0604 y los NMI del K053260 con su acuse en 0xFC00. Los programas del Z80 son
 * de unos pocos bytes escritos aquí; en la placa real vienen de 064e01.2f.
 */
#include <stdio.h>
#include <string.h>

#include "ss.h"
#include "ss_placa.h"
#include "ss_sonido.h"

static int fallos = 0;

#define CHECK(c) do { \
        if (!(c)) { fprintf(stderr, "FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); fallos++; } \
    } while (0)

static Ss g;    /* static: el Ss es grande */

/* Pone bytes en la ROM del Z80 (solo en la prueba) */
static void z_poner(u16 dir, const u8 *b, size_t n)
{
    memcpy(&g.zrom[dir], b, n);
}

/* Programa 1: IRQ y latch. Arranque: SP, IM 1, EI y un bucle. ISR en 0x38: copia la latch del 68000 al
 * estado para el 68000 (FA00 -> FA02) y vuelve con RETI. NMI en 0x66: RETN. */
static void programa_irq(void)
{
    static const u8 arranque[] = { 0x31, 0x00, 0xF8,  0xED, 0x56,  0xFB,  0x18, 0xFE };
    static const u8 isr[]      = { 0x3A, 0x00, 0xFA,  0x32, 0x02, 0xFA,  0xED, 0x4D };
    static const u8 nmi[]      = { 0xED, 0x45 };
    z_poner(0x0000, arranque, sizeof arranque);
    z_poner(0x0038, isr, sizeof isr);
    z_poner(0x0066, nmi, sizeof nmi);
}

/* Programa 2: NMI con acuse. Arranque: SP, HL = F000 y un bucle. NMI en 0x66: acusa (FC00), cuenta en
 * (HL) y vuelve con RETN. */
static void programa_nmi(void)
{
    static const u8 arranque[] = { 0x31, 0x00, 0xF8,  0x21, 0x00, 0xF0,  0x18, 0xFE };
    static const u8 nmi[]      = { 0x3E, 0x00,  0x32, 0x00, 0xFC,  0x34,  0xED, 0x45 };
    z_poner(0x0000, arranque, sizeof arranque);
    z_poner(0x0066, nmi, sizeof nmi);
}

/* Enciende la placa con la ROM del Z80 ya puesta (la EEPROM, borrada) */
static void encender(void)
{
    ss_encender(&g, NULL);
}

static void prueba_latches(void)
{
    memset(&g, 0, sizeof g);
    encender();

    m68k_wr8(&g, 0x5C0601, 0x5A);            /* 68000 -> Z80: latch 0 */
    m68k_wr8(&g, 0x5C0603, 0x77);            /* 68000 -> Z80: latch 1 */
    CHECK(z80_read(&g, 0xFA00) == 0x5A);
    CHECK(z80_read(&g, 0xFA01) == 0x77);

    z80_write(&g, 0xFA02, 0xC3);             /* Z80 -> 68000: estado en 0x5C0601 */
    z80_write(&g, 0xFA03, 0x3C);             /* Z80 -> 68000: 0x5C0603 */
    CHECK(m68k_rd8(&g, 0x5C0601) == 0xC3);
    CHECK(m68k_rd8(&g, 0x5C0603) == 0x3C);

    z80_write(&g, 0xFA00, 0x99);             /* la latch del 68000 es solo de lectura para el Z80 */
    CHECK(z80_read(&g, 0xFA00) == 0x5A);

    CHECK(g.est_z80_estado == 2);
    CHECK(g.est_z80_latch == 3);
}

static void prueba_sin_dispositivo(void)
{
    memset(&g, 0, sizeof g);
    encender();

    CHECK(z80_read(&g, 0xF900) == 0xFF);     /* hueco entre la RAM y el YM2151 */
    CHECK(g.est_z80_sin_dispositivo == 1);
    CHECK(g.z80_ult_sin_dispositivo == 0xF900);
    CHECK(z80_in(&g, 0x0010) == 0xFF);       /* el Z80 de ssriders no tiene E/S */
    CHECK(g.est_z80_sin_dispositivo == 2);
}

static void prueba_irq(void)
{
    memset(&g, 0, sizeof g);
    programa_irq();
    encender();

    m68k_wr8(&g, 0x5C0601, 0x5A);            /* la latch que copiará la ISR */
    m68k_wr8(&g, 0x5C0604, 0x00);            /* kludge: pide la IRQ del Z80 */
    CHECK(g.est_z80_irq == 1);
    CHECK(g.z80.irq == 1);

    g.cyc = 20000;                           /* 10000 T del Z80 */
    ss_sonido_al_dia(&g);

    CHECK(g.est_z80_irq_acep == 1);          /* la IRQ se aceptó una vez y la línea bajó */
    CHECK(g.z80.irq == 0);
    CHECK(g.k53260[2] == 0x5A);              /* la ISR copió la latch al estado */
    CHECK(g.est_z80_nmi == 1);               /* el primer disparo del K053260 pidió NMI; RETN lo cerró */
}

static void prueba_nmi_con_acuse(void)
{
    memset(&g, 0, sizeof g);
    programa_nmi();
    encender();

    g.cyc = SS_CICLOS_CUADRO;                /* un cuadro entero */
    ss_sonido_al_dia(&g);

    /* 56 kHz de SH1 (64 ticks de 3,579545 MHz): unos 945 NMI por cuadro */
    CHECK(g.est_z80_nmi >= 900 && g.est_z80_nmi <= 950);
    /* cada NMI se atiende una vez: el contador del Z80 va como mucho una detrás (la que está en curso) */
    CHECK((u8)(g.est_z80_nmi - g.zram[0]) <= 1);
}

static void prueba_reinicio(void)
{
    memset(&g, 0, sizeof g);
    encender();

    m68k_wr8(&g, 0x5C0601, 0x5A);
    g.z80.pc = 0x1234;
    ss_reset(&g);                            /* el reinicio de la placa reinicia el Z80 */
    CHECK(g.z80.pc == 0);
    CHECK(g.k53260[0] == 0x5A);              /* los latches no se borran (como MAME) */
}

/* Timers del YM2151: el Z80 de ssriders espera en un bucle al flag del timer B (bit 1 del estado).
 * Con NB = 255 el periodo es 1024 ciclos del YM, unos 4580 ciclos del 68000. */
static void prueba_ym_timer_b(void)
{
    memset(&g, 0, sizeof g);
    encender();

    z80_write(&g, 0xF800, 0x12);
    z80_write(&g, 0xF801, 0xFF);             /* NB = 255 */
    CHECK(z80_read(&g, 0xF800) == 0xFF);     /* con A0 = 0 no hay lectura */
    z80_write(&g, 0xF800, 0x14);
    z80_write(&g, 0xF801, 0x0A);             /* cargar y habilitar B */
    CHECK((z80_read(&g, 0xF801) & 0x02) == 0);

    g.cyc = 10000;                           /* muy por encima de un periodo */
    ss_sonido_al_dia(&g);
    CHECK((z80_read(&g, 0xF801) & 0x02) != 0);   /* el flag de B se activó */
    CHECK((z80_read(&g, 0xF801) & 0x01) == 0);   /* A no está cargado */

    z80_write(&g, 0xF800, 0x14);
    z80_write(&g, 0xF801, 0x2A);             /* reset del flag B, habilitar y cargar B */
    CHECK((z80_read(&g, 0xF801) & 0x02) == 0);
}

int main(void)
{
    prueba_latches();
    prueba_sin_dispositivo();
    prueba_irq();
    prueba_nmi_con_acuse();
    prueba_reinicio();
    prueba_ym_timer_b();

    if (fallos) {
        printf("test_sonido: %d fallos\n", fallos);
        return 1;
    }
    puts("test_sonido: PASS");
    return 0;
}
