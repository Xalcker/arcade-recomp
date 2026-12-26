/*
 * Las instrucciones de la CPU Konami. Cada fila: código, nombre, modo, a dónde sigue y lo que hace, en C. De la misma fila salen el
 * intérprete (konami.c, que la compila) y el código recompilado (nucleos/konami_gen, que copia su texto), así que no pueden hacer cosas
 * distintas.
 *
 * Lo que puede nombrar una fila (konami_ops.h):
 *
 *   k, g          la CPU y la placa
 *   ea            la dirección efectiva, ya calculada
 *   V8, V16       el operando: el inmediato o, con el modo indexado, lo que hay en ea
 *   PB, CUENTA    el byte de registros y la cuenta de desplazamiento
 *   DESTINO, SIG  a dónde salta y la instrucción de después. k->pc ya es SIG al empezar
 *   LEE, LEE16, ESCRIBE, ESCRIBE16 y ESPERA(n), que llevan la cuenta de los ciclos: cada acceso es uno
 *
 * Los ciclos y el orden de los accesos son los de MAME 0.289, medidos uno por uno (PROCEDENCIA.md).
 */
#define KONAMI_TABLA(OP) \
    OP(0x08, "LEAX", IDX, SIGUE, k->x = ea; kon_cero16(k, ea); ESPERA(1)) \
    OP(0x09, "LEAY", IDX, SIGUE, k->y = ea; kon_cero16(k, ea); ESPERA(1)) \
    OP(0x0A, "LEAU", IDX, SIGUE, k->u = ea; ESPERA(1)) \
    OP(0x0B, "LEAS", IDX, SIGUE, k->s = ea; k->lds = 1; ESPERA(1)) \
    OP(0x0C, "PSHS", PB, SIGUE, kon_pshs(g, PB)) \
    OP(0x0D, "PSHU", PB, SIGUE, kon_pshu(g, PB)) \
    OP(0x0E, "PULS", PB, PILA, kon_puls(g, PB)) \
    OP(0x0F, "PULU", PB, PILA, kon_pulu(g, PB)) \
    OP(0x10, "LDA", IMM8, SIGUE, k->a = kon_ld8(k, V8)) \
    OP(0x11, "LDB", IMM8, SIGUE, k->b = kon_ld8(k, V8)) \
    OP(0x12, "LDA", IDX, SIGUE, k->a = kon_ld8(k, V8)) \
    OP(0x13, "LDB", IDX, SIGUE, k->b = kon_ld8(k, V8)) \
    OP(0x14, "ADDA", IMM8, SIGUE, k->a = kon_add8(k, k->a, V8, 0)) \
    OP(0x15, "ADDB", IMM8, SIGUE, k->b = kon_add8(k, k->b, V8, 0)) \
    OP(0x16, "ADDA", IDX, SIGUE, k->a = kon_add8(k, k->a, V8, 0)) \
    OP(0x17, "ADDB", IDX, SIGUE, k->b = kon_add8(k, k->b, V8, 0)) \
    OP(0x18, "ADCA", IMM8, SIGUE, k->a = kon_add8(k, k->a, V8, k->cc & KON_C)) \
    OP(0x19, "ADCB", IMM8, SIGUE, k->b = kon_add8(k, k->b, V8, k->cc & KON_C)) \
    OP(0x1A, "ADCA", IDX, SIGUE, k->a = kon_add8(k, k->a, V8, k->cc & KON_C)) \
    OP(0x1B, "ADCB", IDX, SIGUE, k->b = kon_add8(k, k->b, V8, k->cc & KON_C)) \
    OP(0x1C, "SUBA", IMM8, SIGUE, k->a = kon_sub8(k, k->a, V8, 0)) \
    OP(0x1D, "SUBB", IMM8, SIGUE, k->b = kon_sub8(k, k->b, V8, 0)) \
    OP(0x1E, "SUBA", IDX, SIGUE, k->a = kon_sub8(k, k->a, V8, 0)) \
    OP(0x1F, "SUBB", IDX, SIGUE, k->b = kon_sub8(k, k->b, V8, 0)) \
    OP(0x20, "SBCA", IMM8, SIGUE, k->a = kon_sub8(k, k->a, V8, k->cc & KON_C)) \
    OP(0x21, "SBCB", IMM8, SIGUE, k->b = kon_sub8(k, k->b, V8, k->cc & KON_C)) \
    OP(0x22, "SBCA", IDX, SIGUE, k->a = kon_sub8(k, k->a, V8, k->cc & KON_C)) \
    OP(0x23, "SBCB", IDX, SIGUE, k->b = kon_sub8(k, k->b, V8, k->cc & KON_C)) \
    OP(0x24, "ANDA", IMM8, SIGUE, k->a = kon_ld8(k, k->a & V8)) \
    OP(0x25, "ANDB", IMM8, SIGUE, k->b = kon_ld8(k, k->b & V8)) \
    OP(0x26, "ANDA", IDX, SIGUE, k->a = kon_ld8(k, k->a & V8)) \
    OP(0x27, "ANDB", IDX, SIGUE, k->b = kon_ld8(k, k->b & V8)) \
    OP(0x28, "BITA", IMM8, SIGUE, kon_ld8(k, k->a & V8)) \
    OP(0x29, "BITB", IMM8, SIGUE, kon_ld8(k, k->b & V8)) \
    OP(0x2A, "BITA", IDX, SIGUE, kon_ld8(k, k->a & V8)) \
    OP(0x2B, "BITB", IDX, SIGUE, kon_ld8(k, k->b & V8)) \
    OP(0x2C, "EORA", IMM8, SIGUE, k->a = kon_ld8(k, k->a ^ V8)) \
    OP(0x2D, "EORB", IMM8, SIGUE, k->b = kon_ld8(k, k->b ^ V8)) \
    OP(0x2E, "EORA", IDX, SIGUE, k->a = kon_ld8(k, k->a ^ V8)) \
    OP(0x2F, "EORB", IDX, SIGUE, k->b = kon_ld8(k, k->b ^ V8)) \
    OP(0x30, "ORA", IMM8, SIGUE, k->a = kon_ld8(k, k->a | V8)) \
    OP(0x31, "ORB", IMM8, SIGUE, k->b = kon_ld8(k, k->b | V8)) \
    OP(0x32, "ORA", IDX, SIGUE, k->a = kon_ld8(k, k->a | V8)) \
    OP(0x33, "ORB", IDX, SIGUE, k->b = kon_ld8(k, k->b | V8)) \
    OP(0x34, "CMPA", IMM8, SIGUE, kon_sub8(k, k->a, V8, 0)) \
    OP(0x35, "CMPB", IMM8, SIGUE, kon_sub8(k, k->b, V8, 0)) \
    OP(0x36, "CMPA", IDX, SIGUE, kon_sub8(k, k->a, V8, 0)) \
    OP(0x37, "CMPB", IDX, SIGUE, kon_sub8(k, k->b, V8, 0)) \
    OP(0x38, "SETLN", IMM8, LINEAS, konami_lineas(g, V8)) \
    OP(0x39, "SETLN", IDX, LINEAS, konami_lineas(g, V8)) \
    OP(0x3A, "STA", IDX, SIGUE, ESCRIBE(ea, kon_ld8(k, k->a))) \
    OP(0x3B, "STB", IDX, SIGUE, ESCRIBE(ea, kon_ld8(k, k->b))) \
    OP(0x3C, "ANDCC", IMM8, SIGUE, k->cc &= V8) \
    OP(0x3D, "ORCC", IMM8, SIGUE, k->cc |= V8) \
    OP(0x3E, "EXG", PB, PILA, kon_exg_tfr(g, PB)) \
    OP(0x3F, "TFR", PB, PILA, kon_exg_tfr(g, PB)) \
    OP(0x40, "LDD", IMM16, SIGUE, kon_poner_d(k, kon_ld16(k, V16))) \
    OP(0x41, "LDD", IDX, SIGUE, kon_poner_d(k, kon_ld16(k, V16))) \
    OP(0x42, "LDX", IMM16, SIGUE, k->x = kon_ld16(k, V16)) \
    OP(0x43, "LDX", IDX, SIGUE, k->x = kon_ld16(k, V16)) \
    OP(0x44, "LDY", IMM16, SIGUE, k->y = kon_ld16(k, V16)) \
    OP(0x45, "LDY", IDX, SIGUE, k->y = kon_ld16(k, V16)) \
    OP(0x46, "LDU", IMM16, SIGUE, k->u = kon_ld16(k, V16)) \
    OP(0x47, "LDU", IDX, SIGUE, k->u = kon_ld16(k, V16)) \
    OP(0x48, "LDS", IMM16, SIGUE, k->s = kon_ld16(k, V16); k->lds = 1) \
    OP(0x49, "LDS", IDX, SIGUE, k->s = kon_ld16(k, V16); k->lds = 1) \
    OP(0x4A, "CMPD", IMM16, SIGUE, kon_sub16(k, KON_D(k), V16)) \
    OP(0x4B, "CMPD", IDX, SIGUE, kon_sub16(k, KON_D(k), V16)) \
    OP(0x4C, "CMPX", IMM16, SIGUE, kon_sub16(k, k->x, V16)) \
    OP(0x4D, "CMPX", IDX, SIGUE, kon_sub16(k, k->x, V16)) \
    OP(0x4E, "CMPY", IMM16, SIGUE, kon_sub16(k, k->y, V16)) \
    OP(0x4F, "CMPY", IDX, SIGUE, kon_sub16(k, k->y, V16)) \
    OP(0x50, "CMPU", IMM16, SIGUE, kon_sub16(k, k->u, V16)) \
    OP(0x51, "CMPU", IDX, SIGUE, kon_sub16(k, k->u, V16)) \
    OP(0x52, "CMPS", IMM16, SIGUE, kon_sub16(k, k->s, V16)) \
    OP(0x53, "CMPS", IDX, SIGUE, kon_sub16(k, k->s, V16)) \
    OP(0x54, "ADDD", IMM16, SIGUE, kon_poner_d(k, kon_add16(k, KON_D(k), V16))) \
    OP(0x55, "ADDD", IDX, SIGUE, kon_poner_d(k, kon_add16(k, KON_D(k), V16))) \
    OP(0x56, "SUBD", IMM16, SIGUE, kon_poner_d(k, kon_sub16(k, KON_D(k), V16))) \
    OP(0x57, "SUBD", IDX, SIGUE, kon_poner_d(k, kon_sub16(k, KON_D(k), V16))) \
    OP(0x58, "STD", IDX, SIGUE, ESCRIBE16(ea, kon_ld16(k, KON_D(k)))) \
    OP(0x59, "STX", IDX, SIGUE, ESCRIBE16(ea, kon_ld16(k, k->x))) \
    OP(0x5A, "STY", IDX, SIGUE, ESCRIBE16(ea, kon_ld16(k, k->y))) \
    OP(0x5B, "STU", IDX, SIGUE, ESCRIBE16(ea, kon_ld16(k, k->u))) \
    OP(0x5C, "STS", IDX, SIGUE, ESCRIBE16(ea, kon_ld16(k, k->s))) \
    OP(0x60, "BRA", REL8, SALTO, k->pc = DESTINO; ESPERA(1)) \
    OP(0x61, "BHI", REL8, RAMA, if (!(k->cc & (KON_C | KON_Z))) k->pc = DESTINO; ESPERA(1)) \
    OP(0x62, "BCC", REL8, RAMA, if (!(k->cc & KON_C)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x63, "BNE", REL8, RAMA, if (!(k->cc & KON_Z)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x64, "BVC", REL8, RAMA, if (!(k->cc & KON_V)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x65, "BPL", REL8, RAMA, if (!(k->cc & KON_N)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x66, "BGE", REL8, RAMA, if (!KON_MENOR(k)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x67, "BGT", REL8, RAMA, if (!KON_MENOR(k) && !(k->cc & KON_Z)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x68, "LBRA", REL16, SALTO, k->pc = DESTINO; ESPERA(1)) \
    OP(0x69, "LBHI", REL16, RAMA, if (!(k->cc & (KON_C | KON_Z))) k->pc = DESTINO; ESPERA(1)) \
    OP(0x6A, "LBCC", REL16, RAMA, if (!(k->cc & KON_C)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x6B, "LBNE", REL16, RAMA, if (!(k->cc & KON_Z)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x6C, "LBVC", REL16, RAMA, if (!(k->cc & KON_V)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x6D, "LBPL", REL16, RAMA, if (!(k->cc & KON_N)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x6E, "LBGE", REL16, RAMA, if (!KON_MENOR(k)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x6F, "LBGT", REL16, RAMA, if (!KON_MENOR(k) && !(k->cc & KON_Z)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x70, "BRN", REL8, SIGUE, ESPERA(1)) \
    OP(0x71, "BLS", REL8, RAMA, if (k->cc & (KON_C | KON_Z)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x72, "BCS", REL8, RAMA, if (k->cc & KON_C) k->pc = DESTINO; ESPERA(1)) \
    OP(0x73, "BEQ", REL8, RAMA, if (k->cc & KON_Z) k->pc = DESTINO; ESPERA(1)) \
    OP(0x74, "BVS", REL8, RAMA, if (k->cc & KON_V) k->pc = DESTINO; ESPERA(1)) \
    OP(0x75, "BMI", REL8, RAMA, if (k->cc & KON_N) k->pc = DESTINO; ESPERA(1)) \
    OP(0x76, "BLT", REL8, RAMA, if (KON_MENOR(k)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x77, "BLE", REL8, RAMA, if (KON_MENOR(k) || (k->cc & KON_Z)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x78, "LBRN", REL16, SIGUE, ESPERA(1)) \
    OP(0x79, "LBLS", REL16, RAMA, if (k->cc & (KON_C | KON_Z)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x7A, "LBCS", REL16, RAMA, if (k->cc & KON_C) k->pc = DESTINO; ESPERA(1)) \
    OP(0x7B, "LBEQ", REL16, RAMA, if (k->cc & KON_Z) k->pc = DESTINO; ESPERA(1)) \
    OP(0x7C, "LBVS", REL16, RAMA, if (k->cc & KON_V) k->pc = DESTINO; ESPERA(1)) \
    OP(0x7D, "LBMI", REL16, RAMA, if (k->cc & KON_N) k->pc = DESTINO; ESPERA(1)) \
    OP(0x7E, "LBLT", REL16, RAMA, if (KON_MENOR(k)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x7F, "LBLE", REL16, RAMA, if (KON_MENOR(k) || (k->cc & KON_Z)) k->pc = DESTINO; ESPERA(1)) \
    OP(0x80, "CLRA", INH, SIGUE, k->a = kon_clr8(k)) \
    OP(0x81, "CLRB", INH, SIGUE, k->b = kon_clr8(k)) \
    OP(0x82, "CLR", IDX, SIGUE, LEE(ea); ESPERA(1); ESCRIBE(ea, kon_clr8(k))) \
    OP(0x83, "COMA", INH, SIGUE, k->a = kon_com8(k, k->a)) \
    OP(0x84, "COMB", INH, SIGUE, k->b = kon_com8(k, k->b)) \
    OP(0x85, "COM", IDX, SIGUE, const uint8_t v = LEE(ea); ESCRIBE(ea, kon_com8(k, v))) \
    OP(0x86, "NEGA", INH, SIGUE, k->a = kon_sub8(k, 0, k->a, 0)) \
    OP(0x87, "NEGB", INH, SIGUE, k->b = kon_sub8(k, 0, k->b, 0)) \
    OP(0x88, "NEG", IDX, SIGUE, const uint8_t v = LEE(ea); ESCRIBE(ea, kon_sub8(k, 0, v, 0))) \
    OP(0x89, "INCA", INH, SIGUE, k->a = kon_inc8(k, k->a)) \
    OP(0x8A, "INCB", INH, SIGUE, k->b = kon_inc8(k, k->b)) \
    OP(0x8B, "INC", IDX, SIGUE, const uint8_t v = LEE(ea); ESPERA(1); ESCRIBE(ea, kon_inc8(k, v))) \
    OP(0x8C, "DECA", INH, SIGUE, k->a = kon_dec8(k, k->a)) \
    OP(0x8D, "DECB", INH, SIGUE, k->b = kon_dec8(k, k->b)) \
    OP(0x8E, "DEC", IDX, SIGUE, const uint8_t v = LEE(ea); ESPERA(1); ESCRIBE(ea, kon_dec8(k, v))) \
    OP(0x8F, "RTS", INH, RETORNO, k->pc = kon_sacar16s(g); ESPERA(1)) \
    OP(0x90, "TSTA", INH, SIGUE, kon_ld8(k, k->a)) \
    OP(0x91, "TSTB", INH, SIGUE, kon_ld8(k, k->b)) \
    OP(0x92, "TST", IDX, SIGUE, kon_ld8(k, LEE(ea)); ESPERA(1)) \
    OP(0x93, "LSRA", INH, SIGUE, k->a = kon_lsr8(k, k->a)) \
    OP(0x94, "LSRB", INH, SIGUE, k->b = kon_lsr8(k, k->b)) \
    OP(0x95, "LSR", IDX, SIGUE, const uint8_t v = LEE(ea); ESCRIBE(ea, kon_lsr8(k, v))) \
    OP(0x96, "RORA", INH, SIGUE, k->a = kon_ror8(k, k->a)) \
    OP(0x97, "RORB", INH, SIGUE, k->b = kon_ror8(k, k->b)) \
    OP(0x98, "ROR", IDX, SIGUE, const uint8_t v = LEE(ea); ESCRIBE(ea, kon_ror8(k, v))) \
    OP(0x99, "ASRA", INH, SIGUE, k->a = kon_asr8(k, k->a)) \
    OP(0x9A, "ASRB", INH, SIGUE, k->b = kon_asr8(k, k->b)) \
    OP(0x9B, "ASR", IDX, SIGUE, const uint8_t v = LEE(ea); ESCRIBE(ea, kon_asr8(k, v))) \
    OP(0x9C, "ASLA", INH, SIGUE, k->a = kon_asl8(k, k->a)) \
    OP(0x9D, "ASLB", INH, SIGUE, k->b = kon_asl8(k, k->b)) \
    OP(0x9E, "ASL", IDX, SIGUE, const uint8_t v = LEE(ea); ESCRIBE(ea, kon_asl8(k, v))) \
    OP(0x9F, "RTI", INH, RETORNO, kon_rti(g)) \
    OP(0xA0, "ROLA", INH, SIGUE, k->a = kon_rol8(k, k->a)) \
    OP(0xA1, "ROLB", INH, SIGUE, k->b = kon_rol8(k, k->b)) \
    OP(0xA2, "ROL", IDX, SIGUE, const uint8_t v = LEE(ea); ESCRIBE(ea, kon_rol8(k, v))) \
    OP(0xA3, "LSRW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESCRIBE16(ea, kon_lsr16(k, v, 1))) \
    OP(0xA4, "RORW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESCRIBE16(ea, kon_ror16(k, v, 1))) \
    OP(0xA5, "ASRW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESCRIBE16(ea, kon_asr16(k, v, 1))) \
    OP(0xA6, "ASLW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESCRIBE16(ea, kon_asl16(k, v, 1))) \
    OP(0xA7, "ROLW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESCRIBE16(ea, kon_rol16(k, v, 1))) \
    OP(0xA8, "JMP", IDX, SALTO, k->pc = ea) \
    OP(0xA9, "JSR", IDX, LLAMADA, ESPERA(2); kon_meter16s(g, SIG); k->pc = ea) \
    OP(0xAA, "BSR", REL8, LLAMADA, ESPERA(2); kon_meter16s(g, SIG); k->pc = DESTINO) \
    OP(0xAB, "LBSR", REL16, LLAMADA, ESPERA(2); kon_meter16s(g, SIG); k->pc = DESTINO) \
    OP(0xAC, "DBJNZ", REL8, RAMA, k->b = kon_dec8(k, k->b); if (k->b) k->pc = DESTINO; ESPERA(2)) \
    OP(0xAD, "DXJNZ", REL8, RAMA, k->x = kon_dec16_sin_c(k, k->x); if (k->x) k->pc = DESTINO; ESPERA(2)) \
    OP(0xAE, "NOP", INH, SIGUE, (void)0) \
    OP(0xB0, "ABX", INH, SIGUE, k->x = (uint16_t)(k->x + k->b)) \
    OP(0xB1, "DAA", INH, SIGUE, kon_daa(k)) \
    OP(0xB2, "SEX", INH, SIGUE, kon_sex(k)) \
    OP(0xB3, "MUL", INH, SIGUE, kon_mul(k); ESPERA(9)) \
    OP(0xB4, "LMUL", INH, SIGUE, kon_lmul(k); ESPERA(21)) \
    OP(0xB5, "DIVX", INH, SIGUE, kon_divx(k); ESPERA(10)) \
    OP(0xB6, "BMOVE", INH, BLOQUE, kon_bmove(g)) \
    OP(0xB7, "MOVE", INH, SIGUE, kon_move(g)) \
    OP(0xB8, "LSRD", CNT, SIGUE, kon_poner_d(k, kon_lsr16(k, KON_D(k), CUENTA)); ESPERA(CUENTA & 15)) \
    OP(0xB9, "LSRW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESPERA(k->a & 15); ESCRIBE16(ea, kon_lsr16(k, v, k->a))) \
    OP(0xBA, "RORD", CNT, SIGUE, kon_poner_d(k, kon_ror16(k, KON_D(k), CUENTA)); ESPERA(CUENTA & 15)) \
    OP(0xBB, "RORW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESPERA(k->a & 15); ESCRIBE16(ea, kon_ror16(k, v, k->a))) \
    OP(0xBC, "ASRD", CNT, SIGUE, kon_poner_d(k, kon_asr16(k, KON_D(k), CUENTA)); ESPERA(CUENTA & 15)) \
    OP(0xBD, "ASRW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESPERA(k->a & 15); ESCRIBE16(ea, kon_asr16(k, v, k->a))) \
    OP(0xBE, "ASLD", CNT, SIGUE, kon_poner_d(k, kon_asl16(k, KON_D(k), CUENTA)); ESPERA(CUENTA & 15)) \
    OP(0xBF, "ASLW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESPERA(k->a & 15); ESCRIBE16(ea, kon_asl16(k, v, k->a))) \
    OP(0xC0, "ROLD", CNT, SIGUE, kon_poner_d(k, kon_rol16(k, KON_D(k), CUENTA)); ESPERA(CUENTA & 15)) \
    OP(0xC1, "ROLW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESPERA(k->a & 15); ESCRIBE16(ea, kon_rol16(k, v, k->a))) \
    OP(0xC2, "CLRD", INH, SIGUE, kon_poner_d(k, kon_clr16(k))) \
    OP(0xC3, "CLRW", IDX, SIGUE, ESCRIBE16(ea, kon_clr16(k))) \
    OP(0xC4, "NEGD", INH, SIGUE, kon_poner_d(k, kon_sub16(k, 0, KON_D(k)))) \
    OP(0xC5, "NEGW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESCRIBE16(ea, kon_sub16(k, 0, v))) \
    OP(0xC6, "INCD", INH, SIGUE, kon_poner_d(k, kon_inc16(k, KON_D(k)))) \
    OP(0xC7, "INCW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESCRIBE16(ea, kon_inc16(k, v))) \
    OP(0xC8, "DECD", INH, SIGUE, kon_poner_d(k, kon_dec16(k, KON_D(k)))) \
    OP(0xC9, "DECW", IDX, SIGUE, const uint16_t v = LEE16(ea); ESCRIBE16(ea, kon_dec16(k, v))) \
    OP(0xCA, "TSTD", INH, SIGUE, kon_ld16(k, KON_D(k))) \
    OP(0xCB, "TSTW", IDX, SIGUE, kon_ld16(k, LEE16(ea)); ESPERA(1)) \
    OP(0xCC, "ABSA", INH, SIGUE, k->a = kon_abs8(k, k->a)) \
    OP(0xCD, "ABSB", INH, SIGUE, k->b = kon_abs8(k, k->b)) \
    OP(0xCE, "ABSD", INH, SIGUE, kon_poner_d(k, kon_abs16(k, KON_D(k)))) \
    OP(0xCF, "BSET", INH, BLOQUE, kon_bset(g)) \
    OP(0xD0, "BSETW", INH, BLOQUE, kon_bsetw(g))
