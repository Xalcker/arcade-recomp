/*
 * Pruebas de la placa de Neo Geo sin las ROM de ningún juego: el cargador, el mapa del 68000 con sus latches, las entradas, el vídeo por
 * sus registros y el latch del sonido. Las corre cada juego (compuertas.py, G1); las que usan tus ROM están en juegos/<id>/tests. Las
 * IRQ, el perro guardián y el código recompilado se prueban con el programa inventado de G3. Recibe una carpeta donde escribir.
 */
#include <stdio.h>
#include <string.h>

#include "m68k.h"
#include "neogeo.h"
#include "neogeo_load.h"
#include "neogeo_placa.h"
#include "planificador.h"
#include "neogeo_video.h"

static Neogeo g;

static int total, fallos;
#define CHECK(c) do { total++; if (!(c)) { fallos++; printf("FALLA l.%d: %s\n", __LINE__, #c); } } while (0)

#define ESPERA  0x200u      /* donde queda la CPU del programa inventado */

static void cargador(const char *dir)
{
    char err[512] = "", ruta[1024];
    CHECK(neogeo_cargar_set(&g, "no_existe", neogeo_roms.id, err, sizeof err) == 1 && strstr(err, "no se pudo abrir"));
    CHECK(neogeo_cargar_set(&g, dir, "no_es_de_aqui", err, sizeof err) == 1 && strstr(err, "set desconocido: no_es_de_aqui"));

    /* SSP 0x10F300, PC 0x200 y, ahí, un bucle */
    u8 imagen[0x400] = { 0x00, 0x10, 0xF3, 0x00, 0x00, 0x00, 0x02, 0x00 };
    imagen[ESPERA] = 0x60;
    imagen[ESPERA + 1] = 0xFE;
    snprintf(ruta, sizeof ruta, "%s/imagen.bin", dir);
    FILE *f = fopen(ruta, "wb");
    CHECK(f != NULL);
    if (!f) return;
    CHECK(fwrite(imagen, 1, 4, f) == 4);
    fclose(f);
    CHECK(neogeo_cargar_imagen(&g, ruta, err, sizeof err) == 1 && strstr(err, "de 8 a"));
    f = fopen(ruta, "wb");
    CHECK(f != NULL);
    if (!f) return;
    CHECK(fwrite(imagen, 1, sizeof imagen, f) == sizeof imagen);
    fclose(f);
    CHECK(neogeo_cargar_imagen(&g, ruta, err, sizeof err) == 0 && neogeo_es_imagen(&g));
}

static void encender(void)
{
    static const Upd4990aHora HORA = { 26, 1, 1, 5, 12, 0, 0 };
    g.dip = 0xFF;
    memset(g.sram, 0, sizeof g.sram);
    neogeo_encender(&g, &HORA);
}

/* Las señales del latch: A1 a A3 dicen cuál y A4, el valor */
static void latch(int n, int valor) { m68k_wr8(&g, 0x3A0001u + 2u * (u32)n + (valor ? 0x10u : 0u), 0); }

static void mapa(void)
{
    encender();
    CHECK(g.latch == 0);
    CHECK(m68k_rd16(&g, 0x000000) == 0x0010 && m68k_rd16(&g, 0x000002) == 0xF300);
    CHECK(m68k_rd16(&g, 0xC00000) == 0x0010);

    /* los primeros 128 bytes, de la BIOS o del cartucho según el latch */
    g.bios[0] = 0xAB;
    CHECK(m68k_rd16(&g, 0x000000) == 0xAB10);
    latch(NG_LATCH_VECTORES, 1);
    CHECK(ng_latch(&g, NG_LATCH_VECTORES) == 1 && m68k_rd16(&g, 0x000000) == 0x0010);
    latch(NG_LATCH_VECTORES, 0);
    CHECK(m68k_rd16(&g, 0x000000) == 0xAB10);
    g.bios[0] = 0;

    /* la RAM se repite, la ROM no se escribe y la ventana de bancos enseña el principio del programa */
    m68k_wr16(&g, 0x100010, 0x1234);
    CHECK(m68k_rd16(&g, 0x110010) == 0x1234 && m68k_rd16(&g, 0x1F0010) == 0x1234);
    m68k_wr16(&g, ESPERA, 0x4E71);
    CHECK(m68k_rd16(&g, ESPERA) == 0x60FE && m68k_rd16(&g, 0x200000 + ESPERA) == 0x60FE);

    /* la paleta: dos bancos de 8 KB, repetidos */
    m68k_wr16(&g, 0x400010, 0x1111);
    latch(NG_LATCH_PALETA, 1);
    m68k_wr16(&g, 0x400010, 0x2222);
    CHECK(m68k_rd16(&g, 0x400010) == 0x2222);
    latch(NG_LATCH_PALETA, 0);
    CHECK(m68k_rd16(&g, 0x400010) == 0x1111 && m68k_rd16(&g, 0x402010) == 0x1111);

    /* la RAM con pila solo se escribe con el latch */
    m68k_wr16(&g, 0xD00020, 0x5555);
    CHECK(m68k_rd16(&g, 0xD00020) == 0);
    latch(NG_LATCH_SRAM, 1);
    m68k_wr16(&g, 0xD00020, 0x5555);
    CHECK(m68k_rd16(&g, 0xD00020) == 0x5555 && m68k_rd16(&g, 0xD10020) == 0x5555);

    /* sin tarjeta de memoria, y lo que no tiene dispositivo se lee como la palabra en la que está el PC */
    CHECK(m68k_rd16(&g, 0x800000) == 0xFFFF);
    g.cpu.pc = ESPERA;
    const u32 antes = g.unmapped;
    CHECK(m68k_rd16(&g, 0x360000) == 0x60FE && m68k_rd16(&g, 0xE00000) == 0x60FE && g.unmapped == antes + 2);

    /* el reinicio baja todo el latch */
    neogeo_reiniciar(&g);
    CHECK(g.latch == 0);
}

static void entradas(void)
{
    encender();
    CHECK(m68k_rd16(&g, 0x300000) == 0xFFFF && m68k_rd16(&g, 0x340000) == 0xFFFF && m68k_rd16(&g, 0x380000) == 0xFFFF);
    neogeo_entradas(&g, 0x01, 0x02, 0, 0x01);
    CHECK(m68k_rd16(&g, 0x300000) == 0xFEFF);
    CHECK(m68k_rd16(&g, 0x340000) == 0xFDFF);
    CHECK(m68k_rd16(&g, 0x380000) == 0xFEFF);
    g.dip = 0xFE;
    CHECK(m68k_rd16(&g, 0x300000) == 0xFEFE);
    /* las monedas, activas bajas, en el byte bajo de 0x320000 */
    CHECK((m68k_rd16(&g, 0x320000) & 0x07) == 0x07);
    neogeo_entradas(&g, 0, 0, 0x01, 0);
    CHECK((m68k_rd16(&g, 0x320000) & 0x07) == 0x06);
}

static void video_y_sonido(void)
{
    encender();
    m68k_wr16(&g, 0x3C0000, 0x7000);                        /* la dirección, el módulo y dos datos */
    m68k_wr16(&g, 0x3C0004, 0x0002);
    m68k_wr16(&g, 0x3C0002, 0xABCD);
    m68k_wr16(&g, 0x3C0002, 0x1357);
    CHECK(g.vram[0x7000] == 0xABCD && g.vram[0x7002] == 0x1357);
    m68k_wr16(&g, 0x3C0000, 0x7000);
    CHECK(m68k_rd16(&g, 0x3C0000) == 0xABCD);
    CHECK(m68k_rd16(&g, 0x3C0004) == 0x0002);
    CHECK(neogeo_video_imagen(&g) != NULL);

    /* el latch llega al Z80 en el siguiente corte del reparto; aquí el Z80 no tiene programa y no lo lee */
    CHECK(!g.latch_pendiente);
    m68k_wr8(&g, 0x320000, 0x42);
    g.cpu.pc = ESPERA;
    plan_cuadro(&g);
    CHECK(g.latch_z80 == 0x42 && g.latch_pendiente);
    CHECK(m68k_rd16(&g, 0x320000) >> 8 == g.latch_68k);
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "uso: test_neogeo CARPETA\n");
        return 2;
    }
    cargador(argv[1]);
    mapa();
    entradas();
    video_y_sonido();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
