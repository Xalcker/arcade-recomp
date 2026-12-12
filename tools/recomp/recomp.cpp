/*
 * simpsons-recomp — recompilador estático del Konami 053248 a C.
 *
 * Uso:
 *   simpsons-recomp --gen-interp <salida.c>
 *       Genera el intérprete de referencia a partir de las mismas plantillas
 *       de semántica que usa el recompilador (no depende de la ROM).
 *
 *   simpsons-recomp --rom-dir <dir> --out <dir> [--cov <archivo>]...
 *       Analiza el programa de la CPU principal desde los vectores (y desde
 *       los puntos de entrada descubiertos en tiempo de ejecución que traiga
 *       el archivo de cobertura) y genera un archivo C por banco.
 *
 * Direcciones de código:
 *   0x8000-0xFFFF  fija (región 0x78000-0x7FFFF)          -> banco 0xFF
 *   0x6000-0x7FFF  ventana con banco n (región n*0x2000)  -> banco n (0..63)
 */
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>
#include <set>
#include <map>
#include <deque>
#include <algorithm>

extern "C" {
#include "konami_isa.h"
}

static const int FIXED = 0xFF;

static std::vector<uint8_t> g_rom; /* 0x80000 bytes */

/* ------------------------------------------------------------------ */
/* Utilidades                                                           */
/* ------------------------------------------------------------------ */

static bool read_file(const std::string &path, std::vector<uint8_t> &out)
{
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    out.resize((size_t)n);
    size_t rd = fread(out.data(), 1, (size_t)n, f);
    fclose(f);
    return rd == (size_t)n;
}

static bool write_text(const std::string &path, const std::string &text)
{
    /* Solo reescribe si cambió, para no forzar recompilaciones. */
    std::vector<uint8_t> old;
    if (read_file(path, old) && old.size() == text.size() &&
        memcmp(old.data(), text.data(), text.size()) == 0)
        return true;
    FILE *f = fopen(path.c_str(), "wb");
    if (!f) {
        fprintf(stderr, "error: no se puede escribir %s\n", path.c_str());
        return false;
    }
    fwrite(text.data(), 1, text.size(), f);
    fclose(f);
    return true;
}

static std::string fmt(const char *f, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, f);
    vsnprintf(buf, sizeof buf, f, ap);
    va_end(ap);
    return buf;
}

static std::string replace_all(std::string s, const std::string &from, const std::string &to)
{
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}

/* Byte de código visto por la CPU en 'pc' con el banco 'bank' mapeado. */
static uint8_t code_byte(int bank, uint16_t pc)
{
    if (pc >= 0x8000)
        return g_rom[0x78000 + (pc - 0x8000)];
    if (pc >= 0x6000 && bank != FIXED)
        return g_rom[(size_t)bank * 0x2000 + (pc - 0x6000)];
    return 0xFF; /* RAM / E/S: no se puede analizar */
}

static int region_of(uint16_t pc)
{
    if (pc >= 0x8000)
        return 2;
    if (pc >= 0x6000)
        return 1;
    return 0;
}

static void decode_at(int bank, uint16_t pc, KInsn *in)
{
    uint8_t b[6];
    for (int i = 0; i < 6; i++)
        b[i] = code_byte(bank, (uint16_t)(pc + i));
    k_decode(b, pc, in);
}

/* ------------------------------------------------------------------ */
/* Generación de código común                                           */
/* ------------------------------------------------------------------ */

static std::string reg_expr(int r)
{
    switch (r) {
    case KR_X: return "c->x";
    case KR_Y: return "c->y";
    case KR_U: return "c->u";
    case KR_S: return "c->s";
    default: return "?";
    }
}

/* Código C (estático) que calcula 'ea' para una instrucción indexada. */
static std::string gen_ea(const KInsn &in)
{
    std::string s;
    bool pcrel = in.ireg == KR_PC;
    uint16_t pcbase = (uint16_t)(in.pc + 2); /* dirección del primer byte de desplazamiento */
    std::string R = pcrel ? fmt("0x%04X", pcbase) : reg_expr(in.ireg);
    int kind = in.ikind;
    if (pcrel && (kind == KI_POSTINC1 || kind == KI_POSTINC2 || kind == KI_PREDEC1 || kind == KI_PREDEC2))
        kind = KI_INVALID; /* no soportado (no se usa en la práctica) */
    switch (kind) {
    case KI_EXT: s = fmt("ea = 0x%04X;", in.imm); break;
    case KI_DIRECT: s = fmt("ea = (uint16_t)(c->dp << 8 | 0x%02X);", in.imm & 0xFF); break;
    case KI_POSTINC1: s = fmt("ea = %s; %s++;", R.c_str(), R.c_str()); break;
    case KI_POSTINC2: s = fmt("ea = %s; %s += 2;", R.c_str(), R.c_str()); break;
    case KI_PREDEC1: s = fmt("%s--; ea = %s;", R.c_str(), R.c_str()); break;
    case KI_PREDEC2: s = fmt("%s -= 2; ea = %s;", R.c_str(), R.c_str()); break;
    case KI_OFF8:
        if (pcrel)
            s = fmt("ea = 0x%04X;", (uint16_t)(pcbase + (int8_t)in.imm));
        else
            s = fmt("ea = (uint16_t)(%s + (%d));", R.c_str(), (int8_t)in.imm);
        break;
    case KI_OFF16:
        if (pcrel)
            s = fmt("ea = 0x%04X;", (uint16_t)(pcbase + in.imm));
        else
            s = fmt("ea = (uint16_t)(%s + 0x%04X);", R.c_str(), in.imm);
        break;
    case KI_ZERO: s = fmt("ea = %s;", R.c_str()); break;
    case KI_ACCA: s = fmt("ea = (uint16_t)(%s + (int8_t)c->a);", R.c_str()); break;
    case KI_ACCB: s = fmt("ea = (uint16_t)(%s + (int8_t)c->b);", R.c_str()); break;
    case KI_ACCD: s = fmt("ea = (uint16_t)(%s + (int16_t)K_D(c));", R.c_str()); break;
    default: s = "ea = 0; k_rt_badidx(c);"; break;
    }
    if (in.ind)
        s += " ea = RD16(ea);";
    return s;
}

/* ¿El destino de JMP/JSR indexado es constante? */
static bool static_ea(const KInsn &in, uint16_t *t)
{
    if (in.ind)
        return false;
    if (in.ikind == KI_EXT) {
        *t = in.imm;
        return true;
    }
    if (in.ireg == KR_PC) {
        uint16_t base = (uint16_t)(in.pc + 2);
        if (in.ikind == KI_OFF8) { *t = (uint16_t)(base + (int8_t)in.imm); return true; }
        if (in.ikind == KI_OFF16) { *t = (uint16_t)(base + in.imm); return true; }
        if (in.ikind == KI_ZERO) { *t = base; return true; }
    }
    return false;
}

/* Sustituye los marcadores de la plantilla para un bloque recompilado. */
static std::string sem_static(const KInsn &in)
{
    const KOpInfo &oi = k_opinfo[in.op];
    std::string s = oi.sem;
    std::string v8, v16;
    if (in.mode == KM_IDX) {
        v8 = "RD8(ea)";
        v16 = "RD16(ea)";
    } else {
        v8 = fmt("0x%02X", in.imm & 0xFF);
        v16 = fmt("0x%04X", in.imm);
    }
    uint16_t next = (uint16_t)(in.pc + in.len);
    s = replace_all(s, "%V8", v8);
    s = replace_all(s, "%V16", v16);
    s = replace_all(s, "%PB", fmt("0x%02X", in.post));
    s = replace_all(s, "%CNT", fmt("%u", in.post));
    s = replace_all(s, "%T", fmt("0x%04X", in.target));
    s = replace_all(s, "%N", fmt("0x%04X", next));
    return s;
}

/* ------------------------------------------------------------------ */
/* Generador del intérprete                                             */
/* ------------------------------------------------------------------ */

static int gen_interp(const char *out)
{
    std::string o;
    o += "/* Generado por simpsons-recomp --gen-interp. NO EDITAR. */\n";
    o += "#include \"konami_cpu.h\"\n#include \"konami_isa.h\"\n\n";
    o += "void k_rt_badidx(KCpu *c);\n\n";
    o += "static uint16_t k_ea_rt(KCpu *c, const KInsn *in)\n{\n";
    o += "    uint16_t ea = 0, base = 0;\n";
    o += "    uint16_t *r = 0;\n";
    o += "    switch (in->ireg) {\n";
    o += "    case KR_X: r = &c->x; break;\n    case KR_Y: r = &c->y; break;\n";
    o += "    case KR_U: r = &c->u; break;\n    case KR_S: r = &c->s; break;\n";
    o += "    default: break;\n    }\n";
    o += "    base = r ? *r : (uint16_t)(in->pc + 2);\n";
    o += "    switch (in->ikind) {\n";
    o += "    case KI_EXT: ea = in->imm; break;\n";
    o += "    case KI_DIRECT: ea = (uint16_t)(c->dp << 8 | (in->imm & 0xFF)); break;\n";
    o += "    case KI_POSTINC1: if (!r) { k_rt_badidx(c); break; } ea = *r; (*r)++; break;\n";
    o += "    case KI_POSTINC2: if (!r) { k_rt_badidx(c); break; } ea = *r; *r += 2; break;\n";
    o += "    case KI_PREDEC1: if (!r) { k_rt_badidx(c); break; } (*r)--; ea = *r; break;\n";
    o += "    case KI_PREDEC2: if (!r) { k_rt_badidx(c); break; } *r -= 2; ea = *r; break;\n";
    o += "    case KI_OFF8: ea = (uint16_t)(base + (int8_t)in->imm); break;\n";
    o += "    case KI_OFF16: ea = (uint16_t)(base + in->imm); break;\n";
    o += "    case KI_ZERO: ea = base; break;\n";
    o += "    case KI_ACCA: ea = (uint16_t)(base + (int8_t)c->a); break;\n";
    o += "    case KI_ACCB: ea = (uint16_t)(base + (int8_t)c->b); break;\n";
    o += "    case KI_ACCD: ea = (uint16_t)(base + (int16_t)K_D(c)); break;\n";
    o += "    default: k_rt_badidx(c); ea = 0; break;\n";
    o += "    }\n";
    o += "    if (in->ind) ea = RD16(ea);\n";
    o += "    return ea;\n}\n\n";

    o += "#define JUMP(x) do { c->pc = (uint16_t)(x); } while (0)\n";
    o += "#define RETDYN() ((void)0)\n\n";
    o += "/* Ejecuta una instrucción. Devuelve -1 si el opcode es ilegal. */\n";
    o += "int k_interp_step(KCpu *c)\n{\n";
    o += "    uint8_t b[6];\n    KInsn in;\n    uint16_t ea = 0;\n    int i;\n";
    o += "    for (i = 0; i < 6; i++) b[i] = k_peek((uint16_t)(c->pc + i));\n";
    o += "    k_decode(b, c->pc, &in);\n";
    o += "    c->cycles -= k_cycles(&in);\n    c->insns++;\n";
    o += "    c->pc = (uint16_t)(in.pc + in.len);\n";
    o += "    if (in.mode == KM_IDX) ea = k_ea_rt(c, &in);\n";
    o += "    (void)ea;\n";
    o += "    switch (in.op) {\n";
    for (int op = 0; op < 256; op++) {
        const KOpInfo &oi = k_opinfo[op];
        if (oi.mode == KM_ILL)
            continue;
        std::string s = oi.sem;
        std::string v8 = oi.mode == KM_IDX ? "RD8(ea)" : "(uint8_t)in.imm";
        std::string v16 = oi.mode == KM_IDX ? "RD16(ea)" : "in.imm";
        s = replace_all(s, "%V8", v8);
        s = replace_all(s, "%V16", v16);
        s = replace_all(s, "%PB", "in.post");
        s = replace_all(s, "%CNT", "in.post");
        s = replace_all(s, "%T", "in.target");
        s = replace_all(s, "%N", "(uint16_t)(in.pc + in.len)");
        if (oi.flow == KF_BRANCH || oi.flow == KF_LOOP)
            s += fmt(" if (%s) JUMP(in.target);", oi.cond);
        o += fmt("    case 0x%02X: /* %s */ { %s } break;\n", op, oi.name, s.c_str());
    }
    o += "    default: return -1;\n";
    o += "    }\n    return 0;\n}\n";
    return write_text(out, o) ? 0 : 1;
}

/* ------------------------------------------------------------------ */
/* Análisis estático                                                    */
/* ------------------------------------------------------------------ */

struct Loc {
    int bank; /* FIXED o 0..63 */
    uint16_t pc;
    bool operator<(const Loc &o) const { return bank != o.bank ? bank < o.bank : pc < o.pc; }
    bool operator==(const Loc &o) const { return bank == o.bank && pc == o.pc; }
};

static std::set<Loc> g_entries;
static std::set<std::pair<Loc, int>> g_visited; /* (ubicación, contexto de banco) */
static std::deque<std::pair<Loc, int>> g_work;
static std::vector<std::string> g_unresolved;
static std::set<Loc> g_bad; /* entradas que llevan a código inválido */

/* Resuelve la ubicación de un destino dado el contexto de banco. */
static bool resolve(uint16_t t, int ctx, Loc *out)
{
    int r = region_of(t);
    if (r == 2) { *out = { FIXED, t }; return true; }
    if (r == 1 && ctx >= 0) { *out = { ctx, t }; return true; }
    return false;
}

static void add_entry(const Loc &l, int ctx);

/* Destino en la ventana de bancos sin banco conocido: se agrega de forma
 * especulativa en todos los bancos donde el código decodifica. Es seguro:
 * un bloque que nunca se ejecuta no cambia el comportamiento, y un bloque
 * real siempre se decodifica igual desde la misma dirección. */
static int g_speculative = 0;
static void add_speculative(uint16_t t)
{
    for (int b = 0; b < 64; b++) {
        KInsn in;
        decode_at(b, t, &in);
        if (k_opinfo[in.op].mode == KM_ILL)
            continue;
        Loc l = { b, t };
        if (!g_entries.count(l)) {
            g_speculative++;
            add_entry(l, b);
        }
    }
}

static void add_entry(const Loc &l, int ctx)
{
    if (l.bank != FIXED)
        ctx = l.bank;
    g_entries.insert(l);
    std::pair<Loc, int> k(l, ctx);
    if (g_visited.insert(k).second)
        g_work.push_back(k);
}

static std::string locstr(const Loc &l)
{
    if (l.bank == FIXED)
        return fmt("F:%04X", l.pc);
    return fmt("%02X:%04X", l.bank, l.pc);
}

/* ------------------------------------------------------------------ */
/* Tablas de saltos: LDX #tabla ... JMP [A,X]                           */
/* ------------------------------------------------------------------ */

static int g_tables = 0, g_table_entries = 0;

/* ¿La instrucción deja intactos X, Y y U? Solo se aceptan operaciones sobre
 * A, B, D o CC; cualquier otra cosa invalida los valores conocidos. */
static bool keeps_index_regs(const KInsn &in)
{
    const KOpInfo &oi = k_opinfo[in.op];
    if (oi.flow != KF_NONE)
        return false;
    if (in.mode == KM_IDX && (in.ikind == KI_POSTINC1 || in.ikind == KI_POSTINC2 ||
                              in.ikind == KI_PREDEC1 || in.ikind == KI_PREDEC2))
        return false;
    const char *n = oi.name;
    size_t len = strlen(n);
    if (!strcmp(n, "SEX") || !strcmp(n, "NOP"))
        return true;
    if (!strncmp(n, "ST", 2))
        return true; /* los ST* no modifican registros */
    char last = n[len - 1];
    if (last != 'A' && last != 'B' && last != 'D' && strncmp(n, "ANDCC", 5) && strncmp(n, "ORCC", 4))
        return false;
    static const char *const bad[] = { "LMUL", "MUL", "DIVX", "MOVE", "BMOVE", "BSET", "BSETW", "EXG", "TFR" };
    for (const char *b : bad)
        if (!strcmp(n, b))
            return false;
    return true;
}

static void scan_jump_table(const Loc &here, int bank, int ctx, uint16_t table)
{
    int tb = region_of(table) == 2 ? FIXED : (bank != FIXED ? bank : ctx);
    if (region_of(table) == 0 || tb < 0)
        return;
    int added = 0;
    /* El acumulador es un desplazamiento con signo: el juego también usa
     * índices negativos (entradas antes de la base). Se recorre en ambos
     * sentidos hasta la primera palabra que no parezca un puntero a código. */
    for (int dir = 1; dir >= -1; dir -= 2) {
        for (int i = (dir > 0 ? 0 : 1); i < (dir > 0 ? 128 : 64); i++) {
            uint16_t a = (uint16_t)(table + dir * 2 * i);
            if (region_of(a) == 0 || (region_of(a) == 1 && tb == FIXED))
                break;
            uint16_t t = (uint16_t)(code_byte(tb, a) << 8 | code_byte(tb, (uint16_t)(a + 1)));
            Loc tl;
            if (!resolve(t, bank != FIXED ? bank : ctx, &tl)) {
                /* Puntero a la ventana de bancos con el banco elegido en
                 * ejecución (SETLN dinámico antes del salto): se agrega en
                 * todos los bancos donde decodifica. */
                if (region_of(t) != 1 || tb != FIXED)
                    break;
                add_speculative(t);
                added++;
                continue;
            }
            KInsn in;
            decode_at(tl.bank, t, &in);
            if (k_opinfo[in.op].mode == KM_ILL)
                break;
            add_entry(tl, ctx);
            added++;
        }
    }
    if (added) {
        g_tables++;
        g_table_entries += added;
    } else {
        g_unresolved.push_back(fmt("%s: tabla de saltos vacia en %04X", locstr(here).c_str(), table));
    }
}

static void analyze()
{
    while (!g_work.empty()) {
        std::pair<Loc, int> w = g_work.front();
        g_work.pop_front();
        Loc l = w.first;
        int ctx = w.second;
        uint16_t pc = l.pc;
        int bank = l.bank;
        int32_t known[6] = { -1, -1, -1, -1, -1, -1 }; /* valor constante de X/Y/U (KR_*) */
        int32_t tabof[6] = { -1, -1, -1, -1, -1, -1 }; /* registro cargado desde la tabla en esa dirección */
        for (int guard = 0; guard < 100000; guard++) {
            if (region_of(pc) == 0) {
                g_unresolved.push_back(fmt("%s: el flujo cae fuera de la ROM (%04X)", locstr(l).c_str(), pc));
                break;
            }
            KInsn in;
            decode_at(bank, pc, &in);
            const KOpInfo &oi = k_opinfo[in.op];
            uint16_t next = (uint16_t)(pc + in.len);
            Loc here = { bank, pc };
            if (oi.mode == KM_ILL) {
                g_bad.insert(here);
                g_unresolved.push_back(fmt("%s: opcode ilegal %02X en %04X", locstr(l).c_str(), in.op, pc));
                break;
            }
            if (in.mode == KM_IDX && in.ikind == KI_INVALID) {
                g_unresolved.push_back(fmt("%s: postbyte indexado invalido %02X en %04X", locstr(l).c_str(), in.post, pc));
            }
            /* La siguiente instrucción está en otra región o banco. */
            Loc nextloc;
            bool nextok;
            if (region_of(next) == 2)
                nextloc = { FIXED, next }, nextok = true;
            else
                nextok = resolve(next, bank != FIXED ? bank : ctx, &nextloc);

            bool stop = false;
            switch (oi.flow) {
            case KF_NONE:
                if (oi.mode == KM_IMM16 && (in.op == 0x42 || in.op == 0x44 || in.op == 0x46)) {
                    int r = in.op == 0x42 ? KR_X : in.op == 0x44 ? KR_Y : KR_U;
                    known[r] = in.imm;
                    tabof[r] = -1;
                } else if (oi.mode == KM_IDX && (in.op == 0x43 || in.op == 0x45 || in.op == 0x47) && !in.ind &&
                           (in.ikind == KI_ACCA || in.ikind == KI_ACCB || in.ikind == KI_ACCD) &&
                           in.ireg < 6 && known[in.ireg] >= 0) {
                    /* LDX A,X: el registro recibe un puntero leído de la tabla */
                    int r = in.op == 0x43 ? KR_X : in.op == 0x45 ? KR_Y : KR_U;
                    tabof[r] = known[in.ireg];
                    known[r] = -1;
                } else if (in.op == 0x0C || in.op == 0x0D) {
                    /* PSHS/PSHU solo cambian el puntero de pila */
                    int r = in.op == 0x0C ? KR_S : KR_U;
                    known[r] = tabof[r] = -1;
                } else if (!keeps_index_regs(in)) {
                    for (int r = 0; r < 6; r++)
                        known[r] = tabof[r] = -1;
                }
                break;
            case KF_BRANCH:
            case KF_LOOP: {
                Loc t;
                if (resolve(in.target, bank != FIXED ? bank : ctx, &t))
                    add_entry(t, ctx);
                else if (region_of(in.target) == 1)
                    add_speculative(in.target);
                else
                    g_unresolved.push_back(fmt("%s: salto a %04X fuera de la ROM", locstr(here).c_str(), in.target));
                if (nextok)
                    add_entry(nextloc, ctx);
                stop = true;
                break;
            }
            case KF_JUMP:
            case KF_CALL: {
                uint16_t t;
                bool st = in.mode == KM_REL8 || in.mode == KM_REL16;
                if (st)
                    t = in.target;
                else
                    st = static_ea(in, &t);
                if (st) {
                    Loc tl;
                    if (resolve(t, bank != FIXED ? bank : ctx, &tl))
                        add_entry(tl, ctx);
                    else if (region_of(t) == 1)
                        add_speculative(t);
                    else
                        g_unresolved.push_back(fmt("%s: %s a %04X fuera de la ROM", locstr(here).c_str(), oi.name, t));
                } else if (in.mode == KM_IDX && in.ind &&
                           (in.ikind == KI_ACCA || in.ikind == KI_ACCB || in.ikind == KI_ACCD) &&
                           in.ireg < 6 && known[in.ireg] >= 0) {
                    scan_jump_table(here, bank, ctx, (uint16_t)known[in.ireg]);
                } else if (in.mode == KM_IDX && !in.ind && in.ikind == KI_ZERO && in.ireg < 6 &&
                           tabof[in.ireg] >= 0) {
                    /* LDX A,X ... JSR ,X */
                    scan_jump_table(here, bank, ctx, (uint16_t)tabof[in.ireg]);
                } else {
                    g_unresolved.push_back(fmt("%s: %s indirecto/dinamico", locstr(here).c_str(), oi.name));
                }
                if (oi.flow == KF_CALL && nextok)
                    add_entry(nextloc, ctx);
                stop = true;
                break;
            }
            case KF_RET:
                stop = true;
                break;
            case KF_PUL: {
                bool touches_pc;
                if (in.op == 0x0E || in.op == 0x0F)
                    touches_pc = (in.post & 0x80) != 0;
                else if (in.post & 0x80)
                    touches_pc = ((in.post >> 4) & 7) == 7;
                else
                    touches_pc = (in.post & 7) == 7 || ((in.post >> 4) & 7) == 7;
                if (touches_pc)
                    stop = true;
                if (in.op == 0x0E || in.op == 0x0F) {
                    /* PULS/PULU: solo cambian los registros listados y la pila */
                    static const int bit_reg[3][2] = { { 0x10, KR_X }, { 0x20, KR_Y }, { 0x40, 0 } };
                    for (auto &br : bit_reg) {
                        int r = br[1] ? br[1] : (in.op == 0x0E ? KR_U : KR_S);
                        if (in.post & br[0])
                            known[r] = tabof[r] = -1;
                    }
                    int sp = in.op == 0x0E ? KR_S : KR_U;
                    known[sp] = tabof[sp] = -1;
                } else {
                    for (int r = 0; r < 6; r++)
                        known[r] = tabof[r] = -1;
                }
                break;
            }
            case KF_SETLN: {
                int nctx = (in.mode == KM_IMM8) ? (in.imm & 0x3F) : -1;
                ctx = nctx;
                if (bank != FIXED) {
                    /* Cambio de banco ejecutando dentro de la ventana. */
                    if (nctx >= 0 && region_of(next) == 1)
                        add_entry({ nctx, next }, nctx);
                    else if (region_of(next) == 2)
                        add_entry({ FIXED, next }, nctx);
                    else
                        g_unresolved.push_back(fmt("%s: SETLN dinamico ejecutando en la ventana", locstr(here).c_str()));
                } else if (nextok) {
                    add_entry({ FIXED, next }, nctx);
                }
                stop = true;
                break;
            }
            default:
                stop = true;
                break;
            }
            if (stop)
                break;
            if (!nextok) {
                g_unresolved.push_back(fmt("%s: el flujo sigue en %04X sin banco", locstr(here).c_str(), next));
                break;
            }
            if (nextloc.bank != bank) {
                add_entry(nextloc, ctx);
                break;
            }
            pc = next;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Generación de bloques                                                */
/* ------------------------------------------------------------------ */

static std::string fn_name(const Loc &l)
{
    if (l.bank == FIXED)
        return fmt("kb_F_%04X", l.pc);
    return fmt("kb_%02X_%04X", l.bank, l.pc);
}

/* Ganchos de mods: "BB:PPPP nombre MASCARA" por línea (BB = FF para la zona fija).
 * Antes de la instrucción en esa dirección, el código generado llama a
 * `int nombre(KCpu *c)` si (g_mods & MASCARA) != 0. Valor devuelto:
 * 0 = ejecutar la instrucción; 1 = omitirla (cuesta sus ciclos); 2 = el gancho
 * ya fijó c->pc (la instrucción no se ejecuta). */
struct Hook {
    std::string name, mask;
    bool used = false;
};
static std::map<Loc, Hook> g_hooks;

static bool load_hooks(const std::string &path)
{
    FILE *f = fopen(path.c_str(), "r");
    if (!f) {
        fprintf(stderr, "error: no se puede leer la lista de ganchos %s\n", path.c_str());
        return false;
    }
    char line[256];
    while (fgets(line, sizeof line, f)) {
        unsigned b, pc;
        char name[96], mask[128];
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r')
            continue;
        if (sscanf(line, "%x:%x %95s %127[^\r\n#]", &b, &pc, name, mask) != 4) {
            fprintf(stderr, "error: línea de ganchos inválida: %s", line);
            fclose(f);
            return false;
        }
        std::string m = mask;
        while (!m.empty() && (m.back() == ' ' || m.back() == '\t'))
            m.pop_back();
        Loc l = { pc >= 0x8000 ? FIXED : (int)(b & 0x3F), (uint16_t)pc };
        if (region_of((uint16_t)pc) == 0) {
            fprintf(stderr, "error: el gancho %s está fuera de la ROM (%04X)\n", name, pc);
            fclose(f);
            return false;
        }
        Hook h;
        h.name = name;
        h.mask = m;
        g_hooks[l] = h;
    }
    fclose(f);
    return true;
}

static std::string gen_block(const Loc &l, int *ninsn)
{
    std::string o, decls;
    o += fmt("void %s(KCpu *c)\n{\n    uint16_t ea;\n    (void)ea;\n", fn_name(l).c_str());
    uint16_t pc = l.pc;
    int bank = l.bank;
    int n = 0;
    for (;;) {
        KInsn in;
        decode_at(bank, pc, &in);
        const KOpInfo &oi = k_opinfo[in.op];
        uint16_t next = (uint16_t)(pc + in.len);
        char dis[96];
        k_disasm(&in, dis, sizeof dis);
        o += fmt("    /* %04X: %s */\n", pc, dis);
        n++;
        if (oi.mode == KM_ILL) {
            o += fmt("    c->pc = 0x%04X; k_rt_illegal(c); return;\n}\n\n", pc);
            break;
        }
        std::string skip_label;
        auto hk = g_hooks.find({ bank, pc });
        if (hk != g_hooks.end()) {
            hk->second.used = true;
            decls += fmt("int %s(KCpu *c);\n", hk->second.name.c_str());
            int cyc = k_cycles(&in);
            bool simple = oi.flow == KF_NONE;
            bool cond = oi.flow == KF_BRANCH || oi.flow == KF_LOOP;
            o += fmt("    if (K_UNLIKELY(g_mods & (%s))) {\n        int h = %s(c);\n", hk->second.mask.c_str(),
                     hk->second.name.c_str());
            o += fmt("        if (h == 2) { c->cycles -= %d; c->insns++; return; }\n", cyc);
            if (simple) {
                skip_label = fmt("kh_%04X", pc);
                o += fmt("        if (h == 1) { c->cycles -= %d; c->insns++; goto %s; }\n", cyc, skip_label.c_str());
            } else if (cond) {
                o += fmt("        if (h == 1) { c->cycles -= %d; c->insns++; c->pc = 0x%04X; return; }\n", cyc, next);
            }
            o += "    }\n";
        }
        o += fmt("    c->cycles -= %d; c->insns++;\n", k_cycles(&in));
        bool needpc =in.op == 0x0C || in.op == 0x0D || in.op == 0x3E || in.op == 0x3F;
        if (needpc)
            o += fmt("    c->pc = 0x%04X;\n", next);
        if (in.mode == KM_IDX)
            o += "    " + gen_ea(in) + "\n";
        std::string s = sem_static(in);
        bool end = false;
        switch (oi.flow) {
        case KF_BRANCH:
        case KF_LOOP:
            if (!s.empty())
                o += "    " + s + "\n";
            o += fmt("    if (%s) { c->pc = 0x%04X; return; }\n", oi.cond, in.target);
            o += fmt("    c->pc = 0x%04X;\n    return;\n", next);
            end = true;
            break;
        case KF_JUMP:
        case KF_CALL:
        case KF_RET:
            o += "    " + s + "\n";
            end = true;
            break;
        case KF_PUL:
            o += "    " + s + "\n";
            {
                bool touches_pc;
                if (in.op == 0x0E || in.op == 0x0F)
                    touches_pc = (in.post & 0x80) != 0;
                else if (in.post & 0x80)
                    touches_pc = ((in.post >> 4) & 7) == 7;
                else
                    touches_pc = (in.post & 7) == 7 || ((in.post >> 4) & 7) == 7;
                if (touches_pc) {
                    o += "    return;\n";
                    end = true;
                }
            }
            break;
        case KF_SETLN:
            o += "    " + s + "\n";
            o += fmt("    c->pc = 0x%04X;\n    return;\n", next);
            end = true;
            break;
        default:
            if (!s.empty())
                o += "    " + s + "\n";
            break;
        }
        if (!skip_label.empty())
            o += "    " + skip_label + ":;\n";
        if (end) {
            o += "}\n\n";
            break;
        }
        /* ¿La siguiente instrucción inicia otro bloque o cambia de región? */
        Loc nl;
        if (region_of(next) == 2)
            nl = { FIXED, next };
        else if (region_of(next) == 1 && bank != FIXED)
            nl = { bank, next };
        else
            nl = { -1, next };
        if (nl.bank != bank || g_entries.count(nl) || n > 400 || region_of(next) == 0) {
            o += fmt("    c->pc = 0x%04X;\n    return;\n}\n\n", next);
            break;
        }
        pc = next;
    }
    *ninsn = n;
    return decls + o;
}

/* ------------------------------------------------------------------ */

static bool load_cov(const std::string &path)
{
    FILE *f = fopen(path.c_str(), "r");
    if (!f) {
        fprintf(stderr, "aviso: no existe el archivo de cobertura %s\n", path.c_str());
        return false;
    }
    char line[128];
    int n = 0;
    while (fgets(line, sizeof line, f)) {
        unsigned b, pc;
        char bk[8];
        if (line[0] == '#')
            continue;
        if (sscanf(line, "%7[^:]:%x", bk, &pc) != 2)
            continue;
        if (bk[0] == 'Z' || bk[0] == 'z')
            continue; /* entradas del Z80: las lee zrecomp.cpp */
        if (bk[0] == 'F' || bk[0] == 'f')
            b = FIXED;
        else
            b = (unsigned)strtoul(bk, nullptr, 16) & 0x3F;
        if (region_of((uint16_t)pc) == 0)
            continue;
        if (region_of((uint16_t)pc) == 1 && b == (unsigned)FIXED)
            continue;
        if (region_of((uint16_t)pc) == 2)
            b = FIXED;
        add_entry({ (int)b, (uint16_t)pc }, b == (unsigned)FIXED ? -1 : (int)b);
        n++;
    }
    fclose(f);
    printf("cobertura: %d entradas desde %s\n", n, path.c_str());
    return true;
}

int z80_recompile(const std::string &romdir, const std::string &outdir, const std::vector<std::string> &covs);

int main(int argc, char **argv)
{
    std::string romdir, outdir;
    std::vector<std::string> covs;
    std::string disasm_at, hooks_file;
    int disasm_n = 0;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--gen-interp" && i + 1 < argc)
            return gen_interp(argv[++i]);
        else if (a == "--rom-dir" && i + 1 < argc)
            romdir = argv[++i];
        else if (a == "--out" && i + 1 < argc)
            outdir = argv[++i];
        else if (a == "--cov" && i + 1 < argc)
            covs.push_back(argv[++i]);
        else if (a == "--hooks" && i + 1 < argc)
            hooks_file = argv[++i];
        else if (a == "--disasm" && i + 2 < argc) {
            disasm_at = argv[++i];
            disasm_n = atoi(argv[++i]);
        }
        else {
            fprintf(stderr, "argumento desconocido: %s\n", a.c_str());
            return 2;
        }
    }
    if (!disasm_at.empty() && outdir.empty())
        outdir = ".";
    if (romdir.empty() || outdir.empty()) {
        fprintf(stderr, "uso: simpsons-recomp --rom-dir <dir> --out <dir> [--cov archivo]\n"
                        "     simpsons-recomp --gen-interp <salida.c>\n");
        return 2;
    }

    static const char *files[4] = { "072-g02.16c", "072-g01.17c", "072-j13.13c", "072-j12.15c" };
    g_rom.assign(0x80000, 0xFF);
    for (int i = 0; i < 4; i++) {
        std::vector<uint8_t> d;
        std::string p = romdir + "/" + files[i];
        if (!read_file(p, d) || d.size() != 0x20000) {
            fprintf(stderr, "error: no se pudo leer %s (se esperan 128 KB)\n", p.c_str());
            return 1;
        }
        memcpy(&g_rom[(size_t)i * 0x20000], d.data(), 0x20000);
    }

    /* Vectores: reset, NMI, IRQ, FIRQ */
    static const uint16_t vecs[] = { 0xFFFE, 0xFFFC, 0xFFF8, 0xFFF6 };
    for (uint16_t v : vecs) {
        uint16_t t = (uint16_t)(code_byte(FIXED, v) << 8 | code_byte(FIXED, (uint16_t)(v + 1)));
        if (region_of(t) == 2)
            add_entry({ FIXED, t }, -1);
    }
    if (!disasm_at.empty()) {
        unsigned bk = 0, pc = 0;
        if (sscanf(disasm_at.c_str(), "%x:%x", &bk, &pc) != 2)
            return 2;
        int bank = (pc >= 0x8000) ? FIXED : (int)(bk & 0x3F);
        for (int k = 0; k < disasm_n; k++) {
            KInsn in;
            char txt[96];
            decode_at(bank, (uint16_t)pc, &in);
            k_disasm(&in, txt, sizeof txt);
            printf("%04X:", pc);
            for (int j = 0; j < in.len; j++)
                printf(" %02X", code_byte(bank, (uint16_t)(pc + j)));
            printf("%*s%s\n", (6 - in.len) * 3 + 2, "", txt);
            pc = (pc + in.len) & 0xFFFF;
        }
        return 0;
    }
    for (auto &cv : covs)
        load_cov(cv);
    if (!hooks_file.empty() && !load_hooks(hooks_file))
        return 1;
    analyze();

    /* Generar un archivo por banco */
    std::map<int, std::string> files_out;
    std::string table;
    int nblocks = 0, ninsn_total = 0;
    for (const Loc &l : g_entries) {
        int n = 0;
        std::string &dst = files_out[l.bank];
        if (dst.empty()) {
            dst += "/* Generado por simpsons-recomp a partir de la ROM. NO EDITAR. */\n";
            dst += "#include \"kgen.h\"\n\n";
        }
        dst += gen_block(l, &n);
        ninsn_total += n;
        nblocks++;
    }

    std::string hdr = "/* Generado por simpsons-recomp. NO EDITAR. */\n#include \"kgen.h\"\n\n";
    for (const Loc &l : g_entries)
        hdr += fmt("void %s(KCpu *c);\n", fn_name(l).c_str());
    hdr += "\nconst KBlockEntry k_block_table[] = {\n";
    for (const Loc &l : g_entries)
        hdr += fmt("    { 0x%02X%04Xu, %s },\n", l.bank & 0xFF, l.pc, fn_name(l).c_str());
    hdr += "};\n";
    hdr += fmt("const int k_block_count = %d;\n", nblocks);

    /* Siempre se escriben los 65 archivos (aunque estén vacíos) para que el
     * sistema de construcción tenga una lista fija de salidas. */
    std::string cmake_list;
    for (int b = 0; b <= 64; b++) {
        int key = b == 64 ? FIXED : b;
        std::string name = key == FIXED ? "kgen_fixed.c" : fmt("kgen_bank%02X.c", key);
        std::string text = files_out.count(key) ? files_out[key]
                                                : std::string("/* Generado por simpsons-recomp. Banco sin código descubierto. */\n"
                                                              "#include \"kgen.h\"\n");
        if (!write_text(outdir + "/" + name, text))
            return 1;
        cmake_list += name + "\n";
    }
    if (!write_text(outdir + "/kgen_table.c", hdr))
        return 1;

    /* Tabla de ganchos (la usa el intérprete y la comprobación de arranque). */
    {
        std::string hk = "/* Generado por simpsons-recomp. NO EDITAR. */\n#include \"kgen.h\"\n\n";
        for (auto &kv : g_hooks) {
            if (!kv.second.used) {
                fprintf(stderr, "error: el gancho %s (%s) no cae en ningún bloque recompilado\n",
                        kv.second.name.c_str(), locstr(kv.first).c_str());
                return 1;
            }
            hk += fmt("int %s(KCpu *c);\n", kv.second.name.c_str());
        }
        hk += "\nconst KHookEntry k_hook_table[] = {\n";
        for (auto &kv : g_hooks)
            hk += fmt("    { 0x%02X%04Xu, (%s), %s },\n", kv.first.bank & 0xFF, kv.first.pc, kv.second.mask.c_str(),
                      kv.second.name.c_str());
        hk += "    { 0, 0, 0 }\n};\n";
        hk += fmt("const int k_hook_count = %d;\n", (int)g_hooks.size());
        if (!write_text(outdir + "/kgen_hooks.c", hk))
            return 1;
    }
    cmake_list += "kgen_table.c\n";
    write_text(outdir + "/kgen_files.txt", cmake_list);

    std::string rep;
    rep += fmt("bloques: %d\ninstrucciones generadas: %d\n\n", nblocks, ninsn_total);
    rep += "Saltos sin resolver estaticamente (se descubren en ejecucion):\n";
    std::sort(g_unresolved.begin(), g_unresolved.end());
    g_unresolved.erase(std::unique(g_unresolved.begin(), g_unresolved.end()), g_unresolved.end());
    for (auto &s : g_unresolved)
        rep += "  " + s + "\n";
    write_text(outdir + "/kgen_report.txt", rep);
    printf("recompilados %d bloques (%d instrucciones), %d entradas especulativas, %zu avisos\n",
           nblocks, ninsn_total, g_speculative, g_unresolved.size());
    printf("tablas de saltos: %d (%d destinos)\n", g_tables, g_table_entries);
    return z80_recompile(romdir, outdir, covs);
}
