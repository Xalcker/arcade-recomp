#include "rewind.h"
#include "savestate.h"
#include "../cpu/kruntime.h"
#include <stdlib.h>
#include <string.h>

#define K REWIND_INTERVAL
#define INPUTS_BYTES (K * sizeof(Inputs))

struct Rewind {
    size_t n;                 /* tamaño del bloque de estado */
    size_t fo, fl;            /* cuadro de video dentro del estado (se excluye) */
    uint8_t *cur;             /* estado completo de la instantánea más nueva */
    uint8_t *tmp;             /* estado nuevo mientras se codifica */
    uint8_t *scratch;         /* entrada codificada / decodificada */
    size_t scratch_cap;
    int have_cur;

    uint8_t *ring;            /* anillo de diferencias */
    size_t cap, head, used;
    int count;

    int pend;                 /* cuadros corridos desde la última instantánea */
    Inputs pend_in[K];
    int rewinding;
    Inputs last_in[K];        /* entradas del tramo que reconstruye el estado mostrado */
};

/* ------------------------------------------------------------------ */
/* Codificación de diferencias                                          */
/* ------------------------------------------------------------------ */

static uint8_t *put_varint(uint8_t *o, size_t v)
{
    while (v >= 0x80) {
        *o++ = (uint8_t)(v | 0x80);
        v >>= 7;
    }
    *o++ = (uint8_t)v;
    return o;
}

static const uint8_t *get_varint(const uint8_t *p, size_t *v)
{
    size_t r = 0;
    int sh = 0;
    for (;;) {
        uint8_t b = *p++;
        r |= (size_t)(b & 0x7F) << sh;
        if (!(b & 0x80))
            break;
        sh += 7;
    }
    *v = r;
    return p;
}

/*
 * Un segmento es una secuencia de (tramo de bytes iguales, tramo de bytes
 * distintos + sus residuos XOR). Termina cuando se cubren len bytes. Un tramo
 * distinto solo se corta cuando hay 4 o más bytes iguales seguidos.
 */
static uint8_t *enc_seg(uint8_t *o, const uint8_t *a, const uint8_t *b, size_t len)
{
    size_t i = 0;
    for (;;) {
        size_t s = i;
        while (i + 8 <= len) {
            uint64_t x, y;
            memcpy(&x, a + i, 8);
            memcpy(&y, b + i, 8);
            if (x != y)
                break;
            i += 8;
        }
        while (i < len && a[i] == b[i])
            i++;
        o = put_varint(o, i - s);
        if (i >= len)
            return o;
        size_t st = i, j = i;
        while (j < len) {
            if (a[j] != b[j]) {
                j++;
                continue;
            }
            size_t k = j;
            while (k < len && k - j < 4 && a[k] == b[k])
                k++;
            if (k == len || k - j >= 4)
                break;
            j = k;
        }
        o = put_varint(o, j - st);
        for (size_t t = st; t < j; t++)
            *o++ = (uint8_t)(a[t] ^ b[t]);
        i = j;
    }
}

/* Aplica el segmento sobre cur (que contiene el estado "a"): lo vuelve "b". */
static const uint8_t *dec_seg(const uint8_t *p, uint8_t *cur, size_t len)
{
    size_t i = 0;
    for (;;) {
        size_t z;
        p = get_varint(p, &z);
        i += z;
        if (i >= len)
            return p;
        size_t l;
        p = get_varint(p, &l);
        for (size_t t = 0; t < l; t++)
            cur[i + t] ^= p[t];
        p += l;
        i += l;
    }
}

/* ------------------------------------------------------------------ */
/* Anillo                                                               */
/* ------------------------------------------------------------------ */

static void ring_put(Rewind *r, const uint8_t *src, size_t len)
{
    size_t pos = (r->head + r->used) % r->cap;
    size_t first = r->cap - pos < len ? r->cap - pos : len;
    memcpy(r->ring + pos, src, first);
    if (first < len)
        memcpy(r->ring, src + first, len - first);
    r->used += len;
}

static void ring_get(const Rewind *r, size_t pos, uint8_t *dst, size_t len)
{
    pos %= r->cap;
    size_t first = r->cap - pos < len ? r->cap - pos : len;
    memcpy(dst, r->ring + pos, first);
    if (first < len)
        memcpy(dst + first, r->ring, len - first);
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void drop_oldest(Rewind *r)
{
    uint8_t h[4];
    ring_get(r, r->head, h, 4);
    size_t tot = (size_t)get_u32(h) + 8;
    r->head = (r->head + tot) % r->cap;
    r->used -= tot;
    r->count--;
}

/* Saca la entrada más nueva a scratch; devuelve la dirección del contenido. */
static const uint8_t *pop_entry(Rewind *r)
{
    uint8_t h[4];
    ring_get(r, r->head + r->used - 4, h, 4);
    size_t len = get_u32(h);
    size_t tot = len + 8;
    ring_get(r, r->head + r->used - tot + 4, r->scratch, len);
    r->used -= tot;
    r->count--;
    return r->scratch;
}

/* ------------------------------------------------------------------ */
/* API                                                                  */
/* ------------------------------------------------------------------ */

Rewind *rewind_create(size_t budget)
{
    Rewind *r = (Rewind *)calloc(1, sizeof *r);
    if (!r)
        return NULL;
    r->n = state_size();
    state_frame_range(&r->fo, &r->fl);
    r->cap = budget;
    r->scratch_cap = 2 * r->n + 64;
    r->cur = (uint8_t *)malloc(r->n);
    r->tmp = (uint8_t *)malloc(r->n);
    r->scratch = (uint8_t *)malloc(r->scratch_cap);
    r->ring = (uint8_t *)malloc(r->cap);
    if (!r->cur || !r->tmp || !r->scratch || !r->ring) {
        rewind_destroy(r);
        return NULL;
    }
    return r;
}

void rewind_destroy(Rewind *r)
{
    if (!r)
        return;
    free(r->cur);
    free(r->tmp);
    free(r->scratch);
    free(r->ring);
    free(r);
}

void rewind_clear(Rewind *r)
{
    r->have_cur = 0;
    r->head = r->used = 0;
    r->count = 0;
    r->pend = 0;
    r->rewinding = 0;
}

/* Agrega la instantánea r->tmp (con las entradas de los K cuadros que la
 * separan de la anterior) y la convierte en la más nueva. */
static void push_state(Rewind *r, const Inputs *in)
{
    if (r->have_cur) {
        uint8_t *o = r->scratch;
        memcpy(o, in, INPUTS_BYTES);
        o += INPUTS_BYTES;
        o = enc_seg(o, r->tmp, r->cur, r->fo);
        o = enc_seg(o, r->tmp + r->fo + r->fl, r->cur + r->fo + r->fl, r->n - r->fo - r->fl);
        size_t len = (size_t)(o - r->scratch);
        size_t tot = len + 8;
        if (tot > r->cap) {
            r->head = r->used = 0;
            r->count = 0;
        } else {
            while (r->used + tot > r->cap)
                drop_oldest(r);
            uint8_t h[4];
            put_u32(h, (uint32_t)len);
            ring_put(r, h, 4);
            ring_put(r, r->scratch, len);
            ring_put(r, h, 4);
            r->count++;
        }
    }
    uint8_t *t = r->cur;
    r->cur = r->tmp;
    r->tmp = t;
    r->have_cur = 1;
}

void rewind_record(Rewind *r, const Machine *m)
{
    if (r->rewinding)
        return;
    r->pend_in[r->pend++] = m->in;
    if (r->pend < K)
        return;
    r->pend = 0;
    state_save(m, r->tmp);
    push_state(r, r->pend_in);
}

int rewind_step(Rewind *r, Machine *m)
{
    int need = r->rewinding ? 1 : 2;
    if (r->count < need)
        return 0;
    const uint8_t *p;
    if (!r->rewinding) {
        /* la más nueva coincide con el presente: se descarta y se muestra la anterior */
        p = pop_entry(r);
        p += INPUTS_BYTES;
        p = dec_seg(p, r->cur, r->fo);
        dec_seg(p, r->cur + r->fo + r->fl, r->n - r->fo - r->fl);
        r->rewinding = 1;
    }
    /* cur es la instantánea S(j-1) y se quiere mostrar S(j-1) con su cuadro:
     * se retrocede a S(j-2) y se vuelve a correr el tramo que las separa */
    p = pop_entry(r);
    memcpy(r->last_in, p, INPUTS_BYTES);
    p += INPUTS_BYTES;
    p = dec_seg(p, r->cur, r->fo);
    dec_seg(p, r->cur + r->fo + r->fl, r->n - r->fo - r->fl);
    state_load(m, r->cur, r->n);
    kruntime_resync();
    for (int i = 0; i < K; i++) {
        m->in = r->last_in[i];
        machine_run_frame(m);
    }
    r->pend = 0;
    return 1;
}

void rewind_resume(Rewind *r, const Machine *m)
{
    if (!r->rewinding)
        return;
    /* m es S(j-1) y cur es S(j-2): m pasa a ser la instantánea más nueva */
    state_save(m, r->tmp);
    push_state(r, r->last_in);
    r->rewinding = 0;
    r->pend = 0;
}

int rewind_active(const Rewind *r) { return r->rewinding; }
int rewind_count(const Rewind *r) { return r->count; }
double rewind_seconds(const Rewind *r) { return (double)r->count * K / FRAME_RATE; }
size_t rewind_ring_used(const Rewind *r) { return r->used; }
size_t rewind_memory(const Rewind *r) { return r->cap + 2 * r->n + r->scratch_cap + sizeof *r; }
