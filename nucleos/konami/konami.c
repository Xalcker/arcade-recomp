/*
 * La CPU Konami: la tabla de instrucciones, el decodificador y el intérprete. Ver konami.h.
 */
#include <stdio.h>
#include <string.h>

#include "konami.h"
#include "konami_ops.h"
#include "konami_tabla.h"

/* --- La tabla --- */

#define FILA(n, nombre, modo, sigue, ...) [n] = { nombre, KON_##modo, KON_##sigue, #__VA_ARGS__ ";" },
const KonamiOp konami_op[256] = { KONAMI_TABLA(FILA) };
#undef FILA

/* --- El decodificador --- */

/* El segundo byte del modo indexado: su forma y su registro. Devuelve cuántos bytes más lleva */
static int indexado(uint8_t pb, KonamiIns *in)
{
    static const uint8_t registro[8] = { 0, 0, KON_X, KON_Y, 0, KON_U, KON_S, KON_PC };
    static const uint8_t forma[16] = {
        KON_POSINC1, KON_POSINC2, KON_PREDEC1, KON_PREDEC2, KON_DESP8, KON_DESP16, KON_CERO, KON_INVALIDO,
        KON_CON_A, KON_CON_B, KON_INVALIDO, KON_INVALIDO, KON_INVALIDO, KON_INVALIDO, KON_INVALIDO, KON_CON_D,
    };
    in->indirecto = pb >> 3 & 1;
    in->reg = KON_NINGUNO;
    if ((pb & 0xF7) == 0x07) { in->forma = KON_EXT; return 2; }
    if ((pb & 0xF7) == 0xC4) { in->forma = KON_DIRECTO; return 1; }
    in->forma = forma[(pb >> 4 & 8) | (pb & 7)];
    in->reg = registro[pb >> 4 & 7];
    /* Con el PC, incrementar no tiene sentido */
    if (!in->reg || (in->reg == KON_PC && in->forma >= KON_POSINC1 && in->forma <= KON_PREDEC2)) in->forma = KON_INVALIDO;
    return in->forma == KON_DESP8 ? 1 : in->forma == KON_DESP16 ? 2 : 0;
}

int konami_decodificar(const uint8_t b[KON_LARGO], uint16_t pc, KonamiIns *in)
{
    memset(in, 0, sizeof *in);
    in->pc = pc;
    in->op = b[0];
    in->modo = konami_op[b[0]].modo;
    in->largo = 1;
    if (in->modo == KON_ILEGAL || in->modo == KON_INH) return 1;
    in->pb = b[1];
    in->dato = b[1];
    in->largo = 2;
    switch (in->modo) {
    case KON_IMM16:
    case KON_REL16:
        in->dato = (uint16_t)(b[1] << 8 | b[2]);
        in->largo = 3;
        in->destino = (uint16_t)(pc + 3u + in->dato);
        break;
    case KON_REL8:
        in->destino = (uint16_t)(pc + 2u + (uint16_t)(int8_t)b[1]);
        break;
    case KON_IDX: {
        const int mas = indexado(b[1], in);
        in->dato = mas == 1 ? b[2] : mas == 2 ? (uint16_t)(b[2] << 8 | b[3]) : 0;
        in->largo = (uint8_t)(2 + mas);
        break;
    }
    }
    return in->largo;
}

int konami_toca_pc(uint8_t op, uint8_t pb)
{
    if (op == 0x0E || op == 0x0F) return pb >> 7;
    const int primero = pb & 7, segundo = pb >> 4 & 7;
    return segundo == 7 || (!(pb & 0x80) && primero == 7);
}

/* --- El desensamblador --- */

static void texto_indexado(const KonamiIns *in, char *dst, size_t n)
{
    static const char *const nombre[] = { "?", "X", "Y", "U", "S", "PC" };
    const char *r = nombre[in->reg];
    char t[32];
    switch (in->forma) {
    case KON_EXT: snprintf(t, sizeof t, "$%04X", in->dato); break;
    case KON_DIRECTO: snprintf(t, sizeof t, "<$%02X", in->dato); break;
    case KON_POSINC1: snprintf(t, sizeof t, ",%s+", r); break;
    case KON_POSINC2: snprintf(t, sizeof t, ",%s++", r); break;
    case KON_PREDEC1: snprintf(t, sizeof t, ",-%s", r); break;
    case KON_PREDEC2: snprintf(t, sizeof t, ",--%s", r); break;
    case KON_DESP8: snprintf(t, sizeof t, "%d,%s", (int8_t)in->dato, r); break;
    case KON_DESP16: snprintf(t, sizeof t, "$%04X,%s", in->dato, r); break;
    case KON_CERO: snprintf(t, sizeof t, ",%s", r); break;
    case KON_CON_A: snprintf(t, sizeof t, "A,%s", r); break;
    case KON_CON_B: snprintf(t, sizeof t, "B,%s", r); break;
    case KON_CON_D: snprintf(t, sizeof t, "D,%s", r); break;
    default: snprintf(t, sizeof t, "?%02X", in->pb); break;
    }
    snprintf(dst, n, in->indirecto ? "[%s]" : "%s", t);
}

void konami_desensamblar(const KonamiIns *in, char *dst, size_t n)
{
    char t[40] = "";
    switch (in->modo) {
    case KON_ILEGAL: snprintf(dst, n, "?%02X", in->op); return;
    case KON_IMM8: snprintf(t, sizeof t, " #$%02X", in->dato); break;
    case KON_IMM16: snprintf(t, sizeof t, " #$%04X", in->dato); break;
    case KON_PB: snprintf(t, sizeof t, " $%02X", in->pb); break;
    case KON_CNT: snprintf(t, sizeof t, " #%d", in->pb); break;
    case KON_REL8: case KON_REL16: snprintf(t, sizeof t, " $%04X", in->destino); break;
    case KON_IDX: t[0] = ' '; texto_indexado(in, t + 1, sizeof t - 1); break;
    }
    snprintf(dst, n, "%s%s", konami_op[in->op].nombre, t);
}

/* --- La CPU --- */

static uint16_t vector(const KonHost *g, uint16_t a) { return (uint16_t)(konami_ver(g, a) << 8 | konami_ver(g, (uint16_t)(a + 1u))); }

void konami_reiniciar(KonHost *g)
{
    Konami *k = &g->cpu;
    k->dp = 0;
    k->cc |= KON_I | KON_F;
    k->lds = 0;
    k->nmi = 0;
    k->bloque = 0;
    k->pc = vector(g, 0xFFFE);
}

/* Lo que nombra la tabla, sacado de la instrucción */
#define V8 (in.modo == KON_IDX ? LEE(ea) : (uint8_t)in.dato)
#define V16 (in.modo == KON_IDX ? LEE16(ea) : in.dato)
#define PB in.pb
#define CUENTA in.pb
#define DESTINO in.destino
#define SIG ((uint16_t)(in.pc + in.largo))

int konami_interpretar(KonHost *g)
{
    Konami *const k = &g->cpu;
    KonamiIns in;
    uint8_t b[KON_LARGO];
    uint16_t ea = 0;
    for (unsigned i = 0; i < KON_LARGO; i++) b[i] = konami_ver(g, (uint16_t)(k->pc + i));
    konami_decodificar(b, k->pc, &in);
    k->pc = SIG;
    if (!k->bloque) ESPERA(in.largo);
    if (in.modo == KON_IDX) ea = kon_direccion(g, in.forma, in.reg, in.indirecto, in.dato, (uint16_t)(in.pc + 2u));
    switch (in.op) {
#define CASO(n, nombre, modo, sigue, ...) case n: { __VA_ARGS__; } break;
    KONAMI_TABLA(CASO)
#undef CASO
    default: return 0;
    }
    return 1;
}

/* --- Las interrupciones --- */

/* La entrada, en ciclos: relee dos veces la instrucción que ya no hace, uno en blanco, lo que apila, otro en blanco, el vector y uno más.
 * Medido en MAME, acceso por acceso */
#define ANTES   1u              /* y los dos que ya cuenta kon_pshs */
#define DESPUES 4u

int konami_entrar(KonHost *g)
{
    Konami *k = &g->cpu;
    if (k->bloque) return 0;
    if (k->nmi && k->lds) {
        k->nmi = 0;
        k->cc |= KON_E;
        ESPERA(ANTES);
        kon_pshs(g, 0xFF);
        k->cc |= KON_I | KON_F;
        k->pc = vector(g, 0xFFFC);
        ESPERA(DESPUES);
        return KON_LA_NMI;
    }
    if (k->firq && !(k->cc & KON_F)) {
        k->cc &= (uint8_t)~KON_E;
        ESPERA(ANTES);
        kon_pshs(g, 0x81);
        k->cc |= KON_I | KON_F;
        k->pc = vector(g, 0xFFF6);
        ESPERA(DESPUES);
        return KON_LA_FIRQ;
    }
    if (k->irq && !(k->cc & KON_I)) {
        k->cc |= KON_E;
        ESPERA(ANTES);
        kon_pshs(g, 0xFF);
        k->cc |= KON_I;
        k->pc = vector(g, 0xFFF8);
        ESPERA(DESPUES);
        return KON_LA_IRQ;
    }
    return 0;
}
