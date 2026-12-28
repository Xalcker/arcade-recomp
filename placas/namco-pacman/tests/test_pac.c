/*
 * Pruebas de la placa de Pac-Man sin las ROM de ningún juego: el cargador, el mapa del Z80 con sus espejos, las entradas, la IRQ, el perro
 * guardián y la imagen. Son las mismas para todos sus juegos: cada uno las corre con sus perfiles y su tabla de sets (compuertas.py, G1). Las
 * que usan tus ROM están en juegos/<id>/tests. Recibe una carpeta donde escribir.
 */
#include <stdio.h>
#include <string.h>

#include "bus_z80.h"
#include "pac_juego.h"
#include "pac_load.h"
#include "pac_placa.h"
#include "pac_video.h"

static Pac g;

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

/* Los archivos de cada set, con su CRC-32 y su SHA-1, se comparan con la ficha y con tus ROM en juegos/<id>/tests */
static void t_sets(const char *carpeta)
{
    for (int i = 0; i < pac_roms.n; i++) {
        const ArcadeSet *s = &pac_roms.sets[i];
        const PacPerfil *p = &pac_juego.perfiles[pac_perfil_de(s->set)];
        CHECK(roms_fin(&pac_roms, s, PAC_REG_PROG) <= (p->rom_alta ? PAC_ROM_TAM : PAC_ROM_BLOQUE), "%s: el programa no cabe", s->set);
        CHECK(roms_fin(&pac_roms, s, PAC_REG_GFX) == PAC_GFX_TAM, "%s: gráficos", s->set);
        CHECK(roms_fin(&pac_roms, s, PAC_REG_PROMS) == PAC_PROMS_TAM, "%s: colores", s->set);
        CHECK(roms_fin(&pac_roms, s, PAC_REG_ONDAS) == PAC_ONDAS_TAM, "%s: ondas", s->set);
    }

    char err[512] = "";
    memset(g.rom, 0x55, sizeof g.rom);
    CHECK(pac_cargar_set(&g, carpeta, "no_es_de_aqui", err, sizeof err) == 1 && strstr(err, "set desconocido: no_es_de_aqui"),
          "un set que no está en la tabla: «%s»", err);
    CHECK(pac_cargar_set(&g, "no_existe", pac_roms.id, err, sizeof err) == 1 && strstr(err, "no se pudo abrir"),
          "sin carpeta: «%s»", err);
    CHECK(g.rom[0] == 0x55 && g.rom[PAC_ROM_TAM - 1] == 0x55, "y no se toca la ROM que hubiera");
}

/* Los perfiles del juego: los sets que nombran existen y ninguno está en dos, y lo que dicen los cables es posible */
static void t_perfiles(void)
{
    CHECK(pac_juego.n_perfiles > 0 && !pac_juego.perfiles[0].sets, "el primero es el de los sets que no se nombran");
    int nombrados = 0;
    for (int i = 1; i < pac_juego.n_perfiles; i++) {
        const char *s = pac_juego.perfiles[i].sets;
        CHECK(s != NULL, "el perfil %d no dice sus sets", i);
        while (s && *s) {
            const size_t n = strcspn(s, " ");
            char set[64] = "";
            memcpy(set, s, n < sizeof set ? n : sizeof set - 1);
            int esta = 0;
            for (int k = 0; k < pac_roms.n; k++) esta += !strcmp(set, pac_roms.sets[k].set);
            CHECK(esta == 1 && pac_perfil_de(set) == i, "%s: no es un set del juego, o está en dos perfiles", set);
            nombrados++;
            s += n + strspn(s + n, " ");
        }
    }
    CHECK(nombrados < pac_roms.n || pac_juego.n_perfiles == 1, "el primer perfil no lo usa ningún set");
    static const u32 TAM[PAC_REGIONES] = { PAC_ROM_TAM, PAC_GFX_TAM, PAC_PROMS_TAM, PAC_ONDAS_TAM };
    for (int i = 0; i < pac_juego.n_perfiles; i++) for (int k = 0; k < pac_juego.perfiles[i].n_tramos; k++) {
        const PacTramo *p = &pac_juego.perfiles[i].tramos[k];
        const PacCables *c = p->cables;
        CHECK(p->region < PAC_REGIONES && p->desde + p->tam <= TAM[p->region] && (c->grupo < 2 || p->tam % c->grupo == 0),
              "perfil %d, tramo %d: no cabe en su región", i, k);
        unsigned vistos = 0;
        u64 bytes = 0;
        for (int b = 0; b < 8; b++) vistos |= 1u << c->bits[0].de[b];
        for (int b = 0; b < c->grupo; b++) bytes |= (u64)1 << c->orden[b];
        CHECK(vistos == 0xFF && (c->grupo < 2 || bytes == ~(u64)0 >> (64 - c->grupo)), "perfil %d, tramo %d: una línea va a dos sitios", i, k);
    }
}

static void t_imagen(const char *carpeta)
{
    static const u8 bytes[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    char ruta[1024], err[512] = "";
    snprintf(ruta, sizeof ruta, "%s/imagen.bin", carpeta);
    FILE *f = fopen(ruta, "wb");
    CHECK(f != NULL, "no se pudo escribir %s", ruta);
    if (!f) return;
    fwrite(bytes, 1, sizeof bytes, f);
    fclose(f);
    memset(&g, 0xAA, sizeof g);
    CHECK(pac_cargar_imagen(&g, ruta, err, sizeof err) == 0, "imagen de 8 bytes: «%s»", err);
    CHECK(g.rom[7] == 8 && g.rom[8] == 0 && g.rom[0x4000] == 0 && g.gfx[0] == 0, "la imagen va al principio y lo demás queda en 0");
    CHECK(g.rom[0x8000] == 1 && g.rom[0x8007] == 8, "en 0x8000 se repite");
    CHECK(!memcmp(g.dsw, pac_perfil(&g)->dsw, sizeof g.dsw), "con los interruptores de fábrica: %02x %02x", g.dsw[0], g.dsw[1]);
    memset(&g, 0, sizeof g);
}

static u8 lee(u16 a) { return z80_read(&g, a); }

/* Cada dirección, contra una cuenta aparte de lo que decodifica la placa: qué hay y a dónde va a parar lo que se escribe */
static void t_mapa(void)
{
    CHECK(!bus_z80_error(&z80_mapa), "%s", bus_z80_error(&z80_mapa));
    CHECK(!bus_z80_error(&z80_puertos), "%s", bus_z80_error(&z80_puertos));

    for (u32 i = 0; i < PAC_ROM_TAM; i++) g.rom[i] = (u8)(i * 7 + (i >> 8));
    pac_encender(&g);
    g.dsw[0] = 0xC9;
    g.dsw[1] = 0x36;
    const u16 reposo = pac_mandos_de(&g)->reposo;
    int malas = 0;
    for (u32 a = 0; a < 0x10000; a++) {
        const u32 b = a & 0x5FFF;               /* con el bit 14 en 1 no se miran el 13 ni el 15 */
        u8 debe;
        if (!(a & 0x4000)) debe = g.rom[a];
        else if (b < 0x4800 || (b >= 0x4C00 && b < 0x5000)) {
            debe = (u8)(a ^ a >> 8);
            z80_write(&g, (u16)a, debe);
            if (g.ram[b - PAC_RAM_BASE] != debe) malas++;
        }
        else if (b < 0x5000) debe = pac_mapa_de(&g)->nadie;
        else debe = (u8[]){ (u8)reposo, (u8)(reposo >> 8), 0xC9, 0x36 }[b >> 6 & 3];
        if (lee((u16)a) != debe) {
            if (!malas++) printf("0x%04X: se lee %02X y debe ser %02X\n", (unsigned)a, lee((u16)a), debe);
        }
    }
    CHECK(malas == 0, "%d direcciones no son lo que dice el mapa", malas);
    CHECK(g.unmapped == 0, "%u lecturas sin dispositivo: el mapa llena los 64 KB", (unsigned)g.unmapped);
    z80_write(&g, 0x1234, (u8)~g.rom[0x1234]);
    CHECK(g.unmapped == 1 && lee(0x1234) == g.rom[0x1234], "escribir en la ROM no hace nada, y se cuenta");
}

/* Dónde escribe el juego esos registros (PacMapa) */
static u16 del_sonido(unsigned r) { return (u16)(0x5000u + pac_mapa_de(&g)->sonido + r); }
static u16 de_los_sprites(unsigned r) { return (u16)(0x5000u + pac_mapa_de(&g)->sprites + r); }
static u16 de_la_irq(void) { return (u16)(0x5000u + pac_mapa_de(&g)->irq); }

/* Los registros que solo se escriben, en su dirección y en un espejo */
static void t_registros(void)
{
    pac_encender(&g);
    for (u16 i = 0; i < 8; i++) {
        z80_write(&g, (u16)(0x5000 + i), 0xFF);
        CHECK(g.latch == 1u << i, "salida %d del latch: %02X", i, g.latch);
        z80_write(&g, (u16)(0xFF38 + i), 0xFE);
        CHECK(g.latch == 0, "se apaga con el bit 0, en el espejo: %02X", g.latch);
    }
    for (u16 i = 0; i < 0x20; i++) z80_write(&g, del_sonido(i), (u8)(0x50 + i));
    for (u16 i = 0; i < 0x10; i++) z80_write(&g, (u16)(de_los_sprites(i) | 0x2100), (u8)(0xA0 + i));
    int mal = 0;
    for (u8 i = 0; i < 0x20; i++) mal += g.sonido.wsg.reg[i] != (i & 0x0F);
    for (u8 i = 0; i < 0x10; i++) mal += g.sprites_xy[i] != 0xA0 + i;
    CHECK(mal == 0, "%d registros del sonido (de 4 bits) o de los sprites", mal);
    z80_out(&g, 0x1200, 0xFC);
    CHECK(g.vector == 0xFC && pac_vector(&g) == 0xFC, "el puerto 0 es el vector: %02X", g.vector);
    const u8 cual = g.perfil;
    for (int i = 0; i < pac_juego.n_perfiles; i++) {
        const PacPerfil *p = &pac_juego.perfiles[i];
        g.perfil = (u8)i;
        for (int v = 1; v < 0x100; v++) {
            const int de = v == p->vector[0][0] ? 0 : v == p->vector[1][0] ? 1 : -1;
            z80_out(&g, 0, (u8)v);
            if (g.vector != (de < 0 ? v : p->vector[de][1])) CHECK(0, "perfil %d: escribe %02X y queda %02X", i, v, g.vector);
        }
    }
    g.perfil = cual;
    z80_out(&g, 0, 0xFC);
    const u32 antes = g.unmapped;
    z80_out(&g, 1, 0x55);
    CHECK(g.vector == 0xFC && g.unmapped == antes + 1, "los demás puertos no son nada");
}

/* Cada mando cambia sus líneas y nada más, en los de cada perfil */
static u16 los_dos(void) { return (u16)(PAC_IN0(lee(0x5000)) | PAC_IN1(lee(0x5040))); }
static void t_entradas(void)
{
    static const u8 PALANCA[4] = { 0x01, 0x08, 0x02, 0x04 };        /* arriba, abajo, izquierda y derecha */
    const u8 cual = g.perfil;
    pac_encender(&g);
    for (int i = 0; i < pac_juego.n_perfiles; i++) {
        g.perfil = (u8)i;
        const PacMandos *m = pac_mandos_de(&g);
        for (int j = 0; j < 4; j++) {
            pac_entradas(&g, (u8)(1u << j), 0, 0, 0);
            CHECK(los_dos() == (m->reposo ^ PAC_IN0(PALANCA[j])), "perfil %d: palanca 1, control %d: %04X", i, j, los_dos());
            pac_entradas(&g, 0, (u8)(1u << j), 0, 0);
            CHECK(los_dos() == (m->reposo ^ PAC_IN1(PALANCA[j])), "perfil %d: palanca 2, control %d: %04X", i, j, los_dos());
        }
        for (int j = 0; j < 2; j++) {
            pac_entradas(&g, j ? 0 : PAC_BOTON, j ? PAC_BOTON : 0, 0, 0);
            CHECK(los_dos() == (m->reposo ^ m->boton[j]), "perfil %d: botón %d: %04X", i, j, los_dos());
            pac_entradas(&g, 0, 0, (u8)(1u << j), 0);
            CHECK(los_dos() == (m->reposo ^ m->moneda[j]), "perfil %d: moneda %d: %04X", i, j, los_dos());
            pac_entradas(&g, 0, 0, 0, (u8)(1u << j));
            CHECK(los_dos() == (m->reposo ^ m->start[j]), "perfil %d: Start %d: %04X", i, j, los_dos());
        }
        pac_entradas(&g, 0, 0, 4, 0);
        CHECK(los_dos() == (m->reposo ^ m->credito), "perfil %d: crédito de servicio: %04X", i, los_dos());
        pac_entradas(&g, 0, 0, 0, 0);
        g.servicio = 1;
        CHECK(los_dos() == (m->reposo ^ m->prueba), "perfil %d: el interruptor de prueba: %04X", i, los_dos());
        g.servicio = 0;
    }
    g.perfil = cual;
}

/* Un programa en 0x0000 y su rutina de IRQ en 0x0038 (IM 1). Donde escriben en 0x5000, lo hacen en la salida del latch que abre la IRQ */
static void programar(const u8 *programa, size_t n, const u8 *rutina, size_t m)
{
    memset(g.rom, 0, sizeof g.rom);
    memcpy(g.rom, programa, n);
    memcpy(g.rom + 0x38, rutina, m);
    for (int i = 0; i < 0x80; i++) if (g.rom[i] == 0x32 && !g.rom[i + 1] && g.rom[i + 2] == 0x50) g.rom[i + 1] = (u8)de_la_irq();
    pac_encender(&g);
}
#define PROGRAMAR(p, r) programar(p, sizeof (p), r, sizeof (r))
static void correr(int n) { while (n--) plan_cuadro(&g); }

/* Lo que se midió en MAME con estos mismos programas */
static void t_irq(void)
{
    /* di / ld sp,4FC0 / im 1 / ld a,1 / ld (5000),a / ei / 0F: ld (50C0),a / jr 0F */
    static const u8 ABIERTA[] = { 0xF3, 0x31, 0xC0, 0x4F, 0xED, 0x56, 0x3E, 0x01, 0x32, 0x00, 0x50, 0xFB, 0x32, 0xC0, 0x50, 0x18, 0xFB };
    static const u8 VUELVE[] = { 0xFB, 0xC9 };                          /* ei / ret */
    /* push af / xor a / ld (5000),a / ld a,1 / ld (5000),a / pop af / ei / ret */
    static const u8 RECONOCE[] = { 0xF5, 0xAF, 0x32, 0x00, 0x50, 0x3E, 0x01, 0x32, 0x00, 0x50, 0xF1, 0xFB, 0xC9 };

    PROGRAMAR(ABIERTA, RECONOCE);
    correr(10);
    CHECK(g.plan.pedidas[1] == 9 && g.plan.atendidas[1] == 9, "una por vblank, y el del encendido no se ve: %u y %u",
          (unsigned)g.plan.pedidas[1], (unsigned)g.plan.atendidas[1]);
    PROGRAMAR(ABIERTA, VUELVE);
    correr(2);
    CHECK(g.plan.pedidas[1] == 1 && g.plan.atendidas[1] > 100, "sin reconocerla, vuelve a entrar: %u", (unsigned)g.plan.atendidas[1]);
    z80_out(&g, 0, 0xFC);
    CHECK(g.plan.irq_pend == 2, "escribir el vector no la suelta");
    z80_write(&g, de_la_irq(), 0);
    CHECK(g.plan.irq_pend == 0, "apagar el bit 0 del latch, sí");
    correr(1);
    CHECK(g.plan.pedidas[1] == 1, "y con el latch apagado no se pide");
}

static void t_perro(void)
{
    static const u8 NUNCA[] = { 0xF3, 0x18, 0xFE };                     /* di / jr 01 */
    static const u8 NADA[] = { 0xC9 };
    PROGRAMAR(NUNCA, NADA);
    correr(16);
    CHECK(g.plan.reinicios == 0, "aguanta 15 vblanks sin que nadie lo toque");
    z80_write(&g, del_sonido(0x15), 9);
    const u8 altavoz = pac_mapa_de(&g)->altavoz, siempre = altavoz == PAC_SIN_SALIDA;
    CHECK(g.sonido.wsg.encendido == siempre, "al encender la placa");
    if (!siempre) z80_write(&g, (u16)(0x5000u + altavoz), 1);
    CHECK(g.sonido.wsg.encendido, "su salida del latch enciende el sonido");
    g.latch = 0xFF;
    g.ram[0] = 0x5A;
    g.cpu.b = 0x77;
    correr(1);
    CHECK(g.plan.reinicios == 1 && g.latch == 0 && g.ram[0] == 0x5A && g.cpu.b == 0x77,
          "reinicia en el 16: apaga el latch y no toca la memoria ni los registros");
    CHECK(g.sonido.wsg.encendido == siempre && g.sonido.wsg.reg[0x15] == 9, "el sonido se apaga y conserva sus registros");
    CHECK(g.cuadros == 17 && g.plan.fin == plan_ciclo(&g.plan, 17, 0), "y el cuadro sigue");
    correr(14);
    z80_write(&g, 0x50C0, 0);
    correr(15);
    CHECK(g.plan.reinicios == 1, "un toque lo vuelve a contar");
    correr(1);
    CHECK(g.plan.reinicios == 2, "%u reinicios", (unsigned)g.plan.reinicios);
}

/* La imagen con gráficos inventados: la loseta n es toda del color n & 3, y con la paleta p, el color de la PROM es p & 15 */
static u8 rgb[PAC_ALTO * PAC_ANCHO * 3];
static u8 rojo(int x, int y) { return rgb[3 * (y * PAC_ANCHO + x)]; }

static void t_video(void)
{
    memset(g.rom, 0, sizeof g.rom);
    pac_encender(&g);
    memset(g.gfx, 0, sizeof g.gfx);
    memset(g.gfx + 16, 0xFF, 16);                                       /* la loseta 1, toda del color 3 */
    memset(g.gfx + 0x1000 + 64, 0xFF, 64);                              /* y el sprite 1 */
    memset(g.proms, 0, sizeof g.proms);
    g.proms[1] = 0x07;                                                  /* el color 1, rojo entero; el 2, a medias */
    g.proms[2] = 0x01;
    g.proms[0x20 + 4 * 1 + 3] = 1;                                      /* la paleta 1 da el 1 y la 2, el 2 */
    g.proms[0x20 + 4 * 2 + 3] = 2;
    plan_cuadro_inicio(&g);
    static const struct { u16 dir; int col, fila; } SITIOS[] = {        /* medido en MAME */
        { 0x4040, 2, 0 }, { 0x405F, 33, 0 }, { 0x43A0, 2, 27 }, { 0x43C2, 0, 0 }, { 0x43DD, 0, 27 }, { 0x4002, 34, 0 }, { 0x403D, 35, 27 },
    };
    for (size_t i = 0; i < sizeof SITIOS / sizeof *SITIOS; i++) {
        const int x = 8 * SITIOS[i].col, y = 8 * SITIOS[i].fila;
        z80_write(&g, SITIOS[i].dir, 1);
        z80_write(&g, (u16)(SITIOS[i].dir + 0x400), 1);
        pac_video_dibujar(&g, rgb);
        CHECK(rojo(x, y) == 0xFF && rojo(x + 7, y + 7) == 0xFF, "la loseta %04X va en la columna %d y la fila %d", SITIOS[i].dir, SITIOS[i].col,
              SITIOS[i].fila);
        const u8 volteo = pac_mapa_de(&g)->volteo;
        if (volteo != PAC_SIN_SALIDA) {
            z80_write(&g, (u16)(0x5000u + volteo), 1);
            pac_video_dibujar(&g, rgb);
            CHECK(rojo(PAC_ANCHO - 1 - x, PAC_ALTO - 1 - y) == 0xFF, "y con el volteo, en la esquina contraria");
            z80_write(&g, (u16)(0x5000u + volteo), 0);
        }
        z80_write(&g, SITIOS[i].dir, 0);
    }
    /* El sprite 3 en x = 272 - 172, y = 131 - 31. El 0 va encima, y un píxel más abajo si sale corrido */
    const PacMapa *m = pac_mapa_de(&g);
    const u8 en_x = m->girados ? 100 : 172, en_y = m->girados ? 140 : 131;
    z80_write(&g, 0x4FF6, 1 << 2);
    z80_write(&g, 0x4FF7, 1);
    z80_write(&g, de_los_sprites(6), en_y);
    z80_write(&g, de_los_sprites(7), en_x);
    pac_video_dibujar(&g, rgb);
    CHECK(rojo(100, 100) == 0xFF && rojo(115, 115) == 0xFF && !rojo(99, 100) && !rojo(100, 99) && !rojo(116, 115) && !rojo(115, 116), "el sprite 3");
    z80_write(&g, 0x4FF0, 1 << 2);
    z80_write(&g, 0x4FF1, 2);
    z80_write(&g, de_los_sprites(0), en_y);
    z80_write(&g, de_los_sprites(1), en_x);
    pac_video_dibujar(&g, rgb);
    CHECK(rojo(100, 100) == (m->corridos ? 0xFF : 0x21) && rojo(100, 101) == 0x21 && rojo(115, 115) == 0x21 && rojo(115, 116) == (m->corridos ? 0x21 : 0),
          "el sprite 0 tapa al 3 y sale corrido, o no");
}

/* Lo que se escribe después del corte del cuadro, en la misma instrucción, no sale en su imagen */
static void t_corte(void)
{
    static const u8 LD_NN_A[] = { 0x32, 0x40, 0x40 };                   /* ld (4040),a: escribe en su ciclo 10 */
    memset(g.rom, 0, sizeof g.rom);
    memcpy(g.rom, LD_NN_A, sizeof LD_NN_A);
    for (int tarde = 0; tarde < 2; tarde++) {
        pac_encender(&g);
        plan_cuadro_inicio(&g);
        z80_write(&g, 0x4440, 1);
        g.cpu.a = 1;
        g.cyc = g.plan.fin - 11u + (unsigned)tarde;
        z80_step(&g, &g.cpu);
        pac_video_dibujar(&g, rgb);
        CHECK(g.ram[0x40] == 1 && g.corte.tardes == tarde && rojo(16, 0) == (tarde ? 0 : 0xFF), "escribir %s: %d, %02X",
              tarde ? "en el corte" : "un ciclo antes", g.corte.tardes, rojo(16, 0));
    }
}

int main(int argc, char **argv)
{
    const char *carpeta = argc > 1 ? argv[1] : ".";
    t_sets(carpeta);
    t_perfiles();
    t_imagen(carpeta);
    t_mapa();
    t_registros();
    t_entradas();
    t_irq();
    t_perro();
    t_video();
    t_corte();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
