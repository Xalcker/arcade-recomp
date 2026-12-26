/*
 * El recompilador del 6809. Ver m6809_gen.h. El recorrido y la escritura son los de toda la familia (nucleos/familia6809/familia6809_gen.h);
 * aquí está lo que es de esta CPU.
 */
#include "m6809.h"
#include "m6809_gen.h"

typedef M6809Ins Ins;
#define F6809(n) M9_##n
#define F6809_OP m6809_op
#define F6809_DECODIFICAR m6809_decodificar
#define F6809_DESENSAMBLAR m6809_desensamblar
#define F6809_TOCA_PC m6809_toca_pc
#define F6809_VECTORES 0xFFFE, 0xFFFC, 0xFFFA, 0xFFF8, 0xFFF6, 0xFFF4, 0xFFF2
#define F6809_CON_EA(in) ((in)->modo >= M9_IDX)
#define F6809_BASE(in) (in)->base_pc
#define F6809_MACRO "M6809"
#define F6809_FUNCION "m9"
#define F6809_TIPO "M6809"
#include "../familia6809/familia6809_gen.h"

static int destino_fijo(const M6809Ins *in, uint16_t *a)
{
    if (in->modo == M9_REL8 || in->modo == M9_REL16) { *a = in->destino; return 1; }
    if (in->modo == M9_EXT) { *a = in->dato; return 1; }
    if (in->modo != M9_IDX || in->indirecto || in->reg != M9_PC) return 0;
    *a = (uint16_t)(in->base_pc + (in->forma == M9_DESP8 ? (uint16_t)(int8_t)in->dato : in->dato));
    return 1;
}

/* Qué hace con los registros. Los códigos van por columnas: las de A son 8x a Bx y las de B, Cx a Fx */
static void anotar(Sabido *s, const M6809Ins *in)
{
    const int op = in->op & 0xFF, columna = op & 15, r = in->reg;
    if (in->modo == M9_IDX && in->forma >= M9_POSINC1 && in->forma <= M9_PREDEC2) {
        static const int8_t paso[] = { [M9_POSINC1] = 1, [M9_POSINC2] = 2, [M9_PREDEC1] = -1, [M9_PREDEC2] = -2 };
        if (s->vale[r] >= 0) s->vale[r] = (uint16_t)(s->vale[r] + paso[in->forma]);
        s->de_tabla[r] = -1;
    }
    switch (in->op) {
    case 0x8E: olvidar(s, M9_X); s->vale[M9_X] = in->dato; return;                  /* LDX, LDY, LDU, LDA, LDB y LDD #n */
    case 0x18E: olvidar(s, M9_Y); s->vale[M9_Y] = in->dato; return;
    case 0xCE: olvidar(s, M9_U); s->vale[M9_U] = in->dato; return;
    case 0x86: olvidar(s, REG_A); s->vale[REG_A] = in->dato; return;
    case 0xC6: olvidar(s, REG_B); s->vale[REG_B] = in->dato; return;
    case 0xCC:
        olvidar(s, REG_A); s->vale[REG_A] = in->dato >> 8;
        olvidar(s, REG_B); s->vale[REG_B] = in->dato & 0xFF;
        return;
    case 0xAE: case 0x1AE: case 0xEE: {                                            /* LDX A,X: lo que hay en una tabla */
        const int d = in->op == 0xAE ? M9_X : in->op == 0x1AE ? M9_Y : M9_U;
        const int32_t base = r && r < 6 && !in->indirecto && in->forma >= M9_CON_A ? s->vale[r] : -1;
        olvidar(s, d);
        s->de_tabla[d] = base;
        return;
    }
    case 0x30: case 0x31: case 0x33: {                                             /* LEAX, LEAY y LEAU */
        const int d = op == 0x30 ? M9_X : op == 0x31 ? M9_Y : M9_U;
        const int32_t v = in->indirecto ? -1 : indexado(s, in);
        olvidar(s, d);
        s->vale[d] = v;
        return;
    }
    case 0x9E: case 0xBE: case 0x3A: olvidar(s, M9_X); return;
    case 0x19E: case 0x1BE: olvidar(s, M9_Y); return;
    case 0xDE: case 0xFE: olvidar(s, M9_U); return;
    case 0x1E: case 0x1F: case 0x35: case 0x37: case 0x3C: case 0x3D: olvidar_todo(s); return;  /* EXG, TFR, PULS, PULU, CWAI y MUL */
    }
    /* Lo que cambia A o B: los de una fila, menos los que comparan (1 y 5), los que guardan y los de los registros de 16 bits */
    if (op == 0x19 || op == 0x1D) { olvidar(s, REG_A); return; }                   /* DAA y SEX */
    if (op >= 0x40 && op < 0x60) { if (columna != 13) olvidar(s, op < 0x50 ? REG_A : REG_B); return; }
    if (op < 0x80) return;
    if ((columna == 3 && in->op < 0x100) || (columna == 12 && op >= 0xC0)) {       /* SUBD, ADDD y LDD */
        olvidar(s, REG_A);
        olvidar(s, REG_B);
    } else if (columna < 12 && columna != 1 && columna != 3 && columna != 5 && columna != 7) olvidar(s, op < 0xC0 ? REG_A : REG_B);
}

/* Una STA o una STB en el registro de la placa que lo elige */
static int cambia_banco(const Sabido *s, const M6809Ins *in, int *banco)
{
    if (!placa->mapa.banco_puerto || (in->op != 0xB7 && in->op != 0xF7) || in->dato != placa->mapa.banco_puerto) return 0;
    const int32_t v = s->vale[in->op == 0xB7 ? REG_A : REG_B];
    *banco = v >= 0 ? (int)(v >> placa->mapa.banco_bit & placa->mapa.banco_mascara) : SIN_BANCO;
    return 1;
}

/* Cuando el banco cambia, lo dice la placa al correr (cpu.cambio) y M6809_FIN vuelve al despachador */
static int escribir_propio(FILE *f, uint32_t o, const M6809Ins *in, uint16_t sig, uint32_t caida)
{
    (void)f; (void)o; (void)in; (void)sig; (void)caida;
    return 0;
}

int m6809_gen(int argc, char **argv, const M6809GenPlaca *p) { return f6809_gen(argc, argv, p); }
