/*
 * Volcado por cuadro del oráculo (formato v1). Ver oraculo.h y docs/ORACULO.md.
 */
#include <stdio.h>
#include <string.h>

#include "oraculo.h"

int oraculo_activo;

static FILE *f;
static OraculoForma forma;
static const void *placa;       /* la única que escribe en el volcado */
static uint64_t cuadros;        /* entradas a la IRQ ya tomadas */
static uint64_t maximo;         /* 0 = sin límite */
static int hecho;
static int irq_pendiente;
static unsigned anotadas[ORACULO_OBSERVA];
static const char *dir_binarios;

static uint32_t adler32(const uint8_t *b, size_t n)
{
    uint32_t a = 1, s = 0;
    for (size_t i = 0; i < n; ) {
        size_t fin = n - i > 5552 ? i + 5552 : n;      /* el módulo diferido, como zlib */
        for (; i < fin; i++) {
            a += b[i];
            s += a;
        }
        a %= 65521u;
        s %= 65521u;
    }
    return (s << 16) | a;
}

void oraculo_region(OraculoForma *fo, const char *nombre, const char *cpu, uint32_t dir, uint32_t tam, const uint8_t *datos,
                    int binario)
{
    if (fo->n_regiones < ORACULO_REGIONES) fo->regiones[fo->n_regiones] = (OraculoRegion){ nombre, cpu, dir, tam, datos, binario };
    fo->n_regiones++;                   /* también las que no caben: oraculo_abrir lo nota */
}

/* Las direcciones de la CPU principal van con 6 cifras, o con 4 si es de 16 bits, y las de la CPU de sonido con 4 */
static int cifras(const char *cpu) { return forma.de_16_bits || strcmp(cpu, "main") ? 4 : 6; }

int oraculo_abrir(const char *ruta, const OraculoForma *fo, const void *g, uint64_t max_cuadros)
{
    if (fo->n_regiones > ORACULO_REGIONES || fo->n_observa > ORACULO_OBSERVA) return -1;
    f = fopen(ruta, "wb");               /* binario: LF también en Windows, como pide el formato */
    if (!f) return -1;
    forma = *fo;
    placa = g;
    cuadros = 0;
    maximo = max_cuadros;
    hecho = 0;
    irq_pendiente = 0;
    memset(anotadas, 0, sizeof anotadas);
    oraculo_activo = 1;

    fprintf(f, "# oraculo 1\n# juego %s\n# set %s\n# emisor recomp ", forma.juego, forma.set);
    if (forma.programa) fprintf(f, "%s\n", forma.programa);
    else fprintf(f, "%srun\n", forma.juego);
    if (!forma.sin_vector) fprintf(f, "# irq main %0*x\n", cifras("main"), (unsigned)forma.vector);
    fprintf(f, "# hash adler32\n");
    for (int i = 0; i < forma.n_regiones; i++) {
        const OraculoRegion *r = &forma.regiones[i];
        fprintf(f, "# region %s %s %0*x %x\n", r->nombre, r->cpu, cifras(r->cpu), (unsigned)r->dir, (unsigned)r->tam);
    }
    if (forma.nota) fprintf(f, "# nota %s\n", forma.nota);
    if (forma.entrada) fprintf(f, "# entrada %s\n", forma.entrada);
    for (int i = 0; i < forma.n_observa; i++) {
        const OraculoObserva *o = &forma.observa[i];
        const int c = cifras(o->cpu);
        fprintf(f, "# observa %c %s %0*x %0*x", o->tipo, o->cpu, c, (unsigned)o->desde, c, (unsigned)o->hasta);
        if (o->primeras) fprintf(f, " primeras %u", o->primeras);
        fputc('\n', f);
    }
    return 0;
}

void oraculo_cerrar(uint64_t fotogramas)
{
    if (!f) return;
    fprintf(f, "# fin cuadros %llu fotogramas %llu\n", (unsigned long long)cuadros, (unsigned long long)fotogramas);
    fclose(f);
    f = NULL;
    placa = NULL;
    oraculo_activo = 0;
}

int oraculo_hecho(void) { return hecho; }

int oraculo_anota(const void *g) { return f && g == placa && !hecho; }

void oraculo_binarios(const char *carpeta) { dir_binarios = carpeta; }

static void escribir_binario(void)
{
    char ruta[600];
    snprintf(ruta, sizeof ruta, "%s/cuadro_%05llu.bin", dir_binarios, (unsigned long long)cuadros);
    FILE *b = fopen(ruta, "wb");
    if (!b) return;
    for (int i = 0; i < forma.n_regiones; i++)
        if (forma.regiones[i].binario) fwrite(forma.regiones[i].datos, 1, forma.regiones[i].tam, b);
    fclose(b);
}

void oraculo_irq(const void *g, int nivel)
{
    if (g == placa && nivel == forma.nivel) irq_pendiente = 1;
}

int oraculo_toca(const void *g)
{
    if (g != placa || !irq_pendiente) return 0;
    irq_pendiente = 0;
    return !hecho;
}

int oraculo_cabe(void)
{
    if (maximo && cuadros >= maximo) hecho = 1;
    return !hecho;
}

void oraculo_muestra(void)
{
    cuadros++;
    fprintf(f, "H %llu", (unsigned long long)cuadros);
    for (int i = 0; i < forma.n_regiones; i++)
        fprintf(f, " %08x", (unsigned)adler32(forma.regiones[i].datos, forma.regiones[i].tam));
    fputc('\n', f);
    if (dir_binarios) escribir_binario();
}

/* ¿Se anota este acceso? Si su rango lleva «primeras N», lo cuenta */
static int observado(char tipo, const char *cpu, uint32_t a)
{
    for (int i = 0; i < forma.n_observa; i++) {
        const OraculoObserva *o = &forma.observa[i];
        if (o->tipo != tipo || a < o->desde || a > o->hasta || strcmp(o->cpu, cpu)) continue;
        return !o->primeras || anotadas[i]++ < o->primeras;
    }
    return 0;
}

static void suceso(char tipo, uint32_t a, unsigned dato, int bytes)
{
    fprintf(f, "%c %llu main %0*x %0*x\n", tipo, (unsigned long long)cuadros, cifras("main"), (unsigned)a, 2 * bytes, dato);
}

void oraculo_escritura(const void *g, uint32_t a, uint16_t dato, uint16_t mascara)
{
    if (!oraculo_anota(g) || !observado('W', "main", a)) return;
    if (mascara == 0xFFFFu) suceso('W', a, dato, 2);
    else if (mascara == 0x00FFu) suceso('W', a + 1, dato & 0xFFu, 1);
    else suceso('W', a, dato >> 8, 1);
}

void oraculo_escritura8(const void *g, uint32_t a, uint8_t dato)
{
    if (oraculo_anota(g) && observado('W', "main", a)) suceso('W', a, dato, 1);
}

void oraculo_lectura(const void *g, uint32_t a, uint16_t valor, int bytes)
{
    a &= 0xFFFFFFu;
    if (!oraculo_anota(g) || !observado('R', "main", a)) return;
    suceso('R', a, bytes == 2 ? valor : valor & 0xFFu, bytes);
}

void oraculo_escritura_de(const void *g, const char *cpu, uint16_t dir, uint8_t dato)
{
    if (!oraculo_anota(g) || !observado('W', cpu, dir)) return;
    fprintf(f, "W %llu %s %04x %02x\n", (unsigned long long)cuadros, cpu, (unsigned)dir, (unsigned)dato);
}

void oraculo_audio(const void *g, uint16_t dir, uint8_t dato) { oraculo_escritura_de(g, "audio", dir, dato); }
