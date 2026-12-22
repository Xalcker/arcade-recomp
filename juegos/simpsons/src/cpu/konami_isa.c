/*
 * Konami 053248 — tabla de opcodes, decodificador y desensamblador.
 *
 * Marcadores de las plantillas de semántica (los sustituye el generador):
 *   %V8   valor de 8 bits del operando (inmediato o leído en %EA)
 *   %V16  valor de 16 bits del operando
 *   %EA   dirección efectiva (variable 'ea' ya calculada)
 *   %PB   postbyte de registros
 *   %CNT  cuenta inmediata de desplazamiento
 *   %T    destino del salto relativo
 *   %N    dirección de la siguiente instrucción
 * Macros que define cada contexto (intérprete o bloque recompilado):
 *   JUMP(x)   salta a x (en un bloque: fija PC y regresa)
 *   RETDYN()  el PC ya quedó fijado por la instrucción (RTI, PULS PC...)
 */
#include "konami_isa.h"
#include <stdio.h>
#include <string.h>

#define ILL { "???", KM_ILL, KF_ILLEGAL, "", NULL }

#define ALU8(nm, reg, expr) \
    { nm, KM_IMM8, KF_NONE, expr, NULL }, \
    { nm, KM_IMM8, KF_NONE, expr, NULL }

const KOpInfo k_opinfo[256] = {
    /* 00-07 */ ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL,
    /* 08 */ { "LEAX", KM_IDX, KF_NONE, "c->x = ea; k_setz16(c, c->x);", NULL },
    /* 09 */ { "LEAY", KM_IDX, KF_NONE, "c->y = ea; k_setz16(c, c->y);", NULL },
    /* 0A */ { "LEAU", KM_IDX, KF_NONE, "c->u = ea;", NULL },
    /* 0B */ { "LEAS", KM_IDX, KF_NONE, "c->s = ea; c->lds = 1;", NULL },
    /* 0C */ { "PSHS", KM_PB, KF_NONE, "k_pshs(c, %PB);", NULL },
    /* 0D */ { "PSHU", KM_PB, KF_NONE, "k_pshu(c, %PB);", NULL },
    /* 0E */ { "PULS", KM_PB, KF_PUL, "k_puls(c, %PB);", NULL },
    /* 0F */ { "PULU", KM_PB, KF_PUL, "k_pulu(c, %PB);", NULL },
    /* 10 */ { "LDA", KM_IMM8, KF_NONE, "c->a = k_ld8(c, %V8);", NULL },
    /* 11 */ { "LDB", KM_IMM8, KF_NONE, "c->b = k_ld8(c, %V8);", NULL },
    /* 12 */ { "LDA", KM_IDX, KF_NONE, "c->a = k_ld8(c, %V8);", NULL },
    /* 13 */ { "LDB", KM_IDX, KF_NONE, "c->b = k_ld8(c, %V8);", NULL },
    /* 14 */ { "ADDA", KM_IMM8, KF_NONE, "c->a = k_add8(c, c->a, %V8, 0);", NULL },
    /* 15 */ { "ADDB", KM_IMM8, KF_NONE, "c->b = k_add8(c, c->b, %V8, 0);", NULL },
    /* 16 */ { "ADDA", KM_IDX, KF_NONE, "c->a = k_add8(c, c->a, %V8, 0);", NULL },
    /* 17 */ { "ADDB", KM_IDX, KF_NONE, "c->b = k_add8(c, c->b, %V8, 0);", NULL },
    /* 18 */ { "ADCA", KM_IMM8, KF_NONE, "c->a = k_add8(c, c->a, %V8, c->cc & CC_C);", NULL },
    /* 19 */ { "ADCB", KM_IMM8, KF_NONE, "c->b = k_add8(c, c->b, %V8, c->cc & CC_C);", NULL },
    /* 1A */ { "ADCA", KM_IDX, KF_NONE, "c->a = k_add8(c, c->a, %V8, c->cc & CC_C);", NULL },
    /* 1B */ { "ADCB", KM_IDX, KF_NONE, "c->b = k_add8(c, c->b, %V8, c->cc & CC_C);", NULL },
    /* 1C */ { "SUBA", KM_IMM8, KF_NONE, "c->a = k_sub8(c, c->a, %V8, 0);", NULL },
    /* 1D */ { "SUBB", KM_IMM8, KF_NONE, "c->b = k_sub8(c, c->b, %V8, 0);", NULL },
    /* 1E */ { "SUBA", KM_IDX, KF_NONE, "c->a = k_sub8(c, c->a, %V8, 0);", NULL },
    /* 1F */ { "SUBB", KM_IDX, KF_NONE, "c->b = k_sub8(c, c->b, %V8, 0);", NULL },
    /* 20 */ { "SBCA", KM_IMM8, KF_NONE, "c->a = k_sub8(c, c->a, %V8, c->cc & CC_C);", NULL },
    /* 21 */ { "SBCB", KM_IMM8, KF_NONE, "c->b = k_sub8(c, c->b, %V8, c->cc & CC_C);", NULL },
    /* 22 */ { "SBCA", KM_IDX, KF_NONE, "c->a = k_sub8(c, c->a, %V8, c->cc & CC_C);", NULL },
    /* 23 */ { "SBCB", KM_IDX, KF_NONE, "c->b = k_sub8(c, c->b, %V8, c->cc & CC_C);", NULL },
    /* 24 */ { "ANDA", KM_IMM8, KF_NONE, "c->a = k_ld8(c, c->a & %V8);", NULL },
    /* 25 */ { "ANDB", KM_IMM8, KF_NONE, "c->b = k_ld8(c, c->b & %V8);", NULL },
    /* 26 */ { "ANDA", KM_IDX, KF_NONE, "c->a = k_ld8(c, c->a & %V8);", NULL },
    /* 27 */ { "ANDB", KM_IDX, KF_NONE, "c->b = k_ld8(c, c->b & %V8);", NULL },
    /* 28 */ { "BITA", KM_IMM8, KF_NONE, "k_ld8(c, c->a & %V8);", NULL },
    /* 29 */ { "BITB", KM_IMM8, KF_NONE, "k_ld8(c, c->b & %V8);", NULL },
    /* 2A */ { "BITA", KM_IDX, KF_NONE, "k_ld8(c, c->a & %V8);", NULL },
    /* 2B */ { "BITB", KM_IDX, KF_NONE, "k_ld8(c, c->b & %V8);", NULL },
    /* 2C */ { "EORA", KM_IMM8, KF_NONE, "c->a = k_ld8(c, c->a ^ %V8);", NULL },
    /* 2D */ { "EORB", KM_IMM8, KF_NONE, "c->b = k_ld8(c, c->b ^ %V8);", NULL },
    /* 2E */ { "EORA", KM_IDX, KF_NONE, "c->a = k_ld8(c, c->a ^ %V8);", NULL },
    /* 2F */ { "EORB", KM_IDX, KF_NONE, "c->b = k_ld8(c, c->b ^ %V8);", NULL },
    /* 30 */ { "ORA", KM_IMM8, KF_NONE, "c->a = k_ld8(c, c->a | %V8);", NULL },
    /* 31 */ { "ORB", KM_IMM8, KF_NONE, "c->b = k_ld8(c, c->b | %V8);", NULL },
    /* 32 */ { "ORA", KM_IDX, KF_NONE, "c->a = k_ld8(c, c->a | %V8);", NULL },
    /* 33 */ { "ORB", KM_IDX, KF_NONE, "c->b = k_ld8(c, c->b | %V8);", NULL },
    /* 34 */ { "CMPA", KM_IMM8, KF_NONE, "k_sub8(c, c->a, %V8, 0);", NULL },
    /* 35 */ { "CMPB", KM_IMM8, KF_NONE, "k_sub8(c, c->b, %V8, 0);", NULL },
    /* 36 */ { "CMPA", KM_IDX, KF_NONE, "k_sub8(c, c->a, %V8, 0);", NULL },
    /* 37 */ { "CMPB", KM_IDX, KF_NONE, "k_sub8(c, c->b, %V8, 0);", NULL },
    /* 38 */ { "SETLN", KM_IMM8, KF_SETLN, "k_setlines(c, %V8);", NULL },
    /* 39 */ { "SETLN", KM_IDX, KF_SETLN, "k_setlines(c, %V8);", NULL },
    /* 3A */ { "STA", KM_IDX, KF_NONE, "WR8(ea, k_ld8(c, c->a));", NULL },
    /* 3B */ { "STB", KM_IDX, KF_NONE, "WR8(ea, k_ld8(c, c->b));", NULL },
    /* 3C */ { "ANDCC", KM_IMM8, KF_NONE, "c->cc &= %V8;", NULL },
    /* 3D */ { "ORCC", KM_IMM8, KF_NONE, "c->cc |= %V8;", NULL },
    /* 3E */ { "EXG", KM_PB, KF_PUL, "k_exgtfr(c, %PB);", NULL },
    /* 3F */ { "TFR", KM_PB, KF_PUL, "k_exgtfr(c, %PB);", NULL },
    /* 40 */ { "LDD", KM_IMM16, KF_NONE, "k_setd(c, k_ld16(c, %V16));", NULL },
    /* 41 */ { "LDD", KM_IDX, KF_NONE, "k_setd(c, k_ld16(c, %V16));", NULL },
    /* 42 */ { "LDX", KM_IMM16, KF_NONE, "c->x = k_ld16(c, %V16);", NULL },
    /* 43 */ { "LDX", KM_IDX, KF_NONE, "c->x = k_ld16(c, %V16);", NULL },
    /* 44 */ { "LDY", KM_IMM16, KF_NONE, "c->y = k_ld16(c, %V16);", NULL },
    /* 45 */ { "LDY", KM_IDX, KF_NONE, "c->y = k_ld16(c, %V16);", NULL },
    /* 46 */ { "LDU", KM_IMM16, KF_NONE, "c->u = k_ld16(c, %V16);", NULL },
    /* 47 */ { "LDU", KM_IDX, KF_NONE, "c->u = k_ld16(c, %V16);", NULL },
    /* 48 */ { "LDS", KM_IMM16, KF_NONE, "c->s = k_ld16(c, %V16); c->lds = 1;", NULL },
    /* 49 */ { "LDS", KM_IDX, KF_NONE, "c->s = k_ld16(c, %V16); c->lds = 1;", NULL },
    /* 4A */ { "CMPD", KM_IMM16, KF_NONE, "k_sub16(c, K_D(c), %V16);", NULL },
    /* 4B */ { "CMPD", KM_IDX, KF_NONE, "k_sub16(c, K_D(c), %V16);", NULL },
    /* 4C */ { "CMPX", KM_IMM16, KF_NONE, "k_sub16(c, c->x, %V16);", NULL },
    /* 4D */ { "CMPX", KM_IDX, KF_NONE, "k_sub16(c, c->x, %V16);", NULL },
    /* 4E */ { "CMPY", KM_IMM16, KF_NONE, "k_sub16(c, c->y, %V16);", NULL },
    /* 4F */ { "CMPY", KM_IDX, KF_NONE, "k_sub16(c, c->y, %V16);", NULL },
    /* 50 */ { "CMPU", KM_IMM16, KF_NONE, "k_sub16(c, c->u, %V16);", NULL },
    /* 51 */ { "CMPU", KM_IDX, KF_NONE, "k_sub16(c, c->u, %V16);", NULL },
    /* 52 */ { "CMPS", KM_IMM16, KF_NONE, "k_sub16(c, c->s, %V16);", NULL },
    /* 53 */ { "CMPS", KM_IDX, KF_NONE, "k_sub16(c, c->s, %V16);", NULL },
    /* 54 */ { "ADDD", KM_IMM16, KF_NONE, "k_setd(c, k_add16(c, K_D(c), %V16));", NULL },
    /* 55 */ { "ADDD", KM_IDX, KF_NONE, "k_setd(c, k_add16(c, K_D(c), %V16));", NULL },
    /* 56 */ { "SUBD", KM_IMM16, KF_NONE, "k_setd(c, k_sub16(c, K_D(c), %V16));", NULL },
    /* 57 */ { "SUBD", KM_IDX, KF_NONE, "k_setd(c, k_sub16(c, K_D(c), %V16));", NULL },
    /* 58 */ { "STD", KM_IDX, KF_NONE, "WR16(ea, k_ld16(c, K_D(c)));", NULL },
    /* 59 */ { "STX", KM_IDX, KF_NONE, "WR16(ea, k_ld16(c, c->x));", NULL },
    /* 5A */ { "STY", KM_IDX, KF_NONE, "WR16(ea, k_ld16(c, c->y));", NULL },
    /* 5B */ { "STU", KM_IDX, KF_NONE, "WR16(ea, k_ld16(c, c->u));", NULL },
    /* 5C */ { "STS", KM_IDX, KF_NONE, "WR16(ea, k_ld16(c, c->s));", NULL },
    /* 5D-5F */ ILL, ILL, ILL,
    /* 60 */ { "BRA", KM_REL8, KF_JUMP, "JUMP(%T);", NULL },
    /* 61 */ { "BHI", KM_REL8, KF_BRANCH, "", "!(c->cc & (CC_C | CC_Z))" },
    /* 62 */ { "BCC", KM_REL8, KF_BRANCH, "", "!(c->cc & CC_C)" },
    /* 63 */ { "BNE", KM_REL8, KF_BRANCH, "", "!(c->cc & CC_Z)" },
    /* 64 */ { "BVC", KM_REL8, KF_BRANCH, "", "!(c->cc & CC_V)" },
    /* 65 */ { "BPL", KM_REL8, KF_BRANCH, "", "!(c->cc & CC_N)" },
    /* 66 */ { "BGE", KM_REL8, KF_BRANCH, "", "!K_LT(c)" },
    /* 67 */ { "BGT", KM_REL8, KF_BRANCH, "", "!K_LE(c)" },
    /* 68 */ { "LBRA", KM_REL16, KF_JUMP, "JUMP(%T);", NULL },
    /* 69 */ { "LBHI", KM_REL16, KF_BRANCH, "", "!(c->cc & (CC_C | CC_Z))" },
    /* 6A */ { "LBCC", KM_REL16, KF_BRANCH, "", "!(c->cc & CC_C)" },
    /* 6B */ { "LBNE", KM_REL16, KF_BRANCH, "", "!(c->cc & CC_Z)" },
    /* 6C */ { "LBVC", KM_REL16, KF_BRANCH, "", "!(c->cc & CC_V)" },
    /* 6D */ { "LBPL", KM_REL16, KF_BRANCH, "", "!(c->cc & CC_N)" },
    /* 6E */ { "LBGE", KM_REL16, KF_BRANCH, "", "!K_LT(c)" },
    /* 6F */ { "LBGT", KM_REL16, KF_BRANCH, "", "!K_LE(c)" },
    /* 70 */ { "BRN", KM_REL8, KF_NONE, "", NULL },
    /* 71 */ { "BLS", KM_REL8, KF_BRANCH, "", "(c->cc & (CC_C | CC_Z))" },
    /* 72 */ { "BCS", KM_REL8, KF_BRANCH, "", "(c->cc & CC_C)" },
    /* 73 */ { "BEQ", KM_REL8, KF_BRANCH, "", "(c->cc & CC_Z)" },
    /* 74 */ { "BVS", KM_REL8, KF_BRANCH, "", "(c->cc & CC_V)" },
    /* 75 */ { "BMI", KM_REL8, KF_BRANCH, "", "(c->cc & CC_N)" },
    /* 76 */ { "BLT", KM_REL8, KF_BRANCH, "", "K_LT(c)" },
    /* 77 */ { "BLE", KM_REL8, KF_BRANCH, "", "K_LE(c)" },
    /* 78 */ { "LBRN", KM_REL16, KF_NONE, "", NULL },
    /* 79 */ { "LBLS", KM_REL16, KF_BRANCH, "", "(c->cc & (CC_C | CC_Z))" },
    /* 7A */ { "LBCS", KM_REL16, KF_BRANCH, "", "(c->cc & CC_C)" },
    /* 7B */ { "LBEQ", KM_REL16, KF_BRANCH, "", "(c->cc & CC_Z)" },
    /* 7C */ { "LBVS", KM_REL16, KF_BRANCH, "", "(c->cc & CC_V)" },
    /* 7D */ { "LBMI", KM_REL16, KF_BRANCH, "", "(c->cc & CC_N)" },
    /* 7E */ { "LBLT", KM_REL16, KF_BRANCH, "", "K_LT(c)" },
    /* 7F */ { "LBLE", KM_REL16, KF_BRANCH, "", "K_LE(c)" },
    /* 80 */ { "CLRA", KM_INH, KF_NONE, "c->a = k_clr8(c);", NULL },
    /* 81 */ { "CLRB", KM_INH, KF_NONE, "c->b = k_clr8(c);", NULL },
    /* 82 */ { "CLR", KM_IDX, KF_NONE, "WR8(ea, k_clr8(c));", NULL },
    /* 83 */ { "COMA", KM_INH, KF_NONE, "c->a = k_com8(c, c->a);", NULL },
    /* 84 */ { "COMB", KM_INH, KF_NONE, "c->b = k_com8(c, c->b);", NULL },
    /* 85 */ { "COM", KM_IDX, KF_NONE, "WR8(ea, k_com8(c, RD8(ea)));", NULL },
    /* 86 */ { "NEGA", KM_INH, KF_NONE, "c->a = k_sub8(c, 0, c->a, 0);", NULL },
    /* 87 */ { "NEGB", KM_INH, KF_NONE, "c->b = k_sub8(c, 0, c->b, 0);", NULL },
    /* 88 */ { "NEG", KM_IDX, KF_NONE, "WR8(ea, k_sub8(c, 0, RD8(ea), 0));", NULL },
    /* 89 */ { "INCA", KM_INH, KF_NONE, "c->a = k_inc8(c, c->a);", NULL },
    /* 8A */ { "INCB", KM_INH, KF_NONE, "c->b = k_inc8(c, c->b);", NULL },
    /* 8B */ { "INC", KM_IDX, KF_NONE, "WR8(ea, k_inc8(c, RD8(ea)));", NULL },
    /* 8C */ { "DECA", KM_INH, KF_NONE, "c->a = k_dec8(c, c->a);", NULL },
    /* 8D */ { "DECB", KM_INH, KF_NONE, "c->b = k_dec8(c, c->b);", NULL },
    /* 8E */ { "DEC", KM_IDX, KF_NONE, "WR8(ea, k_dec8(c, RD8(ea)));", NULL },
    /* 8F */ { "RTS", KM_INH, KF_RET, "JUMP(k_pull16s(c));", NULL },
    /* 90 */ { "TSTA", KM_INH, KF_NONE, "k_ld8(c, c->a);", NULL },
    /* 91 */ { "TSTB", KM_INH, KF_NONE, "k_ld8(c, c->b);", NULL },
    /* 92 */ { "TST", KM_IDX, KF_NONE, "k_ld8(c, RD8(ea));", NULL },
    /* 93 */ { "LSRA", KM_INH, KF_NONE, "c->a = k_lsr8(c, c->a);", NULL },
    /* 94 */ { "LSRB", KM_INH, KF_NONE, "c->b = k_lsr8(c, c->b);", NULL },
    /* 95 */ { "LSR", KM_IDX, KF_NONE, "WR8(ea, k_lsr8(c, RD8(ea)));", NULL },
    /* 96 */ { "RORA", KM_INH, KF_NONE, "c->a = k_ror8(c, c->a);", NULL },
    /* 97 */ { "RORB", KM_INH, KF_NONE, "c->b = k_ror8(c, c->b);", NULL },
    /* 98 */ { "ROR", KM_IDX, KF_NONE, "WR8(ea, k_ror8(c, RD8(ea)));", NULL },
    /* 99 */ { "ASRA", KM_INH, KF_NONE, "c->a = k_asr8(c, c->a);", NULL },
    /* 9A */ { "ASRB", KM_INH, KF_NONE, "c->b = k_asr8(c, c->b);", NULL },
    /* 9B */ { "ASR", KM_IDX, KF_NONE, "WR8(ea, k_asr8(c, RD8(ea)));", NULL },
    /* 9C */ { "ASLA", KM_INH, KF_NONE, "c->a = k_asl8(c, c->a);", NULL },
    /* 9D */ { "ASLB", KM_INH, KF_NONE, "c->b = k_asl8(c, c->b);", NULL },
    /* 9E */ { "ASL", KM_IDX, KF_NONE, "WR8(ea, k_asl8(c, RD8(ea)));", NULL },
    /* 9F */ { "RTI", KM_INH, KF_RET, "k_rti(c); RETDYN();", NULL },
    /* A0 */ { "ROLA", KM_INH, KF_NONE, "c->a = k_rol8(c, c->a);", NULL },
    /* A1 */ { "ROLB", KM_INH, KF_NONE, "c->b = k_rol8(c, c->b);", NULL },
    /* A2 */ { "ROL", KM_IDX, KF_NONE, "WR8(ea, k_rol8(c, RD8(ea)));", NULL },
    /* A3 */ { "LSRW", KM_IDX, KF_NONE, "WR16(ea, k_lsr16n(c, RD16(ea), 1));", NULL },
    /* A4 */ { "RORW", KM_IDX, KF_NONE, "WR16(ea, k_ror16n(c, RD16(ea), 1));", NULL },
    /* A5 */ { "ASRW", KM_IDX, KF_NONE, "WR16(ea, k_asr16n(c, RD16(ea), 1));", NULL },
    /* A6 */ { "ASLW", KM_IDX, KF_NONE, "WR16(ea, k_asl16n(c, RD16(ea), 1));", NULL },
    /* A7 */ { "ROLW", KM_IDX, KF_NONE, "WR16(ea, k_rol16n(c, RD16(ea), 1));", NULL },
    /* A8 */ { "JMP", KM_IDX, KF_JUMP, "JUMP(ea);", NULL },
    /* A9 */ { "JSR", KM_IDX, KF_CALL, "k_push16s(c, %N); JUMP(ea);", NULL },
    /* AA */ { "BSR", KM_REL8, KF_CALL, "k_push16s(c, %N); JUMP(%T);", NULL },
    /* AB */ { "LBSR", KM_REL16, KF_CALL, "k_push16s(c, %N); JUMP(%T);", NULL },
    /* AC */ { "DBJNZ", KM_REL8, KF_LOOP, "c->b = k_dec8(c, c->b);", "c->b != 0" },
    /* AD */ { "DXJNZ", KM_REL8, KF_LOOP, "c->x = k_dec16nzv(c, c->x);", "c->x != 0" },
    /* AE */ { "NOP", KM_INH, KF_NONE, "", NULL },
    /* AF */ ILL,
    /* B0 */ { "ABX", KM_INH, KF_NONE, "c->x = (uint16_t)(c->x + c->b);", NULL },
    /* B1 */ { "DAA", KM_INH, KF_NONE, "k_daa(c);", NULL },
    /* B2 */ { "SEX", KM_INH, KF_NONE, "k_setd(c, k_ld16nz(c, (uint16_t)(int16_t)(int8_t)c->b));", NULL },
    /* B3 */ { "MUL", KM_INH, KF_NONE, "k_mul(c);", NULL },
    /* B4 */ { "LMUL", KM_INH, KF_NONE, "k_lmul(c);", NULL },
    /* B5 */ { "DIVX", KM_INH, KF_NONE, "k_divx(c);", NULL },
    /* B6 */ { "BMOVE", KM_INH, KF_NONE, "k_bmove(c);", NULL },
    /* B7 */ { "MOVE", KM_INH, KF_NONE, "k_move(c);", NULL },
    /* B8 */ { "LSRD", KM_CNT, KF_NONE, "k_setd(c, k_lsr16n(c, K_D(c), %CNT));", NULL },
    /* B9 */ { "LSRW", KM_IDX, KF_NONE, "WR16(ea, k_lsr16n(c, RD16(ea), c->a));", NULL },
    /* BA */ { "RORD", KM_CNT, KF_NONE, "k_setd(c, k_ror16n(c, K_D(c), %CNT));", NULL },
    /* BB */ { "RORW", KM_IDX, KF_NONE, "WR16(ea, k_ror16n(c, RD16(ea), c->a));", NULL },
    /* BC */ { "ASRD", KM_CNT, KF_NONE, "k_setd(c, k_asr16n(c, K_D(c), %CNT));", NULL },
    /* BD */ { "ASRW", KM_IDX, KF_NONE, "WR16(ea, k_asr16n(c, RD16(ea), c->a));", NULL },
    /* BE */ { "ASLD", KM_CNT, KF_NONE, "k_setd(c, k_asl16n(c, K_D(c), %CNT));", NULL },
    /* BF */ { "ASLW", KM_IDX, KF_NONE, "WR16(ea, k_asl16n(c, RD16(ea), c->a));", NULL },
    /* C0 */ { "ROLD", KM_CNT, KF_NONE, "k_setd(c, k_rol16n(c, K_D(c), %CNT));", NULL },
    /* C1 */ { "ROLW", KM_IDX, KF_NONE, "WR16(ea, k_rol16n(c, RD16(ea), c->a));", NULL },
    /* C2 */ { "CLRD", KM_INH, KF_NONE, "k_setd(c, k_clr16(c));", NULL },
    /* C3 */ { "CLRW", KM_IDX, KF_NONE, "WR16(ea, k_clr16(c));", NULL },
    /* C4 */ { "NEGD", KM_INH, KF_NONE, "k_setd(c, k_sub16(c, 0, K_D(c)));", NULL },
    /* C5 */ { "NEGW", KM_IDX, KF_NONE, "WR16(ea, k_sub16(c, 0, RD16(ea)));", NULL },
    /* C6 */ { "INCD", KM_INH, KF_NONE, "k_setd(c, k_inc16(c, K_D(c)));", NULL },
    /* C7 */ { "INCW", KM_IDX, KF_NONE, "WR16(ea, k_inc16(c, RD16(ea)));", NULL },
    /* C8 */ { "DECD", KM_INH, KF_NONE, "k_setd(c, k_dec16(c, K_D(c)));", NULL },
    /* C9 */ { "DECW", KM_IDX, KF_NONE, "WR16(ea, k_dec16(c, RD16(ea)));", NULL },
    /* CA */ { "TSTD", KM_INH, KF_NONE, "k_ld16(c, K_D(c));", NULL },
    /* CB */ { "TSTW", KM_IDX, KF_NONE, "k_ld16(c, RD16(ea));", NULL },
    /* CC */ { "ABSA", KM_INH, KF_NONE, "c->a = k_abs8(c, c->a);", NULL },
    /* CD */ { "ABSB", KM_INH, KF_NONE, "c->b = k_abs8(c, c->b);", NULL },
    /* CE */ { "ABSD", KM_INH, KF_NONE, "k_setd(c, k_abs16(c, K_D(c)));", NULL },
    /* CF */ { "BSET", KM_INH, KF_NONE, "k_bset(c);", NULL },
    /* D0 */ { "BSETW", KM_INH, KF_NONE, "k_bsetw(c);", NULL },
    /* D1-DF */ ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL,
    /* E0-EF */ ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL,
    /* F0-FF */ ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL, ILL,
};

int k_idx_info(uint8_t p, uint8_t *kind, uint8_t *reg, uint8_t *ind)
{
    *ind = (p >> 3) & 1;
    *reg = KR_NONE;
    switch (p) {
    case 0x07: case 0x0F: *kind = KI_EXT; return 2;
    case 0xC4: case 0xCC: *kind = KI_DIRECT; return 1;
    default: break;
    }
    switch ((p >> 4) & 7) {
    case 2: *reg = KR_X; break;
    case 3: *reg = KR_Y; break;
    case 5: *reg = KR_U; break;
    case 6: *reg = KR_S; break;
    case 7: *reg = KR_PC; break;
    default: *kind = KI_INVALID; return 0;
    }
    if (p & 0x80) {
        switch (p & 7) {
        case 0: *kind = KI_ACCA; return 0;
        case 1: *kind = KI_ACCB; return 0;
        case 7: *kind = KI_ACCD; return 0;
        default: *kind = KI_INVALID; *reg = KR_NONE; return 0;
        }
    }
    switch (p & 7) {
    case 0: *kind = KI_POSTINC1; return 0;
    case 1: *kind = KI_POSTINC2; return 0;
    case 2: *kind = KI_PREDEC1; return 0;
    case 3: *kind = KI_PREDEC2; return 0;
    case 4: *kind = KI_OFF8; return 1;
    case 5: *kind = KI_OFF16; return 2;
    case 6: *kind = KI_ZERO; return 0;
    default: *kind = KI_INVALID; *reg = KR_NONE; return 0;
    }
}

int k_decode(const uint8_t *b, uint16_t pc, KInsn *in)
{
    memset(in, 0, sizeof(*in));
    in->pc = pc;
    in->op = b[0];
    in->mode = k_opinfo[b[0]].mode;
    switch (in->mode) {
    case KM_ILL:
    case KM_INH:
        in->len = 1;
        break;
    case KM_IMM8:
        in->imm = b[1];
        in->len = 2;
        break;
    case KM_IMM16:
        in->imm = (uint16_t)(b[1] << 8 | b[2]);
        in->len = 3;
        break;
    case KM_PB:
    case KM_CNT:
        in->post = b[1];
        in->imm = b[1];
        in->len = 2;
        break;
    case KM_REL8:
        in->len = 2;
        in->target = (uint16_t)(pc + 2 + (int8_t)b[1]);
        break;
    case KM_REL16:
        in->len = 3;
        in->target = (uint16_t)(pc + 3 + (int16_t)(b[1] << 8 | b[2]));
        break;
    case KM_IDX: {
        int extra;
        in->post = b[1];
        extra = k_idx_info(b[1], &in->ikind, &in->ireg, &in->ind);
        if (extra == 1)
            in->imm = b[2];
        else if (extra == 2)
            in->imm = (uint16_t)(b[2] << 8 | b[3]);
        in->len = (uint8_t)(2 + extra);
        break;
    }
    }
    return in->len;
}

/* Modelo de ciclos aproximado (ver documentación de MAME: cada acceso al bus
 * cuesta 1 ciclo, más ciclos internos explícitos). */
static int idx_overhead(const KInsn *in)
{
    int c;
    switch (in->ikind) {
    case KI_ZERO: c = 2; break;
    case KI_POSTINC1: case KI_PREDEC1: c = 3; break;
    case KI_POSTINC2: case KI_PREDEC2: c = 4; break;
    case KI_OFF8: c = 4; break;
    case KI_OFF16: c = 5; break;
    case KI_ACCA: case KI_ACCB: case KI_ACCD: c = 3; break;
    case KI_EXT: c = 4; break;
    case KI_DIRECT: c = 3; break;
    default: c = 2; break;
    }
    if (in->ind)
        c += 3;
    return c;
}

static int popcount8(unsigned v)
{
    int n = 0;
    while (v) { n += v & 1; v >>= 1; }
    return n;
}

int k_cycles(const KInsn *in)
{
    uint8_t op = in->op;
    int ix = (in->mode == KM_IDX) ? idx_overhead(in) : 0;
    switch (op) {
    case 0x08: case 0x09: case 0x0A: case 0x0B: return 1 + ix + 1;
    case 0x0C: case 0x0D: case 0x0E: case 0x0F: {
        int n = popcount8(in->post & 0x0F) + 2 * popcount8(in->post & 0xF0);
        return 4 + n;
    }
    case 0x38: return 2;
    case 0x3C: case 0x3D: return 3;
    case 0x3E: return 5;
    case 0x3F: return 4;
    case 0x8F: return 4;
    case 0x9F: return 15;
    case 0xA8: return 1 + ix;
    case 0xA9: return 1 + ix + 3;
    case 0xAA: return 6;
    case 0xAB: return 7;
    case 0xAC: case 0xAD: return 4;
    case 0xB3: return 10;
    case 0xB4: return 22;
    case 0xB5: return 11;
    case 0xB6: case 0xCF: case 0xD0: return 1; /* el resto lo cuenta el helper */
    case 0xB7: return 3;
    default: break;
    }
    switch (in->mode) {
    case KM_ILL: case KM_INH: return 1;
    case KM_IMM8: return 2;
    case KM_IMM16: return 3;
    case KM_CNT: return 3;
    case KM_REL8: return 3;
    case KM_REL16: return 4;
    case KM_PB: return 4;
    case KM_IDX: {
        /* lecturas/escrituras de datos */
        int acc = 1;
        if ((op >= 0x41 && op <= 0x5C) || op == 0xCB) acc = 2;
        if (op == 0x85 || op == 0x88 || op == 0x8B || op == 0x8E || op == 0x95 ||
            op == 0x98 || op == 0x9B || op == 0x9E || op == 0xA2) acc = 3;
        if ((op >= 0xA3 && op <= 0xA7) || op == 0xC5 || op == 0xC7 || op == 0xC9) acc = 5;
        if (op == 0xB9 || op == 0xBB || op == 0xBD || op == 0xBF || op == 0xC1) acc = 6;
        if (op == 0xC3) acc = 2;
        /* TST con dirección extendida (0x92): 7 ciclos en MAME y 6 en este modelo. Medido en las 40 000 primeras
         * lecturas de TST $1FCA del arranque (ver docs/SIMPSONS-DIVERGENCIA.md en arcade-recomp): sin este ciclo el
         * recompilador entraba a la primera IRQ unos 6 fotogramas antes que MAME. Los demás modos de TST no se midieron. */
        if (op == 0x92 && in->ikind == KI_EXT) acc += 1;
        return 1 + ix + acc;
    }
    default: return 1;
    }
}

static const char *regname(int r)
{
    static const char *n[] = { "?", "X", "Y", "U", "S", "PC" };
    return n[r];
}

static void fmt_idx(const KInsn *in, char *o, int n)
{
    char t[48];
    const char *r = regname(in->ireg);
    switch (in->ikind) {
    case KI_POSTINC1: snprintf(t, sizeof t, ",%s+", r); break;
    case KI_POSTINC2: snprintf(t, sizeof t, ",%s++", r); break;
    case KI_PREDEC1: snprintf(t, sizeof t, ",-%s", r); break;
    case KI_PREDEC2: snprintf(t, sizeof t, ",--%s", r); break;
    case KI_OFF8: snprintf(t, sizeof t, "%d,%s", (int8_t)in->imm, r); break;
    case KI_OFF16: snprintf(t, sizeof t, "$%04X,%s", in->imm, r); break;
    case KI_ZERO: snprintf(t, sizeof t, ",%s", r); break;
    case KI_ACCA: snprintf(t, sizeof t, "A,%s", r); break;
    case KI_ACCB: snprintf(t, sizeof t, "B,%s", r); break;
    case KI_ACCD: snprintf(t, sizeof t, "D,%s", r); break;
    case KI_EXT: snprintf(t, sizeof t, "$%04X", in->imm); break;
    case KI_DIRECT: snprintf(t, sizeof t, "<$%02X", in->imm); break;
    default: snprintf(t, sizeof t, "<idx invalido %02X>", in->post); break;
    }
    if (in->ind)
        snprintf(o, n, "[%s]", t);
    else
        snprintf(o, n, "%s", t);
}

void k_disasm(const KInsn *in, char *out, int outlen)
{
    const KOpInfo *oi = &k_opinfo[in->op];
    char ops[64] = "";
    switch (in->mode) {
    case KM_IMM8: snprintf(ops, sizeof ops, "#$%02X", in->imm); break;
    case KM_IMM16: snprintf(ops, sizeof ops, "#$%04X", in->imm); break;
    case KM_PB: snprintf(ops, sizeof ops, "$%02X", in->post); break;
    case KM_CNT: snprintf(ops, sizeof ops, "#%d", in->post); break;
    case KM_REL8: case KM_REL16: snprintf(ops, sizeof ops, "$%04X", in->target); break;
    case KM_IDX: fmt_idx(in, ops, sizeof ops); break;
    case KM_ILL: snprintf(ops, sizeof ops, "$%02X", in->op); break;
    default: break;
    }
    snprintf(out, outlen, "%-6s %s", oi->name, ops);
}
