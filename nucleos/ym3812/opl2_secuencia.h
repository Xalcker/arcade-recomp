/*
 * La secuencia pseudoaleatoria de test_opl2.c y cmp_opl2.cpp: registros del OPL2 (teclas, ritmo, envolventes, formas de
 * onda, LFO, CSM y el registro de modo), desbordamientos del temporizador 1 y algún reinicio. Los dos la incluyen para que
 * la prueba fije la salida que se comparó con ymfm.
 */
#ifndef OPL2_SECUENCIA_H
#define OPL2_SECUENCIA_H

#include <stdint.h>

static uint32_t opl2_rs;
static uint32_t opl2_azar(void)
{
    opl2_rs = opl2_rs * 1664525u + 1013904223u;
    return opl2_rs >> 8;
}

static void opl2_semilla(int s) { opl2_rs = (uint32_t)s * 2654435761u; }

/* Lo que pasa antes de la muestra s */
static void opl2_secuencia(long s, void (*escribir)(uint8_t, uint8_t), void (*vencer)(void), void (*reiniciar)(void))
{
    static const uint8_t bases[5] = { 0x20, 0x40, 0x60, 0x80, 0xe0 };
    if (s % 90000 == 89999) reiniciar();
    if (s % 700 == 350 && opl2_azar() % 4 == 0) vencer();
    if (s % 300 != 0) return;
    int n = 1 + (int)(opl2_azar() % 16);
    for (int i = 0; i < n; i++) {
        uint32_t tipo = opl2_azar() % 16;
        uint8_t reg, dato = (uint8_t)opl2_azar();
        if (tipo == 0) { reg = 0x01; if (opl2_azar() % 4) dato |= 0x20; }
        else if (tipo == 1) { reg = 0x08; if (opl2_azar() % 3) dato &= 0x40; }
        else if (tipo == 2) { reg = 0x04; }
        else if (tipo == 3) { reg = 0xbd; if (opl2_azar() % 3 == 0) dato &= 0xc0; }
        else if (tipo == 4) { reg = (uint8_t)(0xa0 + opl2_azar() % 9); }
        else if (tipo <= 6) { reg = (uint8_t)(0xb0 + opl2_azar() % 9); }
        else if (tipo == 7) { reg = (uint8_t)(0xc0 + opl2_azar() % 9); }
        else {
            reg = (uint8_t)(bases[opl2_azar() % 5] + opl2_azar() % 0x16);
            if ((reg & 0xe0) == 0x40 && opl2_azar() % 2) dato &= 0xcf;      /* niveles que se oigan */
            if ((reg & 0xe0) == 0x60 && opl2_azar() % 2) dato |= 0x80;      /* ataques rápidos */
        }
        escribir(reg, dato);
    }
}

#endif
