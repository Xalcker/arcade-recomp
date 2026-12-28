/*
 * Pruebas de z80_tramos.h, sin MAME. Sin argumentos: un programa inventado corre de una vez y en tramos al azar, y tiene que hacer los mismos accesos
 * en los mismos ciclos; dónde se para, el corte de un tramo y las líneas. Con «--accesos», corre los casos que recibe, de una instrucción, y escribe
 * sus accesos, para compararlos con las SingleStepTests (test_z80_tramos.py).
 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "z80_tramos.h"

typedef struct Placa {
    Z80Tramos t;
    uint8_t  mem[0x10000];
    uint32_t suma;              /* de los accesos: qué, dónde y cuándo */
    uint32_t accesos;
    int      corta;             /* escribir en esa dirección corta el tramo; -1, ninguna */
    uint64_t ult;
    uint8_t  puerto;            /* lo que se lee en todos los puertos */
    struct { uint64_t ciclo; unsigned que; uint16_t a; uint8_t v; } lista[8];   /* los últimos accesos */
    int      es_en;             /* el ciclo de la E/S en curso dentro de su instrucción (Z80_IO_AT) */
    int      con_es;            /* 1: los puertos van por tramos, como los de una placa que habla por ellos */
} Placa;

static Placa g, otra;

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

static void anotar(Placa *p, unsigned que, uint16_t a, uint8_t v)
{
    const uint64_t c = p->t.acceso;
    p->suma = (p->suma ^ (uint32_t)(c * 2654435761u) ^ (que << 24 | (uint32_t)a << 8 | v)) * 16777619u;
    p->lista[p->accesos % 8].ciclo = c;
    p->lista[p->accesos % 8].que = que;
    p->lista[p->accesos % 8].a = a;
    p->lista[p->accesos % 8].v = v;
    p->accesos++;
    p->ult = c;
}

uint8_t z80_read(struct Placa *p, uint16_t a)
{
    int nuevo;
    const int n = z80_tramos_turno(&p->t, &nuevo);
    if (n < 0) return 0;
    if (nuevo) {
        p->t.paso.leido[n] = p->mem[a];
        anotar(p, 1, a, p->mem[a]);
    }
    return p->t.paso.leido[n];
}

void z80_write(struct Placa *p, uint16_t a, uint8_t v)
{
    int nuevo;
    if (z80_tramos_turno(&p->t, &nuevo) < 0 || !nuevo) return;
    z80_tramos_orden(&p->t, &a, &v);
    p->mem[a] = v;
    anotar(p, 2, a, v);
    if (a == p->corta) z80_tramos_cortar(&p->t);
}

/* El ciclo de máquina de una E/S empieza dos antes del que dice el núcleo, que es el de las SingleStepTests */
void prueba_es_en(struct Placa *p, int t) { p->es_en = t - 2; }

uint8_t z80_in(struct Placa *p, uint16_t a)
{
    if (!p->con_es) return p->puerto;
    int nuevo;
    const int n = z80_tramos_turno_es(&p->t, p->es_en, &nuevo);
    if (n < 0) return 0;
    if (nuevo) {
        p->t.paso.leido[n] = p->puerto++;
        anotar(p, 3, a, p->t.paso.leido[n]);
    }
    return p->t.paso.leido[n];
}

void z80_out(struct Placa *p, uint16_t a, uint8_t v)
{
    if (!p->con_es) return;
    int nuevo;
    if (z80_tramos_turno_es(&p->t, p->es_en, &nuevo) < 0 || !nuevo) return;
    anotar(p, 4, a, v);
}

static void programa(Placa *p, const char *hex)
{
    memset(p, 0, sizeof *p);
    p->corta = -1;
    uint16_t a = 0;
    for (unsigned v; sscanf(hex, "%2x", &v) == 1; hex += 2) {
        p->mem[a++] = (uint8_t)v;
        while (hex[2] == ' ') hex++;
    }
    z80_tramos_encender(&p->t);
}

/* Corre en tramos de `largo` ciclos (0: al azar, de 1 a 40) hasta pasar del ciclo `fin` */
static uint64_t correr(Placa *p, uint64_t desde, uint64_t fin, uint32_t largo)
{
    while (desde < fin) {
        const uint32_t n = largo ? largo : 1u + (uint32_t)rand() % 40u, falta = (uint32_t)(fin - desde);
        const uint32_t hizo = z80_tramos_correr(p, &p->t, desde, n < falta ? n : falta);
        /* lo más que se pasa es la entrada a una IRQ, que empieza con 7 ciclos seguidos */
        CHECK(hizo >= (n < falta ? n : falta) && hizo < (n < falta ? n : falta) + 7u, "el tramo de %u corre %u", n, hizo);
        desde += hizo;
    }
    return desde;
}

/* Con de todo: pila, CALL, IX, CB, bloques, EX (SP),HL y saltos */
static const char VARIADO[] =
    "310090 210080 110081 011000 EDB0 DD210082 DD7E05 DD3605 77 DD3405 DDCB05C6 DDE5 E3 E1 CB46 CB16 ED67 CD4000 05 20FD 100E 00 00 00 00 00 00 00 "
    "00 00 00 00 00 00 00 C30000 00 00 00 00 00 F5 34 35 2A0080 220280 F1 ED530480 ED5B0480 C8 C9";

static void t_tramos(void)
{
    programa(&g, VARIADO);
    const uint64_t uno = correr(&g, 0, 200000, 200000);
    CHECK(g.accesos > 40000 && uno >= 200000 && uno < 200005, "corre: %u accesos hasta %llu", g.accesos, (unsigned long long)uno);
    for (int i = 0; i < 6; i++) {
        programa(&otra, VARIADO);
        srand((unsigned)i);
        const uint64_t fin = correr(&otra, 0, 200000, i < 3 ? (uint32_t)i * 2u + 1u : 0u);
        CHECK(fin == uno && otra.suma == g.suma && otra.accesos == g.accesos, "en tramos, los mismos accesos en los mismos ciclos: %u y %u",
              otra.accesos, g.accesos);
        CHECK(!memcmp(otra.mem, g.mem, sizeof g.mem) && otra.t.cyc == g.t.cyc && otra.t.paso.a_medias == g.t.paso.a_medias, "y todo queda igual");
        CHECK(!memcmp(&otra.t.cpu, &g.t.cpu, offsetof(Z80, irq)), "también los registros");
    }
}

/* Dónde se para: LD A,(8000) son 4, 3, 3 y 3 */
static void t_para(void)
{
    static const uint8_t PARA[] = { 0, 2, 2, 4, 4, 7, 7, 7, 10, 10, 10, 13, 13, 13 };
    for (uint32_t n = 1; n <= 13; n++) {
        programa(&g, "3A0080 00");
        const uint32_t hizo = z80_tramos_correr(&g, &g.t, 0, n);
        CHECK(hizo == PARA[n], "con %u ciclos para en %u, no en %u", n, PARA[n], hizo);
        CHECK(g.accesos == (n > 10 ? 4u : n > 7 ? 3u : n > 4 ? 2u : 1u), "y hace %u accesos", g.accesos);
    }
    /* INC HL (6): los dos últimos son internos, de uno en uno */
    programa(&g, "23 00");
    CHECK(z80_tramos_correr(&g, &g.t, 0, 5) == 5 && g.t.cyc == 6 && g.t.cpu.l == 1, "la instrucción ya pasó aunque falte un ciclo");
    CHECK(z80_tramos_correr(&g, &g.t, 5, 1) == 1 && g.accesos == 1, "que se cumple en el siguiente");
    CHECK(z80_tramos_correr(&g, &g.t, 6, 1) == 2 && g.accesos == 2 && g.ult == 6, "y la que sigue empieza en el 6");
}

/* De un NOP que se para en el 2, ya hecho, faltan dos ciclos que van juntos. Con el tramo siguiente de uno llega al 4 */
static void t_media_lectura(void)
{
    programa(&g, "00 00 23 00");
    CHECK(z80_tramos_correr(&g, &g.t, 0, 1) == 2 && z80_tramos_correr(&g, &g.t, 2, 1) == 2, "la segunda mitad no se parte: %llu",
          (unsigned long long)g.t.hasta);
    CHECK(z80_tramos_correr(&g, &g.t, 4, 1) == 2, "otra vez en la mitad");
    CHECK(z80_tramos_correr(&g, &g.t, 1000, 1) == 2 && z80_tramos_correr(&g, &g.t, 1002, 1) == 2 && g.ult == 1002, "tampoco tras una parada: %llu",
          (unsigned long long)g.ult);
    CHECK(z80_tramos_correr(&g, &g.t, 1004, 1) == 2 && z80_tramos_correr(&g, &g.t, 1006, 1) == 1, "los internos de INC HL, sí");
}

static void t_corte(void)
{
    programa(&g, "3E55 320080 320180 18F6");
    g.corta = 0x8000;
    CHECK(z80_tramos_correr(&g, &g.t, 0, 100) == 20 && g.ult == 17, "tras el acceso que corta (el 17) termina sus tres ciclos");
    CHECK(z80_tramos_correr(&g, &g.t, 20, 13) == 13 && g.mem[0x8001] == 0x55 && g.ult == 30, "y luego sigue");
    programa(&g, "310090 210080 34 E5 18FC");              /* INC (HL) lee y escribe: no se repite lo leído */
    g.corta = 0x8000;
    const uint32_t a = z80_tramos_correr(&g, &g.t, 0, 27);
    g.mem[0x8000] = 0x70;                                   /* cambia mientras está a la mitad */
    z80_tramos_correr(&g, &g.t, a, 30);
    CHECK(g.mem[0x8000] == 0x01, "la que quedó a medias recuerda lo que leyó: %02X", g.mem[0x8000]);
    /* Parada a la mitad de LD A,(8000), entre el ciclo 7 y el 1000: le faltan los accesos del 7 y del 10 */
    programa(&g, "3A0080 00");
    g.mem[0x8000] = 0x21;
    CHECK(z80_tramos_correr(&g, &g.t, 0, 7) == 7 && g.accesos == 2, "a la mitad");
    CHECK(z80_tramos_correr(&g, &g.t, 1000, 6) == 6 && g.accesos == 4 && g.ult == 1003 && g.t.cpu.a == 0x21 && g.t.cyc == 1006,
          "tras una parada sigue donde iba: %llu", (unsigned long long)g.ult);
}

static void t_lineas(void)
{
    /* EI y un bucle; la NMI, en 0x66, cuenta en B y la IRQ, en 0x38, en C */
    programa(&g, "310090 ED56 FB 18FE");
    memcpy(g.mem + 0x38, "\x0C\xFB\xC9", 3);
    memcpy(g.mem + 0x66, "\x04\xED\x45", 3);
    uint64_t t = correr(&g, 0, 100, 0);
    z80_tramos_nmi(&g.t, 1);
    t = correr(&g, t, 200, 0);
    CHECK(g.t.cpu.b == 1, "la NMI se atiende una vez aunque siga puesta: %d", g.t.cpu.b);
    z80_tramos_nmi(&g.t, 0);
    t = correr(&g, t, 300, 0);
    z80_tramos_nmi(&g.t, 1);
    z80_tramos_nmi(&g.t, 0);
    t = correr(&g, t, 400, 0);
    CHECK(g.t.cpu.b == 2, "y otra cuando vuelve a subir, aunque ya haya bajado: %d", g.t.cpu.b);
    g.t.irq = 1;
    t = correr(&g, t, 1000, 0);
    CHECK(g.t.cpu.c > 10, "la IRQ, mientras siga puesta: %d", g.t.cpu.c);
    g.t.irq = 0;
    const int c = g.t.cpu.c;
    t = correr(&g, t, 1100, 0);
    CHECK(g.t.cpu.c <= c + 1, "y no más");

    /* La entrada también se parte: las dos escrituras de la NMI van en los ciclos 5 y 8 */
    programa(&g, "310090 18FE");
    g.mem[0x66] = 0x76;
    t = correr(&g, 0, 10, 10);
    z80_tramos_nmi(&g.t, 1);
    t = correr(&g, t, 16, 1);
    CHECK(t == 18 && g.ult == 15 && g.t.paso.a_medias && g.t.paso.hechos == 1, "a la mitad de la entrada: %llu", (unsigned long long)g.ult);
    correr(&g, t, 200, 3);
    CHECK(g.t.cpu.halted && g.t.cpu.pc == 0x67 && g.mem[0x8FFE] == 0x03 && g.mem[0x8FFF] == 0x00 && g.t.cpu.sp == 0x8FFE, "y llega a su rutina: %04X", g.t.cpu.pc);

    g.t.cpu.a = 0x12;
    z80_tramos_reiniciar(&g.t, 500);
    CHECK(!g.t.cpu.pc && !g.t.cpu.halted && g.t.cpu.a == 0x12 && g.t.cpu.sp == 0x8FFE && g.t.cyc == 500, "el reset deja los registros");
}

/* Con puertos: OUT (n),A; IN A,(n); OUT (C),r; IN r,(C); INI, OUTI, INIR y OTIR; y OUT con un prefijo DD delante */
static const char CON_PUERTOS[] =
    "310090 210080 3E55 D304 DB00 010708 ED51 ED58 EDA2 EDA3 0603 EDB2 0603 EDB3 DDD308 C30000";

static void correr_es(Placa *p, uint32_t largo, unsigned semilla)
{
    programa(p, CON_PUERTOS);
    p->con_es = 1;
    srand(semilla);
    correr(p, 0, 20000, largo);
}

static void t_puertos(void)
{
    correr_es(&g, 20000, 0);
    CHECK(g.accesos > 1000, "corre con puertos: %u accesos", g.accesos);
    for (int i = 0; i < 8; i++) {
        correr_es(&otra, i < 4 ? (uint32_t)i + 1u : 0u, (unsigned)i);
        CHECK(otra.suma == g.suma && otra.accesos == g.accesos && otra.puerto == g.puerto,
              "en tramos, los mismos accesos a puertos y memoria en los mismos ciclos: %u y %u", otra.accesos, g.accesos);
        CHECK(!memcmp(otra.mem, g.mem, sizeof g.mem) && !memcmp(&otra.t.cpu, &g.t.cpu, offsetof(Z80, irq)), "y todo queda igual");
    }
    /* OUT (n),A: 4, 3 y 4. El puerto, en el ciclo 7; si el tramo se acaba antes, no se escribe */
    programa(&g, "D304 00");
    g.con_es = 1;
    CHECK(z80_tramos_correr(&g, &g.t, 0, 7) == 7 && g.accesos == 2, "a la mitad no escribe el puerto");
    CHECK(z80_tramos_correr(&g, &g.t, 7, 1) >= 1 && g.accesos == 3 && g.ult == 7, "lo escribe en el 7: %llu", (unsigned long long)g.ult);
}

/* Cada línea: cuántos accesos y lo que dio cada uno. Escribe el ciclo de cada uno */
/* Cada línea: los registros, el valor del puerto, los ciclos que dura y la memoria (cuántos bytes y, de cada uno, dirección y valor). La corre de una
 * vez, y otra en tramos de un ciclo */
static int accesos(void)
{
    unsigned r[27], m[2 * 16], n;
    for (;;) {
        for (int i = 0; i < 27; i++)
            if (scanf("%u", &r[i]) != 1) return i != 0;
        n = r[26];
        if (n > 16) return 1;
        for (unsigned i = 0; i < 2 * n; i++)
            if (scanf("%u", &m[i]) != 1) return 1;
        for (int de_uno = 0; de_uno < 2; de_uno++) {
            Placa *p = de_uno ? &otra : &g;
            programa(p, "");
            p->t.cpu = (Z80){
                .a = (uint8_t)r[0], .b = (uint8_t)r[1], .c = (uint8_t)r[2], .d = (uint8_t)r[3], .e = (uint8_t)r[4], .f = (uint8_t)r[5],
                .h = (uint8_t)r[6], .l = (uint8_t)r[7], .i = (uint8_t)r[8], .r = (uint8_t)r[9], .wz = (uint16_t)r[10], .ix = (uint16_t)r[11],
                .iy = (uint16_t)r[12], .af_ = (uint16_t)r[13], .bc_ = (uint16_t)r[14], .de_ = (uint16_t)r[15], .hl_ = (uint16_t)r[16],
                .im = (uint8_t)r[17], .p = (uint8_t)r[18], .q = (uint8_t)r[19], .iff1 = (uint8_t)r[20], .iff2 = (uint8_t)r[21],
                .pc = (uint16_t)r[22], .sp = (uint16_t)r[23],
            };
            p->puerto = (uint8_t)r[24];
            for (unsigned i = 0; i < n; i++) p->mem[m[2 * i]] = (uint8_t)m[2 * i + 1];
            for (uint64_t c = 0; c < r[25]; ) c += z80_tramos_correr(p, &p->t, c, de_uno ? 1 : r[25]);
        }
        for (uint32_t i = 0; i < g.accesos && i < 8; i++)
            printf("%u%c%u=%u ", (unsigned)g.lista[i].ciclo, g.lista[i].que == 2 ? 'w' : 'r', g.lista[i].a, g.lista[i].v);
        printf(g.suma == otra.suma && g.accesos == otra.accesos ? "\n" : "en tramos de uno, no\n");
    }
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "--accesos")) return accesos();
    t_tramos();
    t_para();
    t_media_lectura();
    t_corte();
    t_lineas();
    t_puertos();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
