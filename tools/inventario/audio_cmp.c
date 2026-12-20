/*
 * Compara el audio de dos o tres WAV de 16 bits estéreo, aunque tengan tasas distintas, usando solo la biblioteca estándar
 * de C (el comparador de tools/oraculo, `oraculo.py audio`, necesita numpy).
 *
 *     audio_cmp [--detalle] [--desde SEGUNDOS] REF.wav A.wav [B.wav]
 *
 * --detalle lista cada tramo afectado; --desde limita el análisis de los tramos afectados a lo que sigue a ese segundo.
 *
 * Todo se pasa a 48000 Hz por interpolación lineal y a mono. Para cada archivo da el nivel (RMS) por canal, la continua
 * y el nivel por bandas de octava. Contra la referencia da el cociente de niveles (global y por segundo), la correlación
 * de la envolvente de 10 ms y la de la forma de onda por tramos de 0,1 s tras alinear. Con B, mide además cuál de A y B se
 * parece más a la referencia en los tramos donde A y B suenan distinto, y cuántas muestras se desplaza una respecto de la otra.
 *
 * Una nota o un tono da una correlación alta con cualquier desfase que cuadre con su periodo, así que la correlación de la
 * forma de onda solo se busca dentro de +-1 ms, con la media quitada (Pearson), y el desfase se informa aparte.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TASA 48000
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct { double *l, *r, *m; size_t n; } Senal;

static int detalle;

static int cargar(const char *ruta, Senal *s)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) { perror(ruta); return 1; }
    fseek(f, 0, SEEK_END);
    long tam = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *b = malloc((size_t)tam);
    if (!b || fread(b, 1, (size_t)tam, f) != (size_t)tam) { fclose(f); return 1; }
    fclose(f);
    long p = 12, dpos = -1, dlen = 0;
    int tasa = 0, canales = 0, bits = 0;
    while (p + 8 <= tam) {
        uint32_t len = (uint32_t)b[p + 4] | (uint32_t)b[p + 5] << 8 | (uint32_t)b[p + 6] << 16 | (uint32_t)b[p + 7] << 24;
        if (!memcmp(b + p, "fmt ", 4)) {
            canales = b[p + 10] | b[p + 11] << 8;
            tasa = b[p + 12] | b[p + 13] << 8 | b[p + 14] << 16 | b[p + 15] << 24;
            bits = b[p + 22] | b[p + 23] << 8;
        } else if (!memcmp(b + p, "data", 4)) {
            dpos = p + 8;
            dlen = (long)len;
            if (dlen <= 0 || dpos + dlen > tam) dlen = tam - dpos;   /* cabecera sin cerrar: vale lo que quede */
            break;
        }
        p += 8 + (long)len + (long)(len & 1);
    }
    if (dpos < 0 || canales != 2 || bits != 16 || tasa <= 0) {
        fprintf(stderr, "%s: no es un WAV estéreo de 16 bits (canales %d, bits %d, tasa %d)\n", ruta, canales, bits, tasa);
        return 1;
    }
    size_t nin = (size_t)dlen / 4;
    if (nin < 2) { fprintf(stderr, "%s: casi sin muestras\n", ruta); return 1; }
    double *il = malloc(nin * sizeof *il), *ir = malloc(nin * sizeof *ir);
    for (size_t i = 0; i < nin; i++) {
        il[i] = (int16_t)(b[dpos + 4 * i] | b[dpos + 4 * i + 1] << 8);
        ir[i] = (int16_t)(b[dpos + 4 * i + 2] | b[dpos + 4 * i + 3] << 8);
    }
    free(b);
    size_t n = (size_t)(((double)(nin - 1) * TASA) / tasa) + 1;
    s->n = n;
    s->l = malloc(n * sizeof(double));
    s->r = malloc(n * sizeof(double));
    s->m = malloc(n * sizeof(double));
    for (size_t i = 0; i < n; i++) {
        double t = (double)i * tasa / TASA;
        size_t i0 = (size_t)t;
        double fr = t - (double)i0;
        size_t i1 = i0 + 1 < nin ? i0 + 1 : i0;
        s->l[i] = il[i0] * (1 - fr) + il[i1] * fr;
        s->r[i] = ir[i0] * (1 - fr) + ir[i1] * fr;
        s->m[i] = (s->l[i] + s->r[i]) / 2;
    }
    free(il);
    free(ir);
    printf("  %s: %zu muestras a %d Hz (%.2f s)\n", ruta, nin, tasa, (double)nin / tasa);
    return 0;
}

static double rms(const double *x, size_t n)
{
    double a = 0;
    for (size_t i = 0; i < n; i++) a += x[i] * x[i];
    return n ? sqrt(a / (double)n) : 0;
}

static double media(const double *x, size_t n)
{
    double a = 0;
    for (size_t i = 0; i < n; i++) a += x[i];
    return n ? a / (double)n : 0;
}

/* RMS tras un filtro pasabanda biquad de una octava en f0 o, con f0 <= 0, tras un paso bajo de un polo a 20 Hz */
static double rms_banda(const double *x, size_t n, double f0)
{
    double acc = 0;
    if (f0 <= 0) {
        double a = 1 - exp(-2 * M_PI * 20.0 / TASA), y = 0;
        for (size_t i = 0; i < n; i++) { y += a * (x[i] - y); acc += y * y; }
        return sqrt(acc / (double)n);
    }
    double y1 = 0, y2 = 0, x1 = 0, x2 = 0;
    double w0 = 2 * M_PI * f0 / TASA, al = sin(w0) / (2 * 1.41421356);
    double b0 = al / (1 + al), b2 = -al / (1 + al), a1 = -2 * cos(w0) / (1 + al), a2 = (1 - al) / (1 + al);
    for (size_t i = 0; i < n; i++) {
        double y = b0 * x[i] + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1; x1 = x[i]; y2 = y1; y1 = y;
        acc += y * y;
    }
    return sqrt(acc / (double)n);
}

static const double BANDAS[] = { 0, 63, 125, 250, 500, 1000, 2000, 4000, 8000 };
#define NB (int)(sizeof BANDAS / sizeof BANDAS[0])

static double db(double v) { return 20 * log10(v > 1e-9 ? v : 1e-9); }

static void estadisticas(const char *nombre, const Senal *s)
{
    printf("\n[%s]\n  RMS izquierda %.1f, derecha %.1f, mono %.1f; continua (mono) %.2f\n", nombre,
           rms(s->l, s->n), rms(s->r, s->n), rms(s->m, s->n), media(s->m, s->n));
    printf("  bandas (dB, RMS tras el filtro):");
    for (int b = 0; b < NB; b++) {
        if (BANDAS[b] <= 0) printf(" <20Hz %.1f", db(rms_banda(s->m, s->n, 0)));
        else printf(" %.0f %.1f", BANDAS[b], db(rms_banda(s->m, s->n, BANDAS[b])));
    }
    printf("\n");
}

static double pearson(const double *a, const double *b, size_t n)
{
    double ma = media(a, n), mb = media(b, n), sab = 0, saa = 0, sbb = 0;
    for (size_t i = 0; i < n; i++) {
        double da = a[i] - ma, dbb = b[i] - mb;
        sab += da * dbb; saa += da * da; sbb += dbb * dbb;
    }
    return (saa > 0 && sbb > 0) ? sab / sqrt(saa * sbb) : 0;
}

static int cmp_d(const void *x, const void *y)
{
    double a = *(const double *)x, b = *(const double *)y;
    return a < b ? -1 : a > b;
}

/* Pearson entre el tramo [st, st+W) de r y el mismo tramo de x desplazado lag muestras */
static double pearson_lag(const double *r, const double *x, size_t st, size_t W, long lag, long n)
{
    if ((long)st + lag < 0 || (long)(st + W) + lag > n) return -2;
    double mr = 0, mx = 0;
    for (size_t i = 0; i < W; i++) { mr += r[st + i]; mx += x[(long)(st + i) + lag]; }
    mr /= (double)W;
    mx /= (double)W;
    double sxy = 0, srr = 0, sxx = 0;
    for (size_t i = 0; i < W; i++) {
        double a = r[st + i] - mr, b = x[(long)(st + i) + lag] - mx;
        sxy += a * b; srr += a * a; sxx += b * b;
    }
    return (srr > 0 && sxx > 0) ? sxy / sqrt(srr * sxx) : -2;
}

static void comparar(const char *nombre, const Senal *ref, const Senal *s)
{
    size_t n = ref->n < s->n ? ref->n : s->n;
    printf("\n== %s (%.2f s comunes)\n", nombre, (double)n / TASA);
    printf("  RMS mono %.1f contra %.1f: cociente %.3f (izquierda %.3f, derecha %.3f)\n", rms(s->m, n), rms(ref->m, n),
           rms(s->m, n) / rms(ref->m, n), rms(s->l, n) / rms(ref->l, n), rms(s->r, n) / rms(ref->r, n));
    size_t seg = n / TASA;
    double *rat = malloc(seg * sizeof *rat), *ea = malloc(seg * sizeof *ea), *eb = malloc(seg * sizeof *eb);
    size_t nr = 0;
    for (size_t k = 0; k < seg; k++) {
        ea[k] = rms(ref->m + k * TASA, TASA);
        eb[k] = rms(s->m + k * TASA, TASA);
        if (ea[k] > 100) rat[nr++] = eb[k] / ea[k];
    }
    qsort(rat, nr, sizeof *rat, cmp_d);
    printf("  nivel por segundo: correlación %.3f; cociente mediano %.3f (percentil 10 %.3f, percentil 90 %.3f)\n",
           pearson(ea, eb, seg), nr ? rat[nr / 2] : 0, nr ? rat[nr / 10] : 0, nr ? rat[nr * 9 / 10] : 0);
    /* envolvente de 10 ms y mejor alineación global dentro de +-1 s */
    size_t B = TASA / 100, ne = n / B;
    double *ra = malloc(ne * sizeof *ra), *rb = malloc(ne * sizeof *rb);
    for (size_t k = 0; k < ne; k++) { ra[k] = rms(ref->m + k * B, B); rb[k] = rms(s->m + k * B, B); }
    int mejor = 0;
    double cmax = -2;
    if (ne > 200) {
        for (int lag = -100; lag <= 100; lag++) {
            size_t i0 = lag < 0 ? (size_t)(-lag) : 0;
            double c = pearson(ra + i0, rb + i0 + lag, ne - 100);
            if (c > cmax) { cmax = c; mejor = lag; }
        }
        printf("  envolvente de 10 ms: correlación %.3f sin desfase; la mejor, %.3f, con un desfase de %d ms\n",
               pearson(ra, rb, ne - 100), cmax, mejor * 10);
    }
    free(rat); free(ea); free(eb); free(ra); free(rb);
}

/* En los tramos de 0,1 s donde A y B suenan distinto (Pearson entre ellas < 0,95): cuál se parece más a la referencia y
 * cuánto se desplaza B respecto de A (diferencia de los mejores desfases, en muestras a 48 kHz). */
static void afectados(const Senal *ref, const Senal *a, const Senal *b, double desde)
{
    long n = (long)ref->n;
    if ((long)a->n < n) n = (long)a->n;
    if ((long)b->n < n) n = (long)b->n;
    size_t W = 4800, cnt = 0, gb = 0, ga = 0;
    double sa = 0, sb = 0, dcr = 0, dca = 0, dcb = 0;
    size_t cap = (size_t)n / W + 1;
    double *dif = malloc(cap * sizeof *dif), *des = malloc(cap * sizeof *des);
    size_t inicio = (size_t)(desde * TASA);
    if (inicio < 100) inicio = 100;
    for (size_t st = inicio; (long)(st + W) + 100 < n; st += W) {
        double ea = 0;
        for (size_t i = 0; i < W; i++) ea += a->m[st + i] * a->m[st + i];
        if (sqrt(ea / (double)W) < 100) continue;
        if (pearson_lag(a->m, b->m, st, W, 0, n) >= 0.95) continue;
        double ba = -2, bb = -2;
        long la = 0, lb = 0;
        for (long lag = -48; lag <= 48; lag++) {
            double ca = pearson_lag(ref->m, a->m, st, W, lag, n), cb = pearson_lag(ref->m, b->m, st, W, lag, n);
            if (ca > ba) { ba = ca; la = lag; }
            if (cb > bb) { bb = cb; lb = lag; }
        }
        sa += ba; sb += bb;
        dif[cnt] = bb - ba;
        des[cnt] = (double)(lb - la);
        cnt++;
        if (bb > ba + 0.02) gb++;
        else if (ba > bb + 0.02) ga++;
        dcr += media(ref->m + st, W); dca += media(a->m + st, W); dcb += media(b->m + st, W);
        if (detalle)
            printf("  t=%6.2f s  Pearson con la referencia: A %.3f (desfase %+ld muestras), B %.3f (%+ld)\n",
                   (double)st / TASA, ba, la, bb, lb);
    }
    qsort(dif, cnt, sizeof *dif, cmp_d);
    qsort(des, cnt, sizeof *des, cmp_d);
    printf("\n== tramos de 0,1 s donde A y B suenan distinto, desde %.0f s: %zu (Pearson a 48 kHz, desfase de +-1 ms)\n", desde, cnt);
    if (cnt)
        printf("  Pearson con la referencia: A %.3f de media, B %.3f; B mejor que A en %zu, A mejor que B en %zu, iguales en %zu (diferencia mediana %+.3f)\n"
               "  B respecto de A: desfase mediano %+.0f muestras (percentiles 10 y 90: %+.0f y %+.0f)\n"
               "  continua media en esos tramos: referencia %.0f, A %.0f, B %.0f\n",
               sa / (double)cnt, sb / (double)cnt, gb, ga, cnt - ga - gb, dif[cnt / 2], des[cnt / 2], des[cnt / 10],
               des[cnt * 9 / 10], dcr / (double)cnt, dca / (double)cnt, dcb / (double)cnt);
    free(dif);
    free(des);
}

int main(int argc, char **argv)
{
    int primero = 1;
    double desde = 0;
    while (primero < argc && !strncmp(argv[primero], "--", 2)) {
        if (!strcmp(argv[primero], "--detalle")) {
            detalle = 1;
            primero++;
        } else if (!strcmp(argv[primero], "--desde") && primero + 1 < argc) {
            desde = atof(argv[primero + 1]);
            primero += 2;
        } else {
            break;
        }
    }
    int nargs = argc - primero;
    if (nargs < 2 || nargs > 3) {
        fprintf(stderr, "uso: audio_cmp [--detalle] [--desde SEGUNDOS] REF.wav A.wav [B.wav]\n");
        return 2;
    }
    Senal s[3];
    printf("Archivos:\n");
    for (int i = 0; i < nargs; i++)
        if (cargar(argv[primero + i], &s[i])) return 1;
    estadisticas("referencia", &s[0]);
    estadisticas("A", &s[1]);
    comparar("A contra la referencia", &s[0], &s[1]);
    if (nargs == 3) {
        estadisticas("B", &s[2]);
        comparar("B contra la referencia", &s[0], &s[2]);
        comparar("B contra A (A hace de referencia)", &s[1], &s[2]);
        afectados(&s[0], &s[1], &s[2], desde);
    }
    return 0;
}
