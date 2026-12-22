/*
 * Comprobaciones de la placa CPS1 sin las ROM de ningún juego: los modos de carga, el cargador con un set inventado, el bus
 * y el 68000 sobre ese bus. Recibe una carpeta vacía donde puede escribir.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define crear_carpeta(d) _mkdir(d)
#else
#include <sys/stat.h>
#define crear_carpeta(d) mkdir(d, 0700)
#endif

#include "cps1_load.h"
#include "crc32.h"
#include "sha1.h"

static int fallos, hechas;
#define OK(c) do { hechas++; if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static Cps1 g;

/* --- Modos de carga --- */

static void modos(void)
{
    static const u8 d[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    u8 r[80];
    Cps1Trozo a = { "x", 0, 8, 0, "", 0, CPS1_LINEAL, 0, 0, 8, 1 };

    memset(r, 0, 80);
    OK(!cps1_colocar(r, 80, &a, d) && r[0] == 0 && r[1] == 1 && r[8] == 8 && r[9] == 0);
    OK(cps1_colocar(r, 8, &a, d) == 1);         /* el último byte es el 8: en 8 bytes no cabe */
    OK(cps1_colocar(r, 9, &a, d) == 0);

    a.modo = CPS1_INTERCAMBIO; a.desp = 0;
    memset(r, 0, 80);
    OK(!cps1_colocar(r, 80, &a, d) && r[0] == 2 && r[1] == 1 && r[6] == 8 && r[7] == 7);
    OK(cps1_colocar(r, 7, &a, d) == 1);
    OK(cps1_colocar(r, 8, &a, d) == 0);

    a.modo = CPS1_BYTE; a.desp = 1;
    memset(r, 0, 80);
    OK(!cps1_colocar(r, 80, &a, d) && r[0] == 0 && r[1] == 1 && r[2] == 0 && r[3] == 2 && r[15] == 8);

    a.modo = CPS1_PALABRA64; a.desp = 2;
    memset(r, 0, 80);
    OK(!cps1_colocar(r, 80, &a, d) && r[2] == 1 && r[3] == 2 && r[4] == 0 && r[10] == 3 && r[11] == 4 && r[26] == 7 && r[27] == 8);
    OK(cps1_colocar(r, 27, &a, d) == 1);        /* el último byte es el 27: en 27 bytes no cabe */
    OK(cps1_colocar(r, 28, &a, d) == 0);

    a.modo = CPS1_BYTE64; a.desp = 7;
    memset(r, 0, 80);
    OK(!cps1_colocar(r, 80, &a, d) && r[7] == 1 && r[15] == 2 && r[63] == 8 && r[8] == 0);
    OK(cps1_colocar(r, 63, &a, d) == 1);

    a.modo = CPS1_PARES64; a.desp = 1;
    memset(r, 0, 80);
    OK(!cps1_colocar(r, 80, &a, d) && r[1] == 1 && r[2] == 0 && r[3] == 2 && r[9] == 3 && r[11] == 4 && r[25] == 7 &&
       r[27] == 8);
    OK(cps1_colocar(r, 27, &a, d) == 1);

    /* Un trozo del archivo: del byte 2, cuatro bytes */
    a.modo = CPS1_LINEAL; a.desp = 0; a.desde = 2; a.largo = 4;
    memset(r, 0, 80);
    OK(!cps1_colocar(r, 80, &a, d) && r[0] == 3 && r[3] == 6 && r[4] == 0);
    a.largo = 8;                                /* se sale del archivo */
    OK(cps1_colocar(r, 80, &a, d) == 1);
    a.desde = 10; a.largo = 2;
    OK(cps1_colocar(r, 80, &a, d) == 1);
    a.desde = 0; a.largo = 3;                   /* los trozos van de dos en dos */
    OK(cps1_colocar(r, 80, &a, d) == 1);

    /* Bits 0 y 7 cambiados */
    static const u8 b[4] = { 0x01, 0x80, 0x7E, 0x93 };
    Cps1Trozo bt = { "b", 0, 4, 0, "", 0, CPS1_LINEAL, 1, 0, 4, 0 };
    memset(r, 0, 80);
    OK(!cps1_colocar(r, 80, &bt, b) && r[0] == 0x80 && r[1] == 0x01 && r[2] == 0x7E && r[3] == 0x93);
    static const u8 b2[2] = { 0x13, 0x80 };
    bt.tam = bt.largo = 2;
    OK(!cps1_colocar(r, 80, &bt, b2) && r[0] == 0x92 && r[1] == 0x01);
}

/* --- Cargador, con un juego inventado de dos sets --- */

#define TAM 16
static u8 bytes_a[TAM], bytes_b[TAM];
static char sha_a[41], sha_b[41];

static void escribir(const char *ruta, const u8 *d, size_t n)
{
    FILE *f = fopen(ruta, "wb");
    OK(f != NULL);
    if (!f) return;
    OK(fwrite(d, 1, n, f) == n);
    fclose(f);
}

static void cargador(const char *dir)
{
    for (int i = 0; i < TAM; i++) { bytes_a[i] = (u8)(i + 1); bytes_b[i] = (u8)(0x80 + i); }
    sha1_hex(bytes_a, TAM, sha_a);
    sha1_hex(bytes_b, TAM, sha_b);

    Cps1Trozo padre[] = {
        { "p.bin", 0, TAM, 0, sha_a, CPS1_REG_PROG, CPS1_LINEAL, 0, 0, TAM, 0 },
        { "g.bin", 0, TAM, 0, sha_b, CPS1_REG_GFX, CPS1_LINEAL, 0, 0, TAM, 0 },
    };
    /* El clon reparte su programa en dos mitades cruzadas y repite la primera más allá, sobre los gráficos hay un trozo
     * que tapa a otro */
    Cps1Trozo clon[] = {
        { "otro.bin", "p.bin", TAM, 0, sha_a, CPS1_REG_PROG, CPS1_LINEAL, 0, 0, TAM / 2, TAM / 2 },
        { "otro.bin", "p.bin", TAM, 0, sha_a, CPS1_REG_PROG, CPS1_LINEAL, 0, TAM / 2, TAM / 2, 0 },
        { "g.bin", 0, TAM, 0, sha_b, CPS1_REG_GFX, CPS1_LINEAL, 0, 0, TAM, 0 },
        { "otro.bin", "p.bin", TAM, 0, sha_a, CPS1_REG_GFX, CPS1_LINEAL, 0, 0, 2, 4 },
    };
    padre[0].crc = clon[0].crc = clon[1].crc = clon[3].crc = crc32_calcular(bytes_a, TAM);
    padre[1].crc = clon[2].crc = crc32_calcular(bytes_b, TAM);
    const Cps1Set sets[] = { { "papa", padre, 2, 64, 0, 0 }, { "hijo", clon, 4, 64, 0, 1 } };
    const Cps1Juego juego = { "papa", sets, 2 };
    OK(cps1_archivos(&sets[0]) == 2 && cps1_archivos(&sets[1]) == 2);

    char ruta[1024], err[1200];
    snprintf(ruta, sizeof ruta, "%s/hijo", dir);
    crear_carpeta(ruta);

    /* No hay nada: dice qué archivo falta */
    OK(cps1_cargar_set(&g, &juego, dir, "papa", err, sizeof err) == 1 && strstr(err, "p.bin") != NULL);
    OK(g.gfx == NULL);

    /* g.bin del padre solo está en la carpeta del clon (archivo compartido entre sets) y p.bin, en la del padre */
    snprintf(ruta, sizeof ruta, "%s/p.bin", dir);
    escribir(ruta, bytes_a, TAM);
    snprintf(ruta, sizeof ruta, "%s/hijo/g.bin", dir);
    escribir(ruta, bytes_b, TAM);
    OK(cps1_cargar_set(&g, &juego, dir, "papa", err, sizeof err) == 0);
    OK(g.gfx != NULL && g.gfx_tam == 64 && memcmp(g.rom, bytes_a, TAM) == 0 && memcmp(g.gfx, bytes_b, TAM) == 0);
    OK(g.ext == NULL);                          /* la RAM extra es solo de los sets que la piden */

    /* El clon encuentra su programa con el nombre del padre («merge») */
    OK(cps1_cargar_set(&g, &juego, dir, "hijo", err, sizeof err) == 0);
    OK(g.ext != NULL);
    OK(memcmp(g.rom, bytes_a + TAM / 2, TAM / 2) == 0 && memcmp(g.rom + TAM / 2, bytes_a, TAM / 2) == 0);
    OK(g.gfx && g.gfx[3] == bytes_b[3] && g.gfx[4] == bytes_a[0] && g.gfx[5] == bytes_a[1] && g.gfx[6] == bytes_b[6]);

    /* Un archivo con el mismo nombre y otro contenido se salta si el bueno está en otra carpeta */
    snprintf(ruta, sizeof ruta, "%s/g.bin", dir);
    escribir(ruta, bytes_a, TAM);
    OK(cps1_cargar_set(&g, &juego, dir, "papa", err, sizeof err) == 0 && memcmp(g.gfx, bytes_b, TAM) == 0);

    /* Si solo está el malo, se dice por qué no vale; si sobra un byte, también */
    snprintf(ruta, sizeof ruta, "%s/hijo/g.bin", dir);
    remove(ruta);
    OK(cps1_cargar_set(&g, &juego, dir, "papa", err, sizeof err) == 1 && strstr(err, "CRC-32") != NULL);
    OK(g.gfx == NULL && g.gfx_tam == 0);
    static u8 largo[TAM + 1];
    memcpy(largo, bytes_b, TAM);
    snprintf(ruta, sizeof ruta, "%s/g.bin", dir);
    escribir(ruta, largo, TAM + 1);
    OK(cps1_cargar_set(&g, &juego, dir, "papa", err, sizeof err) == 1 && strstr(err, "sobran") != NULL);

    OK(cps1_cargar_set(&g, &juego, dir, "nada", err, sizeof err) == 1 && strstr(err, "no es un set") != NULL);
    cps1_liberar(&g);
}

/* --- Bus y 68000 --- */

static void poner32(u32 a, u32 v)
{
    g.rom[a] = (u8)(v >> 24); g.rom[a + 1] = (u8)(v >> 16); g.rom[a + 2] = (u8)(v >> 8); g.rom[a + 3] = (u8)v;
}

static int cuantas, tope;
static int hasta(Cps1 *p) { (void)p; return ++cuantas >= tope; }

static void bus(void)
{
    memset(&g, 0, sizeof g);
    g.rom[0x1000] = 0x12; g.rom[0x1001] = 0x34;
    u64 c = g.cyc;
    OK(m68k_rd16(&g, 0x1000) == 0x1234 && m68k_rd8(&g, 0x1001) == 0x34 && g.cyc == c + 8);

    m68k_wr16(&g, 0xFF0000, 0xBEEF);
    m68k_wr8(&g, 0xFFFFFF, 0x5A);
    OK(g.ram[0] == 0xBE && g.ram[1] == 0xEF && g.ram[0xFFFF] == 0x5A && m68k_rd16(&g, 0xFFFFFE) == 0x005A);
    m68k_wr16(&g, 0x900000, 0xCAFE);
    m68k_wr16(&g, 0x92FFFE, 0x0102);
    OK(g.vram[0] == 0xCA && g.vram[0x2FFFF] == 0x02 && m68k_rd16(&g, 0x900000) == 0xCAFE);
    OK(g.unmapped == 0);

    m68k_wr16(&g, 0x1000, 0xFFFF);              /* la ROM no se escribe */
    OK(m68k_rd16(&g, 0x1000) == 0x1234 && g.unmapped == 1 && g.ult_sin_dispositivo == 0x1000);
    OK(m68k_rd16(&g, 0x930000) == 0 && m68k_rd8(&g, 0x800000) == 0 && g.unmapped == 3);
    OK(m68k_peek16(&g, 0x930000) == 0 && g.unmapped == 3);

    /* La RAM extra de algunos piratas: sin ella ahí no hay nada; con ella, un bloque de 1 MiB y 256 bytes aparte */
    memset(&g, 0, sizeof g);
    m68k_wr16(&g, 0xE00000, 0x55AA);
    m68k_wr16(&g, 0xFEFF00, 0x55AA);
    OK(m68k_rd16(&g, 0xE00000) == 0 && m68k_rd16(&g, 0xFEFF00) == 0 && g.unmapped == 4);
    static u8 extra[CPS1_EXT_TAM + CPS1_EXT2_TAM];
    g.ext = extra;
    m68k_wr16(&g, 0xE00000, 0x1122);
    m68k_wr16(&g, 0xEFFFFE, 0x3344);
    m68k_wr16(&g, 0xFEFF00, 0x5566);
    m68k_wr16(&g, 0xFEFFFE, 0x7788);
    OK(m68k_rd16(&g, 0xE00000) == 0x1122 && m68k_rd16(&g, 0xEFFFFE) == 0x3344 && m68k_rd16(&g, 0xFEFF00) == 0x5566 &&
       m68k_rd16(&g, 0xFEFFFE) == 0x7788 && extra[0] == 0x11 && extra[CPS1_EXT_TAM] == 0x55 && g.ram[0] == 0);
    OK(g.unmapped == 4);
    OK(m68k_rd16(&g, 0xDFFFFE) == 0 && m68k_rd16(&g, 0xF00000) == 0 && m68k_rd16(&g, 0xFEFEFE) == 0 && g.unmapped == 7);
    g.ext = NULL;

    /* Un programa: MOVE.W #$1234,$FF0000.l ; ADDQ.W #1,$FF0000.l ; BRA.S al final */
    memset(&g, 0, sizeof g);
    poner32(0, 0x00FF8000);                     /* SSP */
    poner32(4, 0x00000400);                     /* PC */
    static const u8 prog[] = { 0x33, 0xFC, 0x12, 0x34, 0x00, 0xFF, 0x00, 0x00,
                               0x52, 0x79, 0x00, 0xFF, 0x00, 0x00,
                               0x60, 0xFE };
    memcpy(g.rom + 0x400, prog, sizeof prog);
    m68k_reset(&g);
    OK(g.cpu.a[7] == 0x00FF8000 && g.cpu.pc == 0x400);
    c = g.cyc;
    cuantas = 0; tope = 2;
    m68k_run(&g, hasta);
    OK(g.ram[0] == 0x12 && g.ram[1] == 0x35 && g.cpu.pc == 0x40E);
    OK(g.cyc - c == 20 + 20);                   /* manual del 68000: MOVE.W #,abs.l 20; ADDQ.W #,abs.l 20 */
    c = g.cyc;
    cuantas = 0; tope = 1;
    m68k_run(&g, hasta);
    OK(g.cyc - c == 10 && g.cpu.pc == 0x40E);   /* BRA.S tomado */
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "uso: test_cps1 CARPETA_VACIA\n"); return 2; }
    modos();
    cargador(argv[1]);
    bus();
    printf("%d comprobaciones, %d fallos\n", hechas, fallos);
    return fallos ? 1 : 0;
}
