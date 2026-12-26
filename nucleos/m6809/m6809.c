/*
 * El 6809: la tabla de instrucciones, el decodificador y el intérprete. Ver m6809.h.
 */
#include <stdio.h>
#include <string.h>

#include "m6809.h"
#include "m6809_ops.h"
#include "m6809_tabla.h"

/* --- La tabla --- */

#define FILA(n, nombre, modo, sigue, ...) [n] = { nombre, M9_##modo, M9_##sigue, #__VA_ARGS__ ";" },
const M6809Op m6809_op[0x300] = { M6809_TABLA(FILA) };
#undef FILA

/* --- El decodificador --- */

/* El byte del modo indexado: su forma, su registro y si es indirecto. Devuelve cuántos bytes más lleva */
static int indexado(uint8_t pb, M6809Ins *in)
{
    static const uint8_t registro[4] = { M9_X, M9_Y, M9_U, M9_S };
    static const uint8_t forma[16] = {
        M9_POSINC1, M9_POSINC2, M9_PREDEC1, M9_PREDEC2, M9_CERO, M9_CON_B, M9_CON_A, M9_INVALIDO,
        M9_DESP8, M9_DESP16, M9_INVALIDO, M9_CON_D, M9_DESP8, M9_DESP16, M9_INVALIDO, M9_CORCHETES,
    };
    in->reg = registro[pb >> 5 & 3];
    if (!(pb & 0x80)) {
        in->forma = M9_DESP5;
        in->dato = (uint16_t)(int16_t)((pb & 0x1F) - (pb & 0x10 ? 0x20 : 0));
        return 0;
    }
    in->forma = forma[pb & 15];
    in->indirecto = pb >> 4 & 1;
    if ((pb & 15) == 12 || (pb & 15) == 13) in->reg = M9_PC;
    /* De un paso no hay indirecto, y la extendida solo existe entre corchetes */
    if (in->indirecto && (in->forma == M9_POSINC1 || in->forma == M9_PREDEC1)) in->forma = M9_INVALIDO;
    if (in->forma == M9_CORCHETES) {
        in->reg = M9_NINGUNO;
        if (!in->indirecto) in->forma = M9_INVALIDO;
        return 2;
    }
    return in->forma == M9_DESP8 ? 1 : in->forma == M9_DESP16 ? 2 : 0;
}

int m6809_decodificar(const uint8_t b[M9_LARGO], uint16_t pc, M6809Ins *in)
{
    memset(in, 0, sizeof *in);
    in->pc = pc;
    in->largo = 1;
    in->op = b[0];
    if (b[0] == 0x10 || b[0] == 0x11) {
        in->op = (uint16_t)((b[0] - 0x0Fu) << 8 | b[1]);
        in->largo = 2;
        b++;
    }
    in->modo = m6809_op[in->op].modo;
#ifdef M6809_ES_6309
    if (in->op == 0x120) in->modo = M9_ILEGAL;          /* LBRA con el prefijo 10: el MC6809 la hace y el HD6309 no la tiene */
#endif
    if (in->modo == M9_ILEGAL || in->modo == M9_INH) return in->largo;
    in->pb = b[1];
    in->dato = b[1];
    in->largo++;
    switch (in->modo) {
    case M9_IMM16:
    case M9_REL16:
    case M9_EXT:
        in->dato = (uint16_t)(b[1] << 8 | b[2]);
        in->largo++;
        if (in->modo == M9_EXT) in->forma = M9_EXTENDIDO;
        in->destino = (uint16_t)(pc + in->largo + in->dato);
        break;
    case M9_REL8:
        in->destino = (uint16_t)(pc + in->largo + (uint16_t)(int8_t)b[1]);
        break;
    case M9_DIR:
        in->forma = M9_DIRECTO;
        break;
    case M9_IDX: {
        in->dato = 0;
        const int mas = indexado(b[1], in);
        if (mas) in->dato = mas == 1 ? b[2] : (uint16_t)(b[2] << 8 | b[3]);
        in->largo = (uint8_t)(in->largo + mas);
        in->base_pc = (uint16_t)(pc + in->largo);
        break;
    }
    }
    return in->largo;
}

int m6809_toca_pc(uint16_t op, uint8_t pb)
{
    if (op == 0x35 || op == 0x37) return pb >> 7;
    return (pb & 15) == 5 || (op == 0x1E && pb >> 4 == 5);
}

/* --- El desensamblador --- */

static void texto_indexado(const M6809Ins *in, char *dst, size_t n)
{
    static const char *const nombre[] = { "?", "X", "Y", "U", "S", "PC" };
    const char *r = nombre[in->reg];
    char t[32];
    switch (in->forma) {
    case M9_EXTENDIDO: case M9_CORCHETES: snprintf(t, sizeof t, "$%04X", in->dato); break;
    case M9_DIRECTO: snprintf(t, sizeof t, "<$%02X", in->dato); break;
    case M9_POSINC1: snprintf(t, sizeof t, ",%s+", r); break;
    case M9_POSINC2: snprintf(t, sizeof t, ",%s++", r); break;
    case M9_PREDEC1: snprintf(t, sizeof t, ",-%s", r); break;
    case M9_PREDEC2: snprintf(t, sizeof t, ",--%s", r); break;
    case M9_DESP5: case M9_DESP8: snprintf(t, sizeof t, "%d,%s", (int8_t)in->dato, r); break;
    case M9_DESP16: snprintf(t, sizeof t, "$%04X,%s", in->dato, r); break;
    case M9_CERO: snprintf(t, sizeof t, ",%s", r); break;
    case M9_CON_A: snprintf(t, sizeof t, "A,%s", r); break;
    case M9_CON_B: snprintf(t, sizeof t, "B,%s", r); break;
    case M9_CON_D: snprintf(t, sizeof t, "D,%s", r); break;
    default: snprintf(t, sizeof t, "?%02X", in->pb); break;
    }
    snprintf(dst, n, in->indirecto ? "[%s]" : "%s", t);
}

void m6809_desensamblar(const M6809Ins *in, char *dst, size_t n)
{
    char t[40] = "";
    switch (in->modo) {
    case M9_ILEGAL: snprintf(dst, n, "?%02X", in->op); return;
    case M9_IMM8: snprintf(t, sizeof t, " #$%02X", in->dato); break;
    case M9_IMM16: snprintf(t, sizeof t, " #$%04X", in->dato); break;
    case M9_PB: snprintf(t, sizeof t, " $%02X", in->pb); break;
    case M9_REL8: case M9_REL16: snprintf(t, sizeof t, " $%04X", in->destino); break;
    case M9_IDX: case M9_DIR: case M9_EXT: t[0] = ' '; texto_indexado(in, t + 1, sizeof t - 1); break;
    }
    snprintf(dst, n, "%s%s", m6809_op[in->op].nombre, t);
}

/* --- La CPU --- */

void m6809_reiniciar(M9Host *g)
{
    M6809 *k = &g->cpu;
    k->dp = 0;
    k->cc |= CC_I | CC_F;
    k->lds = 0;
    k->nmi = 0;
    k->espera = 0;
    k->cambio = 0;
    k->pc = (uint16_t)(m6809_ver(g, 0xFFFE) << 8 | m6809_ver(g, 0xFFFF));
}

void m6809_linea_nmi(M6809 *k, int nivel)
{
    if (nivel && !k->nmi_linea && k->lds) k->nmi = 1;
    k->nmi_linea = nivel != 0;
}

/* Lo que nombra la tabla, sacado de la instrucción */
#define V8 (in.modo == M9_IMM8 ? (uint8_t)in.dato : in.modo == M9_IDX ? LEE(ea) : LEE_YA(ea))
#define V16 (in.modo == M9_IMM16 ? in.dato : LEE16(ea))
#define GUARDA8(v) (in.modo == M9_IDX ? GUARDA(v) : GUARDA_YA(v))
#define PB in.pb
#define DESTINO in.destino

/* Lo que hace distinto cada CPU y aquí no está: un EXG o un TFR con los registros que solo tiene el HD6309, o una forma del modo indexado que
 * no existe */
static int ajena(const M6809Ins *in)
{
    const int a = in->pb >> 4, b = in->pb & 15;
    if (in->modo == M9_IDX) return in->forma == M9_INVALIDO;
    return (in->op == 0x1E || in->op == 0x1F) && (a == 6 || a == 7 || a > 11 || b == 6 || b == 7 || b > 11);
}

int m6809_interpretar(M9Host *g)
{
    M6809 *const k = &g->cpu;
    M6809Ins in;
    uint8_t b[M9_LARGO];
    uint16_t ea = 0;
    for (unsigned i = 0; i < M9_LARGO; i++) b[i] = m6809_ver(g, (uint16_t)(k->pc + i));
    m6809_decodificar(b, k->pc, &in);
    k->pc = (uint16_t)(in.pc + in.largo);
    ESPERA(in.largo);
    if (in.modo == M9_ILEGAL || ajena(&in)) {
        if (!k->ilegal) k->ilegal_pc = in.pc;
        k->ilegal = 1;
        if (in.modo == M9_ILEGAL) return 0;
    }
    if (in.modo >= M9_IDX) ea = m9_direccion(g, in.forma, in.reg, in.indirecto, in.dato, in.base_pc);
    switch (in.op) {
#define CASO(n, nombre, modo, sigue, ...) case n: { __VA_ARGS__; } break;
    M6809_TABLA(CASO)
#undef CASO
    }
    return 1;
}

/* --- Las interrupciones --- */

/* La entrada, en ciclos: relee dos veces la instrucción que ya no hace, uno en blanco, lo que apila y el vector (m9_vector). Desde CWAI,
 * solo el vector: lo demás ya está en la pila */
int m6809_entrar(M9Host *g)
{
    M6809 *k = &g->cpu;
    if (k->espera == M9_EN_SYNC) {
        if (!k->nmi && !k->firq && !k->irq) return 0;
        k->espera = 0;          /* sigue, aunque la interrupción esté cerrada */
        ESPERA(1);
    }
    const int cual = k->nmi ? M9_LA_NMI : k->firq && !(k->cc & CC_F) ? M9_LA_FIRQ : k->irq && !(k->cc & CC_I) ? M9_LA_IRQ : 0;
    if (!cual) return 0;
    if (cual == M9_LA_NMI) k->nmi = 0;
    if (!k->espera) {
        ESPERA(3);
        k->cc = (uint8_t)(cual == M9_LA_FIRQ ? k->cc & ~CC_E : k->cc | CC_E);
        m9_meter_s(g, cual == M9_LA_FIRQ ? 0x81 : 0xFF);
    }
    k->espera = 0;
    k->cc |= (uint8_t)(cual == M9_LA_IRQ ? CC_I : CC_I | CC_F);
    m9_vector(g, cual == M9_LA_NMI ? 0xFFFC : cual == M9_LA_FIRQ ? 0xFFF6 : 0xFFF8);
    return cual;
}
