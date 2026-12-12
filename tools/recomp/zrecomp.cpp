/*
 * Recompilador estático del Z80 de sonido a C.
 *
 * Análisis por descenso recursivo desde los vectores (reset 0000, IRQ 0038,
 * NMI 0066) y desde las entradas de cobertura "Z:PPPP". Cada tramo contiguo
 * de instrucciones se vuelve una función C con una etiqueta por instrucción
 * y un switch inicial, de modo que cualquier dirección de instrucción es un
 * punto de entrada válido. Tras cada instrucción se descuentan sus ciclos y
 * se comprueba ZSTOP: el código se detiene en los mismos límites que el
 * intérprete (z80.c), que sirve de referencia independiente en la validación.
 *
 * La semántica de cada operación está en src/cpu/z80_ops.h (compartida con
 * el intérprete); aquí solo se decodifica y se emiten llamadas con
 * operandos constantes.
 */
#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace {

std::vector<uint8_t> zrom; /* 0x0000-0x7FFF */

std::string f(const char *fmt, ...)
{
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    return buf;
}

uint8_t rb(uint32_t a) { return a < zrom.size() ? zrom[a] : 0xFF; }

/* Igual que z80_cyc_main en z80.c */
const uint8_t cyc_main[256] = {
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

enum Flow {
    ZF_NEXT,     /* sigue en la siguiente instrucción */
    ZF_JUMP,     /* salto estático incondicional */
    ZF_COND,     /* salto estático si tk */
    ZF_DYN,      /* destino dinámico ya puesto en z->pc (RET, JP (HL), RETI...) */
    ZF_RETCOND,  /* RET cc: destino dinámico si tk */
    ZF_SELF,     /* repite la misma instrucción si tk (LDIR, etc.) */
    ZF_HALT,     /* HALT: se repite hasta una interrupción */
    ZF_EXIT      /* sigue en la siguiente pero vuelve al despachador (EI) */
};

struct ZIns {
    uint16_t pc = 0;
    int len = 0;
    int rinc = 1;        /* incremento del registro R */
    int base = 0;        /* ciclos iniciales (el cuerpo puede sumar más) */
    bool uses_ma = false;
    std::string ma;      /* expresión de la dirección de memoria */
    int flow = ZF_NEXT;
    uint16_t target = 0;
    bool calls = false;  /* el destino es una llamada (la siguiente también es entrada) */
    std::string body;
};

const char *const R8[8] = { "z->b", "z->c", "z->d", "z->e", "z->h", "z->l", "?", "z->a" };

std::string getr(int r, int idx)
{
    if (r == 4 && idx) return idx == 1 ? "(uint8_t)(z->ix >> 8)" : "(uint8_t)(z->iy >> 8)";
    if (r == 5 && idx) return idx == 1 ? "(uint8_t)z->ix" : "(uint8_t)z->iy";
    if (r == 6) return "z80_rd(ma)";
    return R8[r];
}

std::string setr(int r, int idx, const std::string &v)
{
    if (r == 4 && idx) {
        const char *x = idx == 1 ? "z->ix" : "z->iy";
        return f("{ uint8_t v_ = (uint8_t)(%s); %s = (uint16_t)((%s & 0xFF) | v_ << 8); }", v.c_str(), x, x);
    }
    if (r == 5 && idx) {
        const char *x = idx == 1 ? "z->ix" : "z->iy";
        return f("{ uint8_t v_ = (uint8_t)(%s); %s = (uint16_t)((%s & 0xFF00) | v_); }", v.c_str(), x, x);
    }
    if (r == 6) return f("z80_wr(ma, (uint8_t)(%s));", v.c_str());
    return f("%s = (uint8_t)(%s);", R8[r], v.c_str());
}

std::string getrp(int p, int idx)
{
    switch (p) {
    case 0: return "Z_BC(z)";
    case 1: return "Z_DE(z)";
    case 2: return idx == 1 ? "z->ix" : idx == 2 ? "z->iy" : "Z_HL(z)";
    default: return "z->sp";
    }
}

std::string setrp(int p, int idx, const std::string &v)
{
    switch (p) {
    case 0: return f("{ uint16_t v_ = (uint16_t)(%s); z->b = (uint8_t)(v_ >> 8); z->c = (uint8_t)v_; }", v.c_str());
    case 1: return f("{ uint16_t v_ = (uint16_t)(%s); z->d = (uint8_t)(v_ >> 8); z->e = (uint8_t)v_; }", v.c_str());
    case 2:
        if (idx) return f("%s = (uint16_t)(%s);", idx == 1 ? "z->ix" : "z->iy", v.c_str());
        return f("{ uint16_t v_ = (uint16_t)(%s); z->h = (uint8_t)(v_ >> 8); z->l = (uint8_t)v_; }", v.c_str());
    default: return f("z->sp = (uint16_t)(%s);", v.c_str());
    }
}

std::string getrp2(int p, int idx) { return p == 3 ? "(uint16_t)(z->a << 8 | z->f)" : getrp(p, idx); }

std::string setrp2(int p, int idx, const std::string &v)
{
    if (p == 3)
        return f("{ uint16_t v_ = (uint16_t)(%s); z->a = (uint8_t)(v_ >> 8); z->f = (uint8_t)v_; }", v.c_str());
    return setrp(p, idx, v);
}

/* Decodifica una instrucción y genera su cuerpo (espejo de exec_one en z80.c). */
ZIns decode(uint16_t pc)
{
    ZIns in;
    in.pc = pc;
    uint32_t p0 = pc;
    int idx = 0, extra = 0, np = 0;
    uint8_t op;
    for (;;) {
        op = rb(p0++);
        if (op == 0xDD) { idx = 1; extra += 4; np++; continue; }
        if (op == 0xFD) { idx = 2; extra += 4; np++; continue; }
        break;
    }
    in.rinc = np + 1;
    std::string &B = in.body;
    const char *ixr = idx == 1 ? "z->ix" : "z->iy";

    /* ---------------- ED ---------------- */
    if (op == 0xED) {
        uint8_t o = rb(p0++);
        int x = o >> 6, y = (o >> 3) & 7, zz = o & 7, p = y >> 1, q = y & 1;
        int cy = 8;
        if (x == 1) {
            switch (zz) {
            case 0:
                B = y != 6 ? "{ uint8_t v = z_in_c(z); " + setr(y, 0, "v") + " }" : "(void)z_in_c(z);";
                cy = 12;
                break;
            case 1: B = f("z80_out(Z_BC(z), %s);", y != 6 ? getr(y, 0).c_str() : "0"); cy = 12; break;
            case 2:
                B = f("{ uint16_t v = %s(z, Z_HL(z), %s); z->h = (uint8_t)(v >> 8); z->l = (uint8_t)v; }",
                      q ? "z_adc16" : "z_sbc16", getrp(p, 0).c_str());
                cy = 15;
                break;
            case 3: {
                uint16_t nn = (uint16_t)(rb(p0) | rb(p0 + 1) << 8);
                p0 += 2;
                B = q ? setrp(p, 0, f("z_rd16(0x%04X)", nn)) : f("z_wr16(0x%04X, %s);", nn, getrp(p, 0).c_str());
                cy = 20;
                break;
            }
            case 4: B = "z_neg(z);"; cy = 8; break;
            case 5: B = "z->pc = z_pop(z); z->iff1 = z->iff2;"; cy = 14; in.flow = ZF_DYN; break;
            case 6: B = f("z->im = %d;", (y & 3) == 0 ? 0 : (y & 3) == 2 ? 1 : (y & 3) == 3 ? 2 : 0); cy = 8; break;
            default:
                switch (y) {
                case 0: B = "z->i = z->a;"; cy = 9; break;
                case 1: B = "z->r = z->a;"; cy = 9; break;
                case 2: B = "z_ld_a_ir(z, z->i);"; cy = 9; break;
                case 3: B = "z_ld_a_ir(z, z->r);"; cy = 9; break;
                case 4: B = "z_rrd(z);"; cy = 18; break;
                case 5: B = "z_rld(z);"; cy = 18; break;
                default: cy = 8; break;
                }
            }
        } else if (x == 2 && y >= 4 && zz <= 3) {
            int inc = (y & 1) ? -1 : 1;
            if (y >= 6) {
                B = f("tk = z_block(z, %d, %d); if (tk) cy += 5;", zz, inc);
                in.flow = ZF_SELF;
            } else {
                B = f("(void)z_block(z, %d, %d);", zz, inc);
            }
            cy = 16;
        }
        in.base = extra + cy;
        in.len = (int)(p0 - pc);
        return in;
    }

    /* ---------------- CB ---------------- */
    if (op == 0xCB) {
        int8_t d = 0;
        if (idx)
            d = (int8_t)rb(p0++);
        uint8_t o = rb(p0++);
        int x = o >> 6, y = (o >> 3) & 7, r = o & 7;
        in.uses_ma = true;
        in.ma = idx ? f("(uint16_t)(%s + %d)", ixr, d) : "Z_HL(z)";
        std::string v = idx ? "z80_rd(ma)" : getr(r, 0);
        if (idx)
            in.base = (x == 1) ? 20 : 23;
        else
            in.base = (r == 6) ? ((x == 1) ? 12 : 15) : 8;
        if (x == 1) {
            B = f("z_bit(z, %d, %s);", y, v.c_str());
        } else {
            std::string nv = x == 0 ? f("z_rot(z, %d, v)", y)
                           : x == 2 ? f("v & 0x%02X", (uint8_t)~(1 << y))
                                    : f("v | 0x%02X", 1 << y);
            B = f("{ uint8_t v = %s; v = (uint8_t)(%s); ", v.c_str(), nv.c_str());
            if (idx) {
                B += "z80_wr(ma, v); ";
                if (r != 6)
                    B += setr(r, 0, "v");
            } else {
                B += setr(r, 0, "v");
            }
            B += " }";
        }
        in.len = (int)(p0 - pc);
        return in;
    }

    /* ---------------- sin prefijo (o DD/FD) ---------------- */
    int x = op >> 6, y = (op >> 3) & 7, zz = op & 7, p = y >> 1, q = y & 1;
    in.base = cyc_main[op] + extra;
    bool uses_m = (x == 1 && (y == 6 || zz == 6) && op != 0x76) || (x == 2 && zz == 6) ||
                  (x == 0 && (zz == 4 || zz == 5 || zz == 6) && y == 6);
    in.uses_ma = true;
    in.ma = "Z_HL(z)";
    if (idx && uses_m) {
        int8_t d = (int8_t)rb(p0++);
        in.ma = f("(uint16_t)(%s + %d)", ixr, d);
        in.base += 8;
    }
    auto imm8 = [&]() { return rb(p0++); };
    auto imm16 = [&]() { uint16_t v = (uint16_t)(rb(p0) | rb(p0 + 1) << 8); p0 += 2; return v; };
    auto rel = [&]() { int8_t d = (int8_t)rb(p0++); return d; };

    switch (x) {
    case 0:
        switch (zz) {
        case 0:
            switch (y) {
            case 0: break;
            case 1: B = "z_ex_af(z);"; break;
            case 2: { int8_t d = rel(); B = "z->b--; tk = z->b != 0; if (tk) cy += 5;";
                in.flow = ZF_COND; in.target = (uint16_t)(p0 + d); break; }
            case 3: { int8_t d = rel(); in.flow = ZF_JUMP; in.target = (uint16_t)(p0 + d); break; }
            default: { int8_t d = rel(); B = f("tk = z_cond(z, %d); if (tk) cy += 5;", y - 4);
                in.flow = ZF_COND; in.target = (uint16_t)(p0 + d); break; }
            }
            break;
        case 1:
            if (!q) B = setrp(p, idx, f("0x%04X", imm16()));
            else B = setrp(2, idx, f("z_add16(z, %s, %s)", getrp(2, idx).c_str(), getrp(p, idx).c_str()));
            break;
        case 2:
            switch (y) {
            case 0: B = "z80_wr(Z_BC(z), z->a);"; break;
            case 1: B = "z->a = z80_rd(Z_BC(z));"; break;
            case 2: B = "z80_wr(Z_DE(z), z->a);"; break;
            case 3: B = "z->a = z80_rd(Z_DE(z));"; break;
            case 4: B = f("z_wr16(0x%04X, %s);", imm16(), getrp(2, idx).c_str()); break;
            case 5: B = setrp(2, idx, f("z_rd16(0x%04X)", imm16())); break;
            case 6: B = f("z80_wr(0x%04X, z->a);", imm16()); break;
            default: B = f("z->a = z80_rd(0x%04X);", imm16()); break;
            }
            break;
        case 3:
            B = setrp(p, idx, f("%s %s 1", getrp(p, idx).c_str(), q ? "-" : "+"));
            break;
        case 4: B = setr(y, idx, f("z_inc8(z, %s)", getr(y, idx).c_str())); break;
        case 5: B = setr(y, idx, f("z_dec8(z, %s)", getr(y, idx).c_str())); break;
        case 6: B = setr(y, idx, f("0x%02X", imm8())); break;
        default: B = f("z_misc0(z, %d);", y); break;
        }
        break;
    case 1:
        if (op == 0x76) {
            B = "z->halted = 1;";
            in.flow = ZF_HALT;
        } else {
            int ri = (y == 6 || zz == 6) ? 0 : idx;
            B = setr(y, ri, getr(zz, ri));
        }
        break;
    case 2:
        B = f("z_alu(z, %d, %s);", y, getr(zz, idx).c_str());
        break;
    default:
        switch (zz) {
        case 0:
            B = f("tk = z_cond(z, %d); if (tk) { z->pc = z_pop(z); cy += 6; }", y);
            in.flow = ZF_RETCOND;
            break;
        case 1:
            if (!q) {
                B = setrp2(p, idx, "z_pop(z)");
            } else {
                switch (p) {
                case 0: B = "z->pc = z_pop(z);"; in.flow = ZF_DYN; break;
                case 1: B = "z_exx(z);"; break;
                case 2: B = f("z->pc = %s;", getrp(2, idx).c_str()); in.flow = ZF_DYN; break;
                default: B = f("z->sp = %s;", getrp(2, idx).c_str()); break;
                }
            }
            break;
        case 2: {
            uint16_t nn = imm16();
            B = f("tk = z_cond(z, %d);", y);
            in.flow = ZF_COND;
            in.target = nn;
            break;
        }
        case 3:
            switch (y) {
            case 0: in.flow = ZF_JUMP; in.target = imm16(); break;
            case 2: B = f("z80_out((uint16_t)(z->a << 8 | 0x%02X), z->a);", imm8()); break;
            case 3: B = f("z->a = z80_in((uint16_t)(z->a << 8 | 0x%02X));", imm8()); break;
            case 4: B = "{ uint16_t t = z_rd16(z->sp); z_wr16(z->sp, " + getrp(2, idx) + "); " + setrp(2, idx, "t") + " }"; break;
            case 5: B = "z_ex_de_hl(z);"; break;
            case 6: B = "z->iff1 = z->iff2 = 0;"; break;
            case 7: B = "z->iff1 = z->iff2 = 1; z->ei_delay = 1;"; in.flow = ZF_EXIT; break;
            default: break;
            }
            break;
        case 4: {
            uint16_t nn = imm16();
            in.len = (int)(p0 - pc);
            B = f("tk = z_cond(z, %d); if (tk) { z_push(z, 0x%04X); cy += 7; }", y, (uint16_t)(pc + in.len));
            in.flow = ZF_COND;
            in.calls = true;
            in.target = nn;
            break;
        }
        case 5:
            if (!q) {
                B = f("z_push(z, %s);", getrp2(p, idx).c_str());
            } else if (p == 0) {
                uint16_t nn = imm16();
                in.len = (int)(p0 - pc);
                B = f("z_push(z, 0x%04X);", (uint16_t)(pc + in.len));
                in.flow = ZF_JUMP;
                in.calls = true;
                in.target = nn;
            }
            break;
        case 6: B = f("z_alu(z, %d, 0x%02X);", y, imm8()); break;
        default:
            in.len = (int)(p0 - pc);
            B = f("z_push(z, 0x%04X);", (uint16_t)(pc + in.len));
            in.flow = ZF_JUMP;
            in.calls = true;
            in.target = (uint16_t)(y * 8);
            break;
        }
        break;
    }
    in.len = (int)(p0 - pc);
    return in;
}

bool read_file(const std::string &path, std::vector<uint8_t> &out)
{
    FILE *fp = fopen(path.c_str(), "rb");
    if (!fp)
        return false;
    fseek(fp, 0, SEEK_END);
    long n = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    out.resize((size_t)(n > 0 ? n : 0));
    size_t got = n > 0 ? fread(out.data(), 1, (size_t)n, fp) : 0;
    fclose(fp);
    return got == (size_t)n;
}

bool write_if_changed(const std::string &path, const std::string &text)
{
    std::vector<uint8_t> old;
    if (read_file(path, old) && old.size() == text.size() && !memcmp(old.data(), text.data(), text.size()))
        return true;
    FILE *fp = fopen(path.c_str(), "wb");
    if (!fp)
        return false;
    fwrite(text.data(), 1, text.size(), fp);
    fclose(fp);
    return true;
}

} /* namespace */

/* Punto de entrada desde recomp.cpp */
/* 'audio' es la imagen de 128 KB del programa del Z80; 'leader' da nombre a zgen_<leader>.c y a sus tablas. */
int z80_recompile(const std::vector<uint8_t> &audio, const std::string &outdir, const std::string &leader,
                  const std::vector<std::string> &covs)
{
    if (audio.size() < 0x8000) {
        fprintf(stderr, "error: el programa del Z80 mide menos de 32 KB\n");
        return 1;
    }
    zrom.assign(audio.begin(), audio.begin() + 0x8000);

    std::set<uint16_t> entries = { 0x0000, 0x0038, 0x0066 };
    int ncov = 0;
    for (const std::string &cv : covs) {
        FILE *fp = fopen(cv.c_str(), "r");
        if (!fp)
            continue;
        char line[256];
        while (fgets(line, sizeof line, fp)) {
            unsigned pc;
            if (line[0] == 'Z' && line[1] == ':' && sscanf(line + 2, "%x", &pc) == 1 && pc < 0x8000) {
                entries.insert((uint16_t)pc);
                ncov++;
            }
        }
        fclose(fp);
    }

    /* Comienzos de guion del motor de sonido: "LD HL,<propia dirección-3>;
     * CALL ..." (el guion se pasa a sí mismo sus datos). Solo los alcanzan
     * punteros en los datos de cada canción. */
    int nscripts = 0;
    for (uint32_t p = 3; p + 6 <= 0x8000; p++) {
        if (rb(p) == 0x21 && (uint16_t)(rb(p + 1) | rb(p + 2) << 8) == p - 3 && rb(p + 3) == 0xCD) {
            entries.insert((uint16_t)p);
            nscripts++;
        }
    }

    /* Descenso recursivo */
    std::map<uint16_t, ZIns> code;
    std::deque<uint16_t> work(entries.begin(), entries.end());
    std::vector<std::string> notes;
    /* ¿La rutina en 'a' empieza guardando HL en (IX+d)/(IX+d+1)? Es la forma
     * en que los guiones guardan su continuación, que luego se salta con
     * JP (HL). */
    auto stores_hl = [](uint16_t a) {
        return rb(a) == 0xDD && rb(a + 1) == 0x75 && rb(a + 3) == 0xDD && rb(a + 4) == 0x74 &&
               rb(a + 5) == (uint8_t)(rb(a + 2) + 1);
    };
    int nconts = 0;
    auto check_cont = [&](uint16_t pc) {
        /* LD HL,nn seguido de JP/CALL a una rutina que lo guarda, o de los
         * mismos dos LD (IX+d),L / LD (IX+d+1),H en línea */
        if (rb(pc) != 0x21)
            return;
        uint16_t nn = (uint16_t)(rb(pc + 1) | rb(pc + 2) << 8);
        uint16_t nx = (uint16_t)(pc + 3);
        bool cont = false;
        if (rb(nx) == 0xC3 || rb(nx) == 0xCD)
            cont = stores_hl((uint16_t)(rb(nx + 1) | rb(nx + 2) << 8));
        else
            cont = stores_hl(nx);
        if (cont && nn < 0x8000 && !code.count(nn)) {
            work.push_back(nn);
            nconts++;
        }
    };
    /* Tablas de punteros en los datos (p. ej. la lista de guiones de efectos
     * en 1016): series de 8 o más palabras que apuntan a la ROM, fuera del
     * código ya decodificado, y de las que al menos 2 ya apuntan a código
     * conocido. Se añaden todas como entradas especulativas: una entrada de
     * más solo ocupa espacio, nunca cambia el comportamiento. */
    int ntabent = 0;
    std::set<uint32_t> tables_done;
    auto scan_tables = [&]() {
        std::vector<bool> inside(0x8000, false);
        for (auto &kv : code)
            for (int i = 0; i < kv.second.len && kv.first + i < 0x8000; i++)
                inside[kv.first + i] = true;
        for (uint32_t s = 0x100; s + 16 <= 0x8000;) {
            uint32_t e = s;
            int known = 0;
            while (e + 2 <= 0x8000 && !inside[e] && !inside[e + 1]) {
                uint16_t w = (uint16_t)(rb(e) | rb(e + 1) << 8);
                if (w < 0x0100 || w >= 0x8000)
                    break;
                if (code.count(w))
                    known++;
                e += 2;
            }
            int n = (int)((e - s) / 2);
            if (n >= 8 && known >= 2 && tables_done.insert(s).second) {
                for (uint32_t p = s; p < e; p += 2) {
                    uint16_t w = (uint16_t)(rb(p) | rb(p + 1) << 8);
                    if (!code.count(w)) {
                        work.push_back(w);
                        ntabent++;
                    }
                }
            }
            s = n > 0 ? e : s + 1;
        }
    };
    for (int pass = 0; pass < 8; pass++) {
    if (pass > 0) {
        scan_tables();
        if (work.empty())
            break;
    }
    while (!work.empty()) {
        uint16_t pc = work.front();
        work.pop_front();
        if (pc >= 0x8000 || code.count(pc))
            continue;
        ZIns in = decode(pc);
        code[pc] = in;
        check_cont(pc);
        uint16_t next = (uint16_t)(pc + in.len);
        bool falls = in.flow != ZF_JUMP && in.flow != ZF_DYN;
        if (in.flow == ZF_JUMP && in.calls)
            falls = true; /* CALL/RST: la dirección de retorno también es código */
        if (falls) {
            if (next < 0x8000) work.push_back(next);
            else notes.push_back(f("%04X: el flujo sigue en %04X (fuera de la ROM fija)", pc, next));
        }
        if (in.flow == ZF_JUMP || in.flow == ZF_COND) {
            if (in.target < 0x8000) work.push_back(in.target);
            else notes.push_back(f("%04X: salto a %04X (fuera de la ROM fija)", pc, in.target));
        }
        if (in.flow == ZF_DYN || in.flow == ZF_RETCOND) {
            uint8_t o = rb(pc + (in.rinc - 1));
            if (o == 0xE9)
                notes.push_back(f("%04X: JP (HL/IX/IY) dinamico", pc));
        }
    }
    }

    /* Agrupar en tramos contiguos de hasta 256 instrucciones */
    std::vector<std::vector<uint16_t>> funcs;
    uint32_t expect = 0x10000;
    for (auto &kv : code) {
        if (funcs.empty() || kv.first != expect || funcs.back().size() >= 256)
            funcs.emplace_back();
        funcs.back().push_back(kv.first);
        expect = (uint32_t)kv.first + (uint32_t)kv.second.len;
    }

    std::string out;
    out += "/* Generado por simpsons-recomp a partir de la ROM del Z80. NO EDITAR. */\n";
    out += "#include \"zgen.h\"\n\n";
    std::string table = f("const ZEntry z_block_table_%s[] = {\n", leader.c_str());
    int nins = 0;
    for (auto &fn : funcs) {
        std::set<uint16_t> here(fn.begin(), fn.end());
        std::string name = f("zf_%04X", fn.front());
        out += f("static void %s(Z80 *z)\n{\n    switch (z->pc) {\n", name.c_str());
        for (uint16_t pc : fn)
            out += f("    case 0x%04X: goto L_%04X;\n", pc, pc);
        out += "    default: return;\n    }\n";
        for (size_t i = 0; i < fn.size(); i++) {
            const ZIns &in = code[fn[i]];
            uint16_t next = (uint16_t)(in.pc + in.len);
            bool next_is_following = i + 1 < fn.size() && fn[i + 1] == next;
            auto go = [&](uint16_t t) {
                if (here.count(t))
                    return f("z->pc = 0x%04X; if (ZSTOP(z)) return; goto L_%04X;", t, t);
                return f("z->pc = 0x%04X; return;", t);
            };
            auto go_next = [&]() {
                if (next_is_following)
                    return f("z->pc = 0x%04X; if (ZSTOP(z)) return;", next);
                return go(next);
            };
            out += f("L_%04X: {\n", in.pc);
            out += f("    int cy = %d, tk = 0; (void)tk;\n", in.base);
            if (in.uses_ma && in.body.find("ma") != std::string::npos)
                out += f("    uint16_t ma = %s; (void)ma;\n", in.ma.c_str());
            out += f("    z_inc_r(z, %d);\n", in.rinc);
            if (!in.body.empty())
                out += "    " + in.body + "\n";
            out += "    ZCY(z, cy);\n";
            switch (in.flow) {
            case ZF_NEXT: out += "    " + go_next() + "\n"; break;
            case ZF_JUMP: out += "    " + go(in.target) + "\n"; break;
            case ZF_COND: out += "    if (tk) { " + go(in.target) + " }\n    " + go_next() + "\n"; break;
            case ZF_DYN: out += "    return;\n"; break;
            case ZF_RETCOND: out += "    if (tk) return;\n    " + go_next() + "\n"; break;
            case ZF_SELF: out += "    if (tk) { " + go(in.pc) + " }\n    " + go_next() + "\n"; break;
            case ZF_HALT: out += "    " + go(in.pc) + "\n"; break;
            default: out += f("    z->pc = 0x%04X; return;\n", next); break;
            }
            out += "}\n";
            table += f("    { 0x%04X, %s },\n", in.pc, name.c_str());
            nins++;
        }
        out += "}\n\n";
    }
    table += "};\n";
    out += table;
    out += f("const int z_block_count_%s = %d;\n", leader.c_str(), nins);

    std::string report = f("Z80: %d instrucciones en %zu funciones (%d entradas de cobertura)\n", nins, funcs.size(), ncov);
    for (auto &n : notes)
        report += "  " + n + "\n";
    if (!write_if_changed(outdir + "/zgen_" + leader + ".c", out) ||
        !write_if_changed(outdir + "/zgen_" + leader + "_report.txt", report)) {
        fprintf(stderr, "error: no se pudo escribir en %s\n", outdir.c_str());
        return 1;
    }
    printf("Z80: recompiladas %d instrucciones en %zu funciones (%d guiones, %d continuaciones, %d de tablas de datos), %zu avisos\n", nins,
           funcs.size(), nscripts, nconts, ntabent, notes.size());
    return 0;
}
