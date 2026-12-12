/*
 * Zilog Z80 — intérprete de referencia (documentado + banderas X/Y comunes).
 * Decodificación por campos x/y/z/p/q del opcode. La semántica de cada
 * operación está en z80_ops.h, compartida con el código recompilado; este
 * archivo solo decodifica. El despachador (z80_run) está en zruntime.c.
 */
#include "z80_ops.h"
#include "../machine/memlog.h"

const uint8_t z80_cyc_main[256] = {
    4, 10, 7, 6, 4, 4, 7, 4, 4, 11, 7, 6, 4, 4, 7, 4,
    8, 10, 7, 6, 4, 4, 7, 4, 12, 11, 7, 6, 4, 4, 7, 4,
    7, 10, 16, 6, 4, 4, 7, 4, 7, 11, 16, 6, 4, 4, 7, 4,
    7, 10, 13, 6, 11, 11, 10, 4, 7, 11, 13, 6, 4, 4, 7, 4,
    4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,
    4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,
    4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,
    7, 7, 7, 7, 7, 7, 4, 7, 4, 4, 4, 4, 4, 4, 7, 4,
    4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,
    4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,
    4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,
    4, 4, 4, 4, 4, 4, 7, 4, 4, 4, 4, 4, 4, 4, 7, 4,
    5, 10, 10, 10, 10, 11, 7, 11, 5, 10, 10, 0, 10, 17, 7, 11,
    5, 10, 10, 11, 10, 11, 7, 11, 5, 4, 10, 11, 10, 0, 7, 11,
    5, 10, 10, 19, 10, 11, 7, 11, 5, 4, 10, 4, 10, 0, 7, 11,
    5, 10, 10, 4, 10, 11, 7, 11, 5, 6, 10, 4, 10, 0, 7, 11,
};

/* Las lecturas de opcodes y operandos no entran al registro de validación:
 * el código recompilado los tiene como constantes. */
static inline uint8_t fetch(Z80 *z)
{
    int mode = g_memlog.mode;
    g_memlog.mode = MEMLOG_OFF;
    uint8_t v = z80_rd(z->pc++);
    g_memlog.mode = mode;
    return v;
}
static inline uint16_t fetch16(Z80 *z)
{
    uint16_t lo = fetch(z);
    return (uint16_t)(lo | fetch(z) << 8);
}

/* Acceso a registros de 8 bits. idx: 0 = HL, 1 = IX, 2 = IY.
 * Para r==6 se usa la dirección 'ma' ya calculada. */
static inline uint8_t getr(Z80 *z, int r, int idx, uint16_t ma)
{
    switch (r) {
    case 0: return z->b;
    case 1: return z->c;
    case 2: return z->d;
    case 3: return z->e;
    case 4: return idx == 1 ? (uint8_t)(z->ix >> 8) : idx == 2 ? (uint8_t)(z->iy >> 8) : z->h;
    case 5: return idx == 1 ? (uint8_t)z->ix : idx == 2 ? (uint8_t)z->iy : z->l;
    case 6: return z80_rd(ma);
    default: return z->a;
    }
}
static inline void setr(Z80 *z, int r, int idx, uint16_t ma, uint8_t v)
{
    switch (r) {
    case 0: z->b = v; break;
    case 1: z->c = v; break;
    case 2: z->d = v; break;
    case 3: z->e = v; break;
    case 4:
        if (idx == 1) z->ix = (uint16_t)((z->ix & 0xFF) | v << 8);
        else if (idx == 2) z->iy = (uint16_t)((z->iy & 0xFF) | v << 8);
        else z->h = v;
        break;
    case 5:
        if (idx == 1) z->ix = (uint16_t)((z->ix & 0xFF00) | v);
        else if (idx == 2) z->iy = (uint16_t)((z->iy & 0xFF00) | v);
        else z->l = v;
        break;
    case 6: z80_wr(ma, v); break;
    default: z->a = v; break;
    }
}

static inline uint16_t getrp(Z80 *z, int p, int idx)
{
    switch (p) {
    case 0: return Z_BC(z);
    case 1: return Z_DE(z);
    case 2: return idx == 1 ? z->ix : idx == 2 ? z->iy : Z_HL(z);
    default: return z->sp;
    }
}
static inline void setrp(Z80 *z, int p, int idx, uint16_t v)
{
    switch (p) {
    case 0: z->b = (uint8_t)(v >> 8); z->c = (uint8_t)v; break;
    case 1: z->d = (uint8_t)(v >> 8); z->e = (uint8_t)v; break;
    case 2:
        if (idx == 1) z->ix = v;
        else if (idx == 2) z->iy = v;
        else { z->h = (uint8_t)(v >> 8); z->l = (uint8_t)v; }
        break;
    default: z->sp = v; break;
    }
}
static inline uint16_t getrp2(Z80 *z, int p, int idx)
{
    if (p == 3)
        return (uint16_t)(z->a << 8 | z->f);
    return getrp(z, p, idx);
}
static inline void setrp2(Z80 *z, int p, int idx, uint16_t v)
{
    if (p == 3) {
        z->a = (uint8_t)(v >> 8);
        z->f = (uint8_t)v;
    } else
        setrp(z, p, idx, v);
}

static int exec_cb(Z80 *z, int idx, uint16_t ma)
{
    uint8_t op = fetch(z); /* con índice, el desplazamiento ya se leyó */
    if (!idx)
        ma = Z_HL(z);
    int x = op >> 6, y = (op >> 3) & 7, r = op & 7;
    uint8_t v = idx ? z80_rd(ma) : getr(z, r, 0, ma);
    int cyc;
    if (idx)
        cyc = (x == 1) ? 20 : 23;
    else
        cyc = (r == 6) ? ((x == 1) ? 12 : 15) : 8;
    if (x == 1) {
        z_bit(z, y, v);
        return cyc;
    }
    if (x == 0)
        v = z_rot(z, y, v);
    else if (x == 2)
        v &= (uint8_t)~(1 << y);
    else
        v |= (uint8_t)(1 << y);
    if (idx) {
        z80_wr(ma, v);
        if (r != 6)
            setr(z, r, 0, ma, v);
    } else {
        setr(z, r, 0, ma, v);
    }
    return cyc;
}

static int exec_ed(Z80 *z)
{
    uint8_t op = fetch(z);
    int x = op >> 6, y = (op >> 3) & 7, zz = op & 7, p = y >> 1, q = y & 1;
    if (x == 1) {
        switch (zz) {
        case 0: { uint8_t v = z_in_c(z); if (y != 6) setr(z, y, 0, 0, v); return 12; }
        case 1: z80_out(Z_BC(z), y != 6 ? getr(z, y, 0, 0) : 0); return 12;
        case 2: {
            uint16_t v = q ? z_adc16(z, Z_HL(z), getrp(z, p, 0)) : z_sbc16(z, Z_HL(z), getrp(z, p, 0));
            z->h = (uint8_t)(v >> 8);
            z->l = (uint8_t)v;
            return 15;
        }
        case 3: {
            uint16_t a = fetch16(z);
            if (q) setrp(z, p, 0, z_rd16(a));
            else z_wr16(a, getrp(z, p, 0));
            return 20;
        }
        case 4: z_neg(z); return 8;
        case 5: z->pc = z_pop(z); z->iff1 = z->iff2; return 14;
        case 6: z->im = (uint8_t)((y & 3) == 0 ? 0 : (y & 3) == 2 ? 1 : (y & 3) == 3 ? 2 : 0); return 8;
        default:
            switch (y) {
            case 0: z->i = z->a; return 9;
            case 1: z->r = z->a; return 9;
            case 2: z_ld_a_ir(z, z->i); return 9;
            case 3: z_ld_a_ir(z, z->r); return 9;
            case 4: z_rrd(z); return 18;
            case 5: z_rld(z); return 18;
            default: return 8;
            }
        }
    }
    if (x == 2 && y >= 4 && zz <= 3) {
        int inc = (y & 1) ? -1 : 1;
        int rep = y >= 6;
        if (z_block(z, zz, inc) && rep) {
            z->pc -= 2;
            return 21;
        }
        return 16;
    }
    return 8; /* NOP de ED */
}

static int exec_one(Z80 *z)
{
    int idx = 0;
    int extra = 0;
    uint8_t op;
    for (;;) {
        op = fetch(z);
        z_inc_r(z, 1);
        if (op == 0xDD) { idx = 1; extra += 4; continue; }
        if (op == 0xFD) { idx = 2; extra += 4; continue; }
        break;
    }
    if (op == 0xED)
        return extra + exec_ed(z);
    if (op == 0xCB) {
        if (idx) {
            int8_t d = (int8_t)fetch(z);
            uint16_t ma = (uint16_t)((idx == 1 ? z->ix : z->iy) + d);
            return exec_cb(z, idx, ma);
        }
        return exec_cb(z, 0, 0);
    }

    int x = op >> 6, y = (op >> 3) & 7, zz = op & 7, p = y >> 1, q = y & 1;
    int cyc = z80_cyc_main[op] + extra;
    uint16_t ma = Z_HL(z);
    /* (IX+d)/(IY+d) para las instrucciones que usan (HL) */
    int uses_m = (x == 1 && (y == 6 || zz == 6) && op != 0x76) || (x == 2 && zz == 6) ||
                 (x == 0 && (zz == 4 || zz == 5 || zz == 6) && y == 6);
    if (idx && uses_m) {
        int8_t d = (int8_t)fetch(z);
        ma = (uint16_t)((idx == 1 ? z->ix : z->iy) + d);
        cyc += 8;
    }

    switch (x) {
    case 0:
        switch (zz) {
        case 0:
            switch (y) {
            case 0: break;
            case 1: z_ex_af(z); break;
            case 2: { int8_t d = (int8_t)fetch(z); z->b--; if (z->b) { z->pc = (uint16_t)(z->pc + d); cyc += 5; } break; }
            case 3: { int8_t d = (int8_t)fetch(z); z->pc = (uint16_t)(z->pc + d); break; }
            default: { int8_t d = (int8_t)fetch(z); if (z_cond(z, y - 4)) { z->pc = (uint16_t)(z->pc + d); cyc += 5; } break; }
            }
            break;
        case 1:
            if (!q) setrp(z, p, idx, fetch16(z));
            else setrp(z, 2, idx, z_add16(z, getrp(z, 2, idx), getrp(z, p, idx)));
            break;
        case 2:
            switch (y) {
            case 0: z80_wr(Z_BC(z), z->a); break;
            case 1: z->a = z80_rd(Z_BC(z)); break;
            case 2: z80_wr(Z_DE(z), z->a); break;
            case 3: z->a = z80_rd(Z_DE(z)); break;
            case 4: z_wr16(fetch16(z), getrp(z, 2, idx)); break;
            case 5: setrp(z, 2, idx, z_rd16(fetch16(z))); break;
            case 6: z80_wr(fetch16(z), z->a); break;
            default: z->a = z80_rd(fetch16(z)); break;
            }
            break;
        case 3:
            setrp(z, p, idx, (uint16_t)(getrp(z, p, idx) + (q ? -1 : 1)));
            break;
        case 4:
            setr(z, y, idx, ma, z_inc8(z, getr(z, y, idx, ma)));
            break;
        case 5:
            setr(z, y, idx, ma, z_dec8(z, getr(z, y, idx, ma)));
            break;
        case 6: {
            uint8_t n = fetch(z);
            setr(z, y, idx, ma, n);
            break;
        }
        default:
            z_misc0(z, y);
            break;
        }
        break;
    case 1:
        if (op == 0x76) {
            z->halted = 1;
            z->pc--;
        } else {
            /* con prefijo, LD H,(IX+d) usa H/L reales; LD IXH,B usa IXH */
            int ri = (y == 6 || zz == 6) ? 0 : idx;
            uint8_t v = getr(z, zz, ri, ma);
            setr(z, y, ri, ma, v);
        }
        break;
    case 2:
        z_alu(z, y, getr(z, zz, idx, ma));
        break;
    default:
        switch (zz) {
        case 0: if (z_cond(z, y)) { z->pc = z_pop(z); cyc += 6; } break;
        case 1:
            if (!q) setrp2(z, p, idx, z_pop(z));
            else switch (p) {
                case 0: z->pc = z_pop(z); break;
                case 1: z_exx(z); break;
                case 2: z->pc = getrp(z, 2, idx); break;
                default: z->sp = getrp(z, 2, idx); break;
                }
            break;
        case 2: { uint16_t a = fetch16(z); if (z_cond(z, y)) z->pc = a; break; }
        case 3:
            switch (y) {
            case 0: z->pc = fetch16(z); break;
            case 2: z80_out((uint16_t)(z->a << 8 | fetch(z)), z->a); break;
            case 3: z->a = z80_in((uint16_t)(z->a << 8 | fetch(z))); break;
            case 4: { uint16_t t = z_rd16(z->sp); z_wr16(z->sp, getrp(z, 2, idx)); setrp(z, 2, idx, t); break; }
            case 5: z_ex_de_hl(z); break;
            case 6: z->iff1 = z->iff2 = 0; break;
            case 7: z->iff1 = z->iff2 = 1; z->ei_delay = 1; break;
            default: break;
            }
            break;
        case 4: { uint16_t a = fetch16(z); if (z_cond(z, y)) { z_push(z, z->pc); z->pc = a; cyc += 7; } break; }
        case 5:
            if (!q) z_push(z, getrp2(z, p, idx));
            else if (p == 0) { uint16_t a = fetch16(z); z_push(z, z->pc); z->pc = a; }
            break;
        case 6: z_alu(z, y, fetch(z)); break;
        default: z_push(z, z->pc); z->pc = (uint16_t)(y * 8); break;
        }
        break;
    }
    return cyc;
}

int z80_exec(Z80 *z)
{
    z->ei_delay = 0;
    int c = exec_one(z);
    z->cycles -= c;
    z->total_cycles += (uint64_t)c;
    z->insns++;
    return c;
}
