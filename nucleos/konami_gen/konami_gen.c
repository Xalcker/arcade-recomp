/*
 * El recompilador de la CPU Konami. Ver konami_gen.h. El recorrido y la escritura son los de toda la familia del 6809
 * (nucleos/familia6809/familia6809_gen.h); aquí está lo que es de esta CPU.
 */
#include "konami.h"
#include "konami_gen.h"

typedef KonamiIns Ins;
#define F6809(n) KON_##n
#define F6809_OP konami_op
#define F6809_DECODIFICAR konami_decodificar
#define F6809_DESENSAMBLAR konami_desensamblar
#define F6809_TOCA_PC konami_toca_pc
#define F6809_VECTORES 0xFFFE, 0xFFFC, 0xFFF8, 0xFFF6
#define F6809_CON_EA(in) ((in)->modo == KON_IDX)
#define F6809_BASE(in) (uint16_t)((in)->pc + 2u)
#define F6809_LEE8(in) "LEE"
#define F6809_GUARDA8(in) ""
#define F6809_MACRO "KONAMI"
#define F6809_FUNCION "kon"
#define F6809_TIPO "Konami"
#include "../familia6809/familia6809_gen.h"

static int destino_fijo(const KonamiIns *in, uint16_t *a)
{
    if (in->modo == KON_REL8 || in->modo == KON_REL16) { *a = in->destino; return 1; }
    if (in->modo != KON_IDX || in->indirecto) return 0;
    if (in->forma == KON_EXT) { *a = in->dato; return 1; }
    if (in->reg != KON_PC) return 0;
    const uint16_t base = (uint16_t)(in->pc + 2u);
    if (in->forma == KON_CERO) *a = base;
    else if (in->forma == KON_DESP8) *a = (uint16_t)(base + (uint16_t)(int8_t)in->dato);
    else if (in->forma == KON_DESP16) *a = (uint16_t)(base + in->dato);
    else return 0;
    return 1;
}

/* Qué hace con X, Y, U y S */
static void anotar(Sabido *s, const KonamiIns *in)
{
    const int indexado = in->modo == KON_IDX, r = in->reg;
    switch (in->op) {
    case 0x42: olvidar(s, KON_X); s->vale[KON_X] = in->dato; return;                /* LDX, LDY y LDU #n */
    case 0x44: olvidar(s, KON_Y); s->vale[KON_Y] = in->dato; return;
    case 0x46: olvidar(s, KON_U); s->vale[KON_U] = in->dato; return;
    case 0x43: case 0x45: case 0x47: {                                             /* LDX A,X: lo que hay en una tabla */
        const int d = in->op == 0x43 ? KON_X : in->op == 0x45 ? KON_Y : KON_U;
        const int32_t base = r && r < 6 && !in->indirecto && in->forma >= KON_CON_A ? s->vale[r] : -1;
        olvidar(s, d);
        s->de_tabla[d] = base;
        return;
    }
    case 0x08: olvidar(s, KON_X); return;
    case 0x09: olvidar(s, KON_Y); return;
    case 0x0A: olvidar(s, KON_U); return;
    case 0x0B: case 0x48: case 0x49: case 0x0C: olvidar(s, KON_S); return;
    case 0x0D: olvidar(s, KON_U); return;
    case 0x0E: case 0x0F:                                                          /* PULS y PULU: lo que digan */
        if (in->pb & 0x10) olvidar(s, KON_X);
        if (in->pb & 0x20) olvidar(s, KON_Y);
        olvidar(s, KON_U);
        olvidar(s, KON_S);
        return;
    case 0x3E: case 0x3F: case 0xAD: case 0xB0: case 0xB4: case 0xB5: case 0xB6: case 0xB7: case 0xCF: case 0xD0:
        olvidar_todo(s);
        return;
    }
    if (indexado && in->forma >= KON_POSINC1 && in->forma <= KON_PREDEC2 && r < 6) olvidar(s, r);
}

/* SETLN #n dice cuál; las demás SETLN, no */
static int cambia_banco(const Sabido *s, const KonamiIns *in, int *banco)
{
    (void)s;
    if (konami_op[in->op].sigue != KON_LINEAS) return 0;
    *banco = in->modo == KON_IMM8 ? (in->dato & placa->mapa.banco_mascara) : SIN_BANCO;
    return 1;
}

static int escribir_propio(FILE *f, uint32_t o, const KonamiIns *in, uint16_t sig, uint32_t caida)
{
    switch (konami_op[in->op].sigue) {
    case KON_LINEAS:
        if (es_fijo(o)) escribir_ir(f, o, sig, caida);
        else fprintf(f, " return 1;");
        return 1;
    case KON_BLOQUE:
        fprintf(f, " if (k->bloque) goto L_%04X;", in->pc);
        escribir_ir(f, o, sig, caida);
        return 1;
    }
    return 0;
}

int konami_gen(int argc, char **argv, const KonamiGenPlaca *p) { return f6809_gen(argc, argv, p); }
