/*
 * Pruebas del sonido (sin ROMs reales): los latches y el estado entre el 68000 y el Z80, la IRQ del Z80
 * pedida por el kludge 0x5C0604 y los NMI del K053260 con su acuse en 0xFC00. Los programas del Z80 son
 * de unos pocos bytes escritos aquí; en la placa real vienen de 064e01.2f.
 */
#include <stdio.h>
#include <string.h>

#include "kt2.h"
#include "kt2_placa.h"
#include "kt2_sonido.h"

static int fallos = 0;

#define CHECK(c) do { \
        if (!(c)) { fprintf(stderr, "FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); fallos++; } \
    } while (0)

static Kt2 g;    /* static: el Kt2 es grande */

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

/* Programa 2: NMI con acuse. Arranque: SP, HL = F000, acusa el NMI de reinicio (FC00) y un bucle. NMI en 0x66: acusa
 * (FC00), cuenta en (HL) y vuelve con RETN. */
static void programa_nmi(void)
{
    static const u8 arranque[] = { 0x31, 0x00, 0xF8,  0x21, 0x00, 0xF0,  0x3E, 0x00,  0x32, 0x00, 0xFC,  0x18, 0xFE };
    static const u8 nmi[]      = { 0x3E, 0x00,  0x32, 0x00, 0xFC,  0x34,  0xED, 0x45 };
    z_poner(0x0000, arranque, sizeof arranque);
    z_poner(0x0066, nmi, sizeof nmi);
}

/* Enciende la placa con la ROM del Z80 ya puesta (la EEPROM, borrada) */
static void encender(void)
{
    kt2_encender(&g, NULL);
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

    kt2_sonido_hasta(&g, 20000);             /* 10000 T del Z80 */

    CHECK(g.est_z80_irq_acep == 1);          /* la IRQ se aceptó una vez y la línea bajó */
    CHECK(g.z80.irq == 0);
    CHECK(g.k53260[2] == 0x5A);              /* la ISR copió la latch al estado */
    /* MAME deja la línea NMI alta desde el reinicio: sin acuse en 0xFC00 el K053260 no vuelve a dar flanco */
    CHECK(g.est_z80_nmi == 0);
}

static void prueba_nmi_con_acuse(void)
{
    memset(&g, 0, sizeof g);
    programa_nmi();
    encender();

    kt2_sonido_hasta(&g, KT2_CICLOS_CUADRO);  /* un cuadro entero */

    /* 56 kHz de SH1 (64 ticks de 3,579545 MHz): unos 945 NMI por cuadro, desde el primer acuse del programa */
    CHECK(g.est_z80_nmi >= 880 && g.est_z80_nmi <= 950);
    /* cada NMI se atiende una vez: el contador del Z80 va como mucho una detrás (la que está en curso) */
    CHECK((u8)(g.est_z80_nmi - g.zram[0]) <= 1);
}

/* La carrera del NMI: la escritura a 0xFC00 es el último ciclo de máquina de la instrucción, no su principio. Un programa que libera
 * la línea con LD (0xFC00),A y espera el NMI siguiente con HALT y las interrupciones apagadas se quedaba dormido para
 * siempre si una subida de SH1 caía a media instrucción y se tomaba por posterior a la escritura: el NMI entraba antes del
 * HALT y nadie volvía a liberar la línea. Las subidas de SH1 que llegan al Z80 caen en los ciclos 71, 357, 643... */
static void prueba_nmi_carrera(void)
{
    static const u8 nmi[] = { 0x21, 0x00, 0xF0,  0x34,  0xED, 0x45 };    /* 0066 LD HL,0xF000; INC (HL); RETN */

    /* Línea todavía activa: LD SP (ciclos 0-20), 40 NOP (20-340), LD (0xFC00),A (340-366), HALT y JR $. La subida del
     * ciclo 357 cae dentro del LD, antes de su escritura: no es un flanco. El NMI llega en la siguiente (643), con el Z80
     * ya en HALT, y lo despierta */
    static const u8 sp[] = { 0x31, 0x00, 0xF8 };
    static const u8 espera[] = { 0x32, 0x00, 0xFC,  0x76,  0x18, 0xFE };   /* 002B */
    memset(&g, 0, sizeof g);
    z_poner(0x0000, sp, sizeof sp);
    z_poner(0x002B, espera, sizeof espera);
    z_poner(0x0066, nmi, sizeof nmi);
    encender();
    kt2_sonido_hasta(&g, 339);
    CHECK(g.z80.pc == 0x2B && g.zreloj == 340);  /* el LD (0xFC00),A empieza en el ciclo 340 */
    kt2_sonido_hasta(&g, 3000);
    CHECK(g.est_z80_nmi == 1);
    CHECK(g.zram[0] == 1);
    CHECK(!g.z80.halted);
    CHECK(g.z80.pc >= 0x2F && g.z80.pc <= 0x30);

    /* Línea ya libre: LD SP (0-20), LD (0xFC00),A (20-46, la libera), tres NOP (46-70), otro LD (0xFC00),A (70-96) y HALT.
     * La subida del ciclo 71 cae dentro del segundo LD, antes de su escritura: sí es un flanco y da el NMI */
    static const u8 libre[] = { 0x31, 0x00, 0xF8,  0x32, 0x00, 0xFC,  0x00, 0x00, 0x00,  0x32, 0x00, 0xFC,  0x76 };
    memset(&g, 0, sizeof g);
    z_poner(0x0000, libre, sizeof libre);
    z_poner(0x0066, nmi, sizeof nmi);
    encender();
    kt2_sonido_hasta(&g, 200);
    CHECK(g.est_z80_nmi == 1);
    CHECK(g.zram[0] == 1);
}

/* Las franjas: el 68000 solo ve lo que el Z80 hizo hasta el último disparo del K053260 (caen en los ciclos 71, 143, 214, 286...), y la
 * instrucción del Z80 que tocaría un chip después de ese límite espera a la franja siguiente */
static void prueba_franjas(void)
{
    /* LD A,0x5A (ciclos 0-14) y LD (0xFA02),A (14-40, escribe en el 34); 3 NOP (40-64); LD A,0x66 (64-78) y LD (0xFA02),A (78-104,
     * escribe en el 98); 4 NOP (104-136); y otro LD (0xFA02),A (136-162, escribe en el 156: a caballo del disparo del 143) */
    static const u8 p[] = { 0x3E, 0x5A, 0x32, 0x02, 0xFA, 0x00, 0x00, 0x00, 0x3E, 0x66, 0x32, 0x02, 0xFA, 0x00, 0x00, 0x00, 0x00,
                            0x32, 0x02, 0xFA, 0x18, 0xFE };
    memset(&g, 0, sizeof g);
    z_poner(0x0000, p, sizeof p);
    encender();
    g.cyc = 60 + 4;
    CHECK(kt2_sonido_leer(&g, 0) == 0x00);   /* el Z80 ya escribió, pero en la franja que todavía corre */
    g.cyc = 71 + 4;
    CHECK(kt2_sonido_leer(&g, 0) == 0x5A);
    g.cyc = 142 + 4;
    CHECK(kt2_sonido_leer(&g, 0) == 0x5A);
    g.cyc = 143 + 4;
    CHECK(kt2_sonido_leer(&g, 0) == 0x66);
    CHECK(g.zreloj == 136 && g.z80.pc == 0x11 && g.paso.debe);     /* la que cruza no ha pasado, ni a medias */
    CHECK(g.est_z80_estado == 2);
    g.z80.nmi = 1;                           /* ni la adelanta lo que se pida entretanto: para el Z80 ya había empezado */
    g.cyc = 214 + 4;
    CHECK(kt2_sonido_leer(&g, 1) == 0x00 && g.est_z80_estado == 3 && !g.paso.debe && !g.z80.nmi);

    /* Lo que deja el 68000 lo ve el Z80 en la franja en que cae: LD A,(0xFA00) (lee en el ciclo 20) y LD (0xF000),A */
    static const u8 lee[] = { 0x3A, 0x00, 0xFA, 0x32, 0x00, 0xF0, 0x18, 0xFE };
    memset(&g, 0, sizeof g);
    z_poner(0x0000, lee, sizeof lee);
    encender();
    g.cyc = 50 + 4;
    kt2_sonido_escribir(&g, 0, 0x77);        /* después de esa lectura, pero antes de que el Z80 corra */
    kt2_sonido_hasta(&g, 200);
    CHECK(g.zram[0] == 0x77);
}

/* La foto de la RAM del Z80: con la franja acabando a media instrucción, lleva lo que ya se escribió y nada más */
static void prueba_foto(void)
{
    /* LD SP,0xF102 (0-20), LD HL,0x1234 (20-40), 3 NOP (40-64) y PUSH HL (64-86): escribe en los ciclos 74 y 80. Sin nada que toque un
     * chip, la franja que acaba en el 71 corre la instrucción entera */
    static const u8 p[] = { 0x31, 0x02, 0xF1, 0x21, 0x34, 0x12, 0x00, 0x00, 0x00, 0xE5, 0x18, 0xFE };
    static u8 foto[0x800];
    memset(&g, 0, sizeof g);
    z_poner(0x0000, p, sizeof p);
    encender();
    kt2_sonido_foto(&g, 75, foto);
    CHECK(g.zreloj == 86 && g.zram[0x101] == 0x12 && g.zram[0x100] == 0x34);
    CHECK(foto[0x101] == 0 && foto[0x100] == 0);
    memset(&g, 0, sizeof g);
    z_poner(0x0000, p, sizeof p);
    encender();
    kt2_sonido_hasta(&g, 78);                /* como si ahí acabara una franja */
    kt2_sonido_foto(&g, 78, foto);
    CHECK(g.zreloj == 86 && foto[0x101] == 0x12 && foto[0x100] == 0);
}

static void prueba_reinicio(void)
{
    memset(&g, 0, sizeof g);
    encender();

    m68k_wr8(&g, 0x5C0601, 0x5A);
    g.z80.pc = 0x1234;
    kt2_reset(&g);                            /* el reinicio de la placa reinicia el Z80 */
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

    kt2_sonido_hasta(&g, 10000);             /* muy por encima de un periodo */
    CHECK((z80_read(&g, 0xF801) & 0x02) != 0);   /* el flag de B se activó */
    CHECK((z80_read(&g, 0xF801) & 0x01) == 0);   /* A no está cargado */

    z80_write(&g, 0xF800, 0x14);
    z80_write(&g, 0xF801, 0x2A);             /* reset del flag B, habilitar y cargar B */
    CHECK((z80_read(&g, 0xF801) & 0x02) == 0);
}

/* El YM2151 queda ocupado 64 ciclos de su reloj (286,07 ciclos del 68000) tras cada escritura: bit 7 del estado */
static void prueba_ym_ocupado(void)
{
    memset(&g, 0, sizeof g);
    encender();

    z80_write(&g, 0xF800, 0x20);
    CHECK((z80_read(&g, 0xF801) & 0x80) == 0);   /* escribir la dirección no ocupa el chip */
    z80_write(&g, 0xF801, 0xC7);
    CHECK((z80_read(&g, 0xF801) & 0x80) != 0);
    g.zreloj += 200;
    CHECK((z80_read(&g, 0xF801) & 0x80) != 0);
    g.zreloj += 100;
    CHECK((z80_read(&g, 0xF801) & 0x80) == 0);
}

static const u8 QUIETO[] = { 0x18, 0xFE };   /* JR $ */

/* Audio: los chips dan 55930 muestras por segundo y la salida, 48000, en 50 bloques */
static void prueba_audio_bloques(void)
{
    memset(&g, 0, sizeof g);
    z_poner(0x0000, QUIETO, sizeof QUIETO);
    encender();

    kt2_sonido_hasta(&g, KT2_RELOJ_68000 / 50 - 1);
    CHECK(g.aud_n == 0);
    kt2_sonido_hasta(&g, KT2_RELOJ_68000 / 50);
    CHECK(g.aud_n == 961 && g.ym_n == 1119 && g.k_n == 1119);     /* 960 y 1118, y la del instante 0 */
    kt2_sonido_hasta(&g, 2 * KT2_RELOJ_68000 / 50);
    CHECK(g.aud_n == 1921);
    static int16_t buf[2 * 2048];
    size_t n = kt2_audio_leer(&g, buf, 2048);
    CHECK(n == g.aud_n);
    CHECK(kt2_audio_leer(&g, buf, 2048) == 0);        /* ya se entregó todo */
    for (size_t i = 0; i < 2 * n; i++) CHECK(buf[i] == 0);   /* sin voces, silencio */
}

/* Una nota del YM2151 (canal 0, algoritmo 7, un operador audible) y una voz PCM del K053260 salen en el audio */
static void prueba_voces(void)
{
    memset(&g, 0, sizeof g);
    z_poner(0x0000, QUIETO, sizeof QUIETO);
    encender();

    static const u8 ym[][2] = {
        { 0x20, 0xC7 },      /* canal 0: izquierda y derecha, algoritmo 7 */
        { 0x28, 0x4A },      /* nota */
        { 0x30, 0x00 },
        { 0x40, 0x01 },      /* múltiplo 1 */
        { 0x60, 0x00 },      /* nivel total máximo */
        { 0x80, 0x1F },      /* ataque instantáneo */
        { 0xE0, 0x0F },      /* relajación rápida */
        { 0x08, 0x08 },      /* tecla del primer operador */
    };
    for (size_t i = 0; i < sizeof ym / sizeof ym[0]; i++) {
        z80_write(&g, 0xF800, ym[i][0]);
        z80_write(&g, 0xF801, ym[i][1]);
        g.zreloj += 400;
    }
    kt2_sonido_hasta(&g, 640000);
    static int16_t buf[2 * 4096];
    size_t n = kt2_audio_leer(&g, buf, 4096);
    int ym_suena = 0;
    for (size_t i = 0; i < 2 * n; i++) if (buf[i] != 0) ym_suena = 1;
    CHECK(ym_suena);

    /* K053260: voz 0 con una muestra PCM de 0x40 en la ROM, volumen máximo y pan central; modo con salida (bit 1) */
    memset(g.kmuestras, 0x40, 256);
    z80_write(&g, 0xFA2F, 0x02);
    z80_write(&g, 0xFA08, 0x00);             /* tono 0x0F00: un byte cada 4 muestras */
    z80_write(&g, 0xFA09, 0x0F);
    z80_write(&g, 0xFA0A, 0x80);             /* largo 0x0080 */
    z80_write(&g, 0xFA0B, 0x00);
    z80_write(&g, 0xFA0C, 0x00);             /* inicio 0 */
    z80_write(&g, 0xFA0D, 0x00);
    z80_write(&g, 0xFA0E, 0x00);
    z80_write(&g, 0xFA0F, 0x7F);             /* volumen */
    z80_write(&g, 0xFA2C, 0x04);             /* pan 4 (45 grados) en la voz 0 */
    z80_write(&g, 0xFA28, 0x01);             /* tecla de la voz 0 */
    CHECK((z80_read(&g, 0xFA29) & 1) == 1);
    kt2_sonido_hasta(&g, 1280000);
    CHECK((z80_read(&g, 0xFA29) & 1) == 0);  /* la voz acabó sola (sin bucle) */
}

int main(void)
{
    prueba_latches();
    prueba_sin_dispositivo();
    prueba_irq();
    prueba_nmi_con_acuse();
    prueba_nmi_carrera();
    prueba_franjas();
    prueba_foto();
    prueba_reinicio();
    prueba_ym_timer_b();
    prueba_ym_ocupado();
    prueba_audio_bloques();
    prueba_voces();

    if (fallos) {
        printf("test_sonido: %d fallos\n", fallos);
        return 1;
    }
    puts("test_sonido: PASS");
    return 0;
}
