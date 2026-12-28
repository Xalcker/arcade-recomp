/*
 * El reloj uPD4990A, como lo maneja la BIOS de Neo Geo: en serie, con las órdenes de 4 bits. Lo compila y corre test_upd4990a.py.
 */
#include <stdio.h>
#include <string.h>

#include "upd4990a.h"

#define HZ 12000000u
static int fallos;

#define IGUAL(que, da, espera) \
    do { \
        const unsigned long da_ = (unsigned long)(da), espera_ = (unsigned long)(espera); \
        if (da_ != espera_) { printf("%s: da %lX y se esperaba %lX (línea %d)\n", (que), da_, espera_, __LINE__); fallos++; } \
    } while (0)

static void pulso(Upd4990a *u, uint64_t t, int bit)
{
    upd4990a_escribir(u, t, bit, 0, 0);
    upd4990a_escribir(u, t, bit, 1, 0);
    upd4990a_escribir(u, t, bit, 0, 0);
}

static void stb(Upd4990a *u, uint64_t t)
{
    upd4990a_escribir(u, t, 0, 0, 1);
    upd4990a_escribir(u, t, 0, 0, 0);
}

static void mandar(Upd4990a *u, uint64_t t, unsigned orden)
{
    for (int i = 0; i < 4; i++) pulso(u, t, (int)(orden >> i & 1u));
    stb(u, t);
}

/* TIME READ, SHIFT y los 48 bits, del segundo (bit 0) al año */
static void leer(Upd4990a *u, uint64_t t, uint8_t b[6])
{
    mandar(u, t, 3);
    mandar(u, t, 1);
    memset(b, 0, 6);
    for (int i = 0; i < 48; i++) {
        b[i / 8] |= (uint8_t)(upd4990a_dout(u, t) << (i % 8));
        pulso(u, t, 0);
    }
}

/* SHIFT, los 48 bits de la hora y los 4 de TIME SET: el dato pasa antes por el registro de la orden */
static void poner(Upd4990a *u, uint64_t t, const uint8_t b[6])
{
    mandar(u, t, 1);
    for (int i = 0; i < 48; i++) pulso(u, t, b[i / 8] >> (i % 8) & 1);
    for (int i = 0; i < 4; i++) pulso(u, t, 2 >> i & 1);
    stb(u, t);
}

static void hora(const char *que, Upd4990a *u, uint64_t t, const uint8_t espera[6])
{
    uint8_t b[6];
    leer(u, t, b);
    for (int i = 0; i < 6; i++) IGUAL(que, b[i], espera[i]);
}

int main(void)
{
    static const Upd4990aHora JUEVES = { 26, 1, 1, 5, 12, 0, 0 };       /* 1 de enero de 2026 */
    Upd4990a u;

    upd4990a_iniciar(&u, HZ, &JUEVES);
    hora("al encender", &u, 1000, (const uint8_t[6]){ 0x00, 0x00, 0x12, 0x01, 0x14, 0x26 });
    hora("antes del primer segundo", &u, HZ - 1, (const uint8_t[6]){ 0x00, 0x00, 0x12, 0x01, 0x14, 0x26 });
    hora("al primer segundo", &u, HZ, (const uint8_t[6]){ 0x01, 0x00, 0x12, 0x01, 0x14, 0x26 });
    hora("una hora después", &u, (uint64_t)HZ * 3601u, (const uint8_t[6]){ 0x01, 0x00, 0x13, 0x01, 0x14, 0x26 });

    /* TP a 64 Hz: cambia al dar la orden y después cada 1/128 s */
    upd4990a_iniciar(&u, HZ, &JUEVES);
    mandar(&u, 5000, 4);
    IGUAL("TP al dar la orden", upd4990a_tp(&u, 5000), 1);
    IGUAL("TP antes de cambiar", upd4990a_tp(&u, 5000 + 93749), 1);
    IGUAL("TP al cambiar", upd4990a_tp(&u, 5000 + 93750), 0);
    IGUAL("TP al volver", upd4990a_tp(&u, 5000 + 2 * 93750), 1);
    /* a 4096 Hz el periodo no cabe entero en ciclos: la cuenta no se va corriendo */
    mandar(&u, 1000000, 7);
    const int nivel = upd4990a_tp(&u, 1000000);
    IGUAL("TP a 4096 Hz, un ciclo antes del segundo", upd4990a_tp(&u, 1000000 + HZ - 1), !nivel);
    IGUAL("TP a 4096 Hz al segundo justo", upd4990a_tp(&u, 1000000 + HZ), nivel);

    /* TIME SET, y el día que solo tienen los bisiestos */
    upd4990a_iniciar(&u, HZ, &JUEVES);
    static const uint8_t ANTES[6] = { 0x59, 0x59, 0x23, 0x28, 0x21, 0x28 };    /* lunes 28 de febrero de 2028 */
    poner(&u, 4000, ANTES);
    /* el divisor vuelve a empezar desde la etapa 10: el primer segundo cae antes de 64 pasos de 32768 Hz */
    hora("tras poner la hora", &u, 4000 + 64u * HZ / 32768u, (const uint8_t[6]){ 0x00, 0x00, 0x00, 0x29, 0x22, 0x28 });
    hora("y sigue de un segundo en uno", &u, 4000 + HZ, (const uint8_t[6]){ 0x00, 0x00, 0x00, 0x29, 0x22, 0x28 });
    hora("el siguiente", &u, 4000 + HZ + 64u * HZ / 32768u, (const uint8_t[6]){ 0x01, 0x00, 0x00, 0x29, 0x22, 0x28 });

    /* REGISTER HOLD: DATA OUT cambia cada medio segundo desde la orden */
    upd4990a_iniciar(&u, HZ, &JUEVES);
    mandar(&u, 100, 0);
    IGUAL("DOUT al dar la orden", upd4990a_dout(&u, 100), 1);
    IGUAL("DOUT antes de medio segundo", upd4990a_dout(&u, 100 + HZ / 2 - 1), 1);
    IGUAL("DOUT a medio segundo", upd4990a_dout(&u, 100 + HZ / 2), 0);

    printf(fallos ? "upd4990a: %d fallos\n" : "upd4990a: ok\n", fallos);
    return fallos != 0;
}
