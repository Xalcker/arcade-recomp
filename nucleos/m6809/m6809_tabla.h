/*
 * Las instrucciones del 6809. Cada fila: código, nombre, modo, a dónde sigue y lo que hace, en C. De la misma fila salen el intérprete
 * (m6809.c, que la compila) y el código recompilado (nucleos/m6809_gen, que copia su texto), así que no pueden hacer cosas distintas. Los
 * códigos con el prefijo 10 van desde 0x100 y los del prefijo 11, desde 0x200.
 *
 * Lo que puede nombrar una fila (m6809_ops.h y nucleos/familia6809/familia6809_ops.h):
 *
 *   k, g          la CPU y la placa
 *   ea            la dirección efectiva, ya calculada
 *   V8, V16       el operando: el inmediato o lo que hay en ea
 *   PB            el byte de registros
 *   DESTINO, SIG  a dónde salta y la instrucción de después. k->pc ya es SIG al empezar
 *   LEE, LEE16, ESCRIBE, ESCRIBE16 y ESPERA(n), que llevan la cuenta de los ciclos: cada acceso es uno
 *   GUARDA(v)     escribe en ea el resultado de una ST de 8 bits
 *   JUNTOS(n)     los n ciclos que acaban de pasar van de golpe, para el reparto entre varias CPU
 *
 * Los ciclos y el orden de los accesos son los de MAME 0.289, medidos uno por uno (PROCEDENCIA.md).
 */

/* La misma con sus cuatro modos, y con los tres de memoria */
#define M9_CUATRO(OP, n, nombre, inmediato, ...) \
    OP(n, nombre, inmediato, SIGUE, __VA_ARGS__) \
    M9_TRES(OP, (n) + 0x10, nombre, SIGUE, __VA_ARGS__)
#define M9_TRES(OP, n, nombre, sigue, ...) \
    OP(n, nombre, DIR, sigue, __VA_ARGS__) \
    OP((n) + 0x10, nombre, IDX, sigue, __VA_ARGS__) \
    OP((n) + 0x20, nombre, EXT, sigue, __VA_ARGS__)
/* Las de 8 bits: el código y un inmediato se leen de golpe */
#define M9_OCHO(OP, n, nombre, ...) \
    OP(n, nombre, IMM8, SIGUE, M9_JUNTOS_IMM(); __VA_ARGS__) \
    M9_TRES(OP, (n) + 0x10, nombre, SIGUE, __VA_ARGS__)
/* Las que cambian un byte: en A, en B y en la memoria */
#define M9_UNARIA(OP, n, nombre, que) \
    OP(n, nombre, DIR, SIGUE, M9_CAMBIA(que(k, v))) \
    OP((n) + 0x40, nombre "A", INH, SIGUE, k->a = que(k, k->a); ESPERA(1)) \
    OP((n) + 0x50, nombre "B", INH, SIGUE, k->b = que(k, k->b); ESPERA(1)) \
    OP((n) + 0x60, nombre, IDX, SIGUE, M9_CAMBIA(que(k, v))) \
    OP((n) + 0x70, nombre, EXT, SIGUE, M9_CAMBIA(que(k, v)))
/* Las ocho de A (desde 80) o de B (desde C0) */
#define M9_ACUMULADOR(OP, n, letra, r) \
    M9_OCHO(OP, (n) + 0x0, "SUB" letra, k->r = m9_sub8(k, k->r, V8, 0)) \
    M9_OCHO(OP, (n) + 0x1, "CMP" letra, m9_sub8(k, k->r, V8, 0)) \
    M9_OCHO(OP, (n) + 0x2, "SBC" letra, k->r = m9_sub8(k, k->r, V8, k->cc & CC_C)) \
    M9_OCHO(OP, (n) + 0x4, "AND" letra, k->r = m9_ld8(k, k->r & V8)) \
    M9_OCHO(OP, (n) + 0x5, "BIT" letra, m9_ld8(k, k->r & V8)) \
    M9_OCHO(OP, (n) + 0x6, "LD" letra, k->r = m9_ld8(k, V8)) \
    M9_TRES(OP, (n) + 0x17, "ST" letra, SIGUE, GUARDA(m9_ld8(k, k->r))) \
    M9_OCHO(OP, (n) + 0x8, "EOR" letra, k->r = m9_ld8(k, k->r ^ V8)) \
    M9_OCHO(OP, (n) + 0x9, "ADC" letra, k->r = m9_add8(k, k->r, V8, k->cc & CC_C)) \
    M9_OCHO(OP, (n) + 0xA, "OR" letra, k->r = m9_ld8(k, k->r | V8)) \
    M9_OCHO(OP, (n) + 0xB, "ADD" letra, k->r = m9_add8(k, k->r, V8, 0))
/* Una rama corta y su larga, que tarda un ciclo más si salta */
#define M9_SI(OP, n, nombre, si) \
    OP(n, "B" nombre, REL8, RAMA, ESPERA(1); if (si) k->pc = DESTINO) \
    OP(0x100 + (n), "LB" nombre, REL16, RAMA, ESPERA(1); if (si) { k->pc = DESTINO; ESPERA(1); })

#define M6809_TABLA(OP) \
    M9_UNARIA(OP, 0x00, "NEG", m9_neg8) \
    M9_UNARIA(OP, 0x03, "COM", m9_com8) \
    M9_UNARIA(OP, 0x04, "LSR", m9_lsr8) \
    M9_UNARIA(OP, 0x06, "ROR", m9_ror8) \
    M9_UNARIA(OP, 0x07, "ASR", m9_asr8) \
    M9_UNARIA(OP, 0x08, "ASL", m9_asl8) \
    M9_UNARIA(OP, 0x09, "ROL", m9_rol8) \
    M9_UNARIA(OP, 0x0A, "DEC", m9_dec8) \
    M9_UNARIA(OP, 0x0C, "INC", m9_inc8) \
    OP(0x0D, "TST", DIR, SIGUE, m9_ld8(k, LEE(ea)); ESPERA(2)) \
    OP(0x4D, "TSTA", INH, SIGUE, m9_ld8(k, k->a); ESPERA(1)) \
    OP(0x5D, "TSTB", INH, SIGUE, m9_ld8(k, k->b); ESPERA(1)) \
    OP(0x6D, "TST", IDX, SIGUE, m9_ld8(k, LEE(ea)); ESPERA(2)) \
    OP(0x7D, "TST", EXT, SIGUE, m9_ld8(k, LEE(ea)); ESPERA(2)) \
    OP(0x0E, "JMP", DIR, SALTO, k->pc = ea) \
    OP(0x6E, "JMP", IDX, SALTO, k->pc = ea) \
    OP(0x7E, "JMP", EXT, SALTO, k->pc = ea) \
    OP(0x0F, "CLR", DIR, SIGUE, (void)LEE(ea); ESPERA(1); ESCRIBE(ea, m9_clr8(k))) \
    OP(0x4F, "CLRA", INH, SIGUE, k->a = m9_clr8(k); ESPERA(1)) \
    OP(0x5F, "CLRB", INH, SIGUE, k->b = m9_clr8(k); ESPERA(1)) \
    OP(0x6F, "CLR", IDX, SIGUE, (void)LEE(ea); ESPERA(1); ESCRIBE(ea, m9_clr8(k))) \
    OP(0x7F, "CLR", EXT, SIGUE, (void)LEE(ea); ESPERA(1); ESCRIBE(ea, m9_clr8(k))) \
    OP(0x12, "NOP", INH, SIGUE, ESPERA(1)) \
    OP(0x13, "SYNC", INH, ESPERA, ESPERA(1); k->espera = M9_EN_SYNC) \
    OP(0x16, "LBRA", REL16, SALTO, ESPERA(2); k->pc = DESTINO) \
    OP(0x17, "LBSR", REL16, LLAMADA, ESPERA(4); JUNTOS(4); m9_llamar(g, DESTINO)) \
    OP(0x19, "DAA", INH, SIGUE, m9_daa(k); ESPERA(1)) \
    OP(0x1A, "ORCC", IMM8, SIGUE, M9_JUNTOS_IMM(); k->cc |= V8; ESPERA(1)) \
    OP(0x1C, "ANDCC", IMM8, SIGUE, M9_JUNTOS_IMM(); k->cc &= V8; ESPERA(1)) \
    OP(0x1D, "SEX", INH, SIGUE, m9_sex(k); ESPERA(1)) \
    OP(0x1E, "EXG", PB, PILA, m9_exg(g, PB)) \
    OP(0x1F, "TFR", PB, PILA, m9_tfr(g, PB)) \
    OP(0x20, "BRA", REL8, SALTO, ESPERA(1); k->pc = DESTINO) \
    OP(0x120, "LBRA", REL16, SALTO, ESPERA(2); k->pc = DESTINO) \
    OP(0x21, "BRN", REL8, SIGUE, ESPERA(1)) \
    OP(0x121, "LBRN", REL16, SIGUE, ESPERA(1)) \
    M9_SI(OP, 0x22, "HI", !(k->cc & (CC_C | CC_Z))) \
    M9_SI(OP, 0x23, "LS", k->cc & (CC_C | CC_Z)) \
    M9_SI(OP, 0x24, "CC", !(k->cc & CC_C)) \
    M9_SI(OP, 0x25, "CS", k->cc & CC_C) \
    M9_SI(OP, 0x26, "NE", !(k->cc & CC_Z)) \
    M9_SI(OP, 0x27, "EQ", k->cc & CC_Z) \
    M9_SI(OP, 0x28, "VC", !(k->cc & CC_V)) \
    M9_SI(OP, 0x29, "VS", k->cc & CC_V) \
    M9_SI(OP, 0x2A, "PL", !(k->cc & CC_N)) \
    M9_SI(OP, 0x2B, "MI", k->cc & CC_N) \
    M9_SI(OP, 0x2C, "GE", !m9_menor(k)) \
    M9_SI(OP, 0x2D, "LT", m9_menor(k)) \
    M9_SI(OP, 0x2E, "GT", !m9_menor(k) && !(k->cc & CC_Z)) \
    M9_SI(OP, 0x2F, "LE", m9_menor(k) || (k->cc & CC_Z)) \
    OP(0x30, "LEAX", IDX, SIGUE, k->x = ea; m9_cero16(k, ea); ESPERA(1)) \
    OP(0x31, "LEAY", IDX, SIGUE, k->y = ea; m9_cero16(k, ea); ESPERA(1)) \
    OP(0x32, "LEAS", IDX, SIGUE, k->s = ea; k->lds = 1; ESPERA(1)) \
    OP(0x33, "LEAU", IDX, SIGUE, k->u = ea; ESPERA(1)) \
    OP(0x34, "PSHS", PB, SIGUE, m9_pshs(g, PB)) \
    OP(0x35, "PULS", PB, PILA, m9_puls(g, PB)) \
    OP(0x36, "PSHU", PB, SIGUE, m9_pshu(g, PB)) \
    OP(0x37, "PULU", PB, PILA, m9_pulu(g, PB)) \
    OP(0x39, "RTS", INH, RETORNO, m9_rts(g)) \
    OP(0x3A, "ABX", INH, SIGUE, k->x = (uint16_t)(k->x + k->b); ESPERA(2)) \
    OP(0x3B, "RTI", INH, RETORNO, m9_rti(g)) \
    OP(0x3C, "CWAI", IMM8, ESPERA, m9_cwai(g, V8)) \
    OP(0x3D, "MUL", INH, SIGUE, m9_mul(k); ESPERA(10); JUNTOS(9)) \
    OP(0x3F, "SWI", INH, LLAMADA, m9_swi(g, 0xFFFA, CC_I | CC_F)) \
    OP(0x13F, "SWI2", INH, LLAMADA, m9_swi(g, 0xFFF4, 0)) \
    OP(0x23F, "SWI3", INH, LLAMADA, m9_swi(g, 0xFFF2, 0)) \
    M9_ACUMULADOR(OP, 0x80, "A", a) \
    M9_ACUMULADOR(OP, 0xC0, "B", b) \
    M9_CUATRO(OP, 0x83, "SUBD", IMM16, m9_poner_d(k, m9_sub16(k, m9_d(k), V16)); ESPERA(1)) \
    M9_CUATRO(OP, 0xC3, "ADDD", IMM16, m9_poner_d(k, m9_add16(k, m9_d(k), V16)); ESPERA(1)) \
    M9_CUATRO(OP, 0x8C, "CMPX", IMM16, m9_sub16(k, k->x, V16); ESPERA(1)) \
    M9_CUATRO(OP, 0x18C, "CMPY", IMM16, m9_sub16(k, k->y, V16); ESPERA(1)) \
    M9_CUATRO(OP, 0x183, "CMPD", IMM16, m9_sub16(k, m9_d(k), V16); ESPERA(1)) \
    M9_CUATRO(OP, 0x283, "CMPU", IMM16, m9_sub16(k, k->u, V16); ESPERA(1)) \
    M9_CUATRO(OP, 0x28C, "CMPS", IMM16, m9_sub16(k, k->s, V16); ESPERA(1)) \
    OP(0x8D, "BSR", REL8, LLAMADA, ESPERA(3); JUNTOS(3); m9_llamar(g, DESTINO)) \
    M9_TRES(OP, 0x9D, "JSR", LLAMADA, ESPERA(2); m9_llamar(g, ea)) \
    M9_CUATRO(OP, 0x8E, "LDX", IMM16, k->x = m9_ld16(k, V16)) \
    M9_CUATRO(OP, 0x18E, "LDY", IMM16, k->y = m9_ld16(k, V16)) \
    M9_CUATRO(OP, 0xCC, "LDD", IMM16, m9_poner_d(k, m9_ld16(k, V16))) \
    M9_CUATRO(OP, 0xCE, "LDU", IMM16, k->u = m9_ld16(k, V16)) \
    M9_CUATRO(OP, 0x1CE, "LDS", IMM16, k->s = m9_ld16(k, V16); k->lds = 1) \
    M9_TRES(OP, 0x9F, "STX", SIGUE, ESCRIBE16(ea, m9_ld16(k, k->x))) \
    M9_TRES(OP, 0x19F, "STY", SIGUE, ESCRIBE16(ea, m9_ld16(k, k->y))) \
    M9_TRES(OP, 0xDD, "STD", SIGUE, ESCRIBE16(ea, m9_ld16(k, m9_d(k)))) \
    M9_TRES(OP, 0xDF, "STU", SIGUE, ESCRIBE16(ea, m9_ld16(k, k->u))) \
    M9_TRES(OP, 0x1DF, "STS", SIGUE, ESCRIBE16(ea, m9_ld16(k, k->s)))
