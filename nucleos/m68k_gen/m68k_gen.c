/*
 * El recompilador estático del 68000 (m68k_gen.h). Port de tmnt2recomp (TMNT2), que lo es de ssrecomp (Sunset Riders) y este de
 * GENRecomp (retrorecomp/gen/src/genrecomp/genrecomp.c), mismo titular y licencia (MIT). Lo que no depende de la placa (el
 * descubrimiento, las tablas de saltos, las anclas de estados, la partición en funciones y la emisión) está aquí; lo que sí
 * (el mapa de memoria, los vectores y la carga del programa) llega en el M68kGenPlaca.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir(p, 0755)
#endif

#include "m68k_dis.h"
#include "m68k_gen.h"
#include "m68k_ops.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;

#define BANK_SIZE    0x80000u           /* ventanas de 512 KB, como GENRecomp: las funciones no cruzan una */
#define ROM_LINEAR   rom_size           /* los punteros a código caen en el programa, que está entero y en linear */
#define FUNC_MAX_INS 400                /* instrucciones por función (lo que compila el C) */
#define FUNC_MAX_GAP 32                 /* bytes sin código que se aceptan dentro de una función */
#define NO_PARENT    0xFFFFFFFFu

/* Cómo se llegó a una instrucción (para -v) */
enum { HOW_VECTOR, HOW_TRACE, HOW_LINEAR, HOW_JMP, HOW_JSR, HOW_BRANCH, HOW_TABLE, HOW_RUN, HOW_IMM, HOW_AFTER, HOW_COUNT };
enum { ORG_FLOW, ORG_TRACE, ORG_TABLE, ORG_SPEC, ORG_COUNT };

static const M68kGenPlaca *placa;
static const u8 *rom;               /* el programa cargado, en el orden del bus */
static size_t rom_size;
static size_t prog_size;                /* lo que mide el programa; rom_size llega hasta la última copia en RAM */
static M68kGenCopia copia[M68K_GEN_COPIAS];
static int ncopias;
static int verbose;
static int use_tables = 1;          /* --no-tables: sin las heurísticas de tablas de saltos */
static int use_spec = 1;            /* --no-spec: sin los punteros sueltos */

/* Por palabra de ROM (desplazamiento / 2). En el 68000 de la placa el desplazamiento es la dirección. */
static u8  *is_ins;                 /* empieza una instrucción ahí */
static u32 *ins_addr;               /* con qué dirección del CPU se descubrió */
static u32 *parent;                 /* de qué instrucción se llegó (desplazamiento) o NO_PARENT */
static u8  *how_at, *origin;

static unsigned stat_insns, stat_bytes, stat_seeds, stat_trace, stat_ind, stat_unresolved;
static unsigned stat_tables, stat_table_entries, stat_runs, stat_run_entries, stat_imm, stat_after;

static void die(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "%s: ", placa->programa);
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    exit(1);
}

/* La cola del descubrimiento (la que usa m68k_recomp.h, común con GENRecomp y NEORecomp) */
typedef struct { u32 off, addr, from; u8 how; } Work;
typedef struct { Work *w; size_t n, cap; } Queue;
static Queue sure, spec;            /* lo especulativo se recorre cuando ya no queda nada seguro */
static u32 cur_from = NO_PARENT;
static int cur_how = HOW_JMP;

static u16 romw(size_t off) { return off + 1 < rom_size ? (u16)(rom[off] << 8 | rom[off + 1]) : 0xFFFF; }
static u32 roml(size_t off) { return (u32)romw(off) << 16 | romw(off + 2); }
static int ins_len(size_t off) { return 2 + 2 * m68k_ext_words(romw(off)); }

static void disasm_at(size_t off, u32 addr, char *out, size_t size)
{
    u16 w[5];
    for (int i = 0; i < 5; i++) w[i] = romw(off + 2 * (size_t)i);
    m68k_dis(w, addr, out, size);
}

/* Desplazamiento en la ROM de una dirección de código: el programa empieza en 0, así que es ella misma (sin mapper ni bancos,
 * a diferencia de GENRecomp). -1 si no es código del programa. */
static long gen_code_offset(u32 a)
{
    a &= 0xFFFFFF;
    if (a < prog_size) return (long)a;
    for (int i = 0; i < ncopias; i++)
        if (a - copia[i].destino < copia[i].largo) return (long)a;
    return -1;
}

/* El destino de un salto visto desde (off, addr): en la placa, la dirección misma */
static long target_offset(u32 off, u32 addr, u32 target)
{
    (void)off;
    (void)addr;
    target &= 0xFFFFFF;
    if (target & 1) return -1;
    return gen_code_offset(target);
}

/* ------------------------------------------------------------------ */
/* Descubrimiento                                                      */
/* ------------------------------------------------------------------ */

/* ¿Una dirección absoluta que el programa usaría? Una del mapa de la placa. El bus es de 24 bits, y en una larga el byte alto
 * sale 00 o FF */
static int sane_abs(u32 a, int is_long)
{
    if (is_long && (a >> 24) != 0x00 && (a >> 24) != 0xFF) return 0;
    return bus_rango(placa->mapa, a & 0xFFFFFF) != NULL;
}

/* Lo común con GENRecomp y NEORecomp (nucleos/m68k/m68k_recomp.h): la cola, operandos, historial, tablas */
#include "m68k_recomp.h"

static void follow(u32 off, u32 addr, u32 target)
{
    long t = target_offset(off, addr, target);
    if (t >= 0) push_work((u32)t, target);
    else {
        stat_unresolved++;
        if (verbose) printf("  $%06X: destino $%06X fuera de la ROM\n", addr, target & 0xFFFFFF);
    }
}

/* ¿Lo que hay en (off, addr) parece el comienzo de una rutina? (como GENRecomp: decodificar en línea recta, sin guardar nada,
 * hasta un final de rutina; con evidencia de código si es especulativo) */
static int abs_evidence(size_t off, u16 op, int kind);

#define PLAUSIBLE_SHORT 64
#define PLAUSIBLE_LONG  160

static int plausible(u32 off, u32 addr, int strict)
{
    if ((off & 1) || (addr & 1) || addr < placa->codigo_desde) return 0;
    int evidence = 0, nstart = 0, nfwd = 0, n, max = strict ? PLAUSIBLE_LONG : PLAUSIBLE_SHORT, ended = 0;
    u32 starts[PLAUSIBLE_LONG], fwd[PLAUSIBLE_LONG];
    for (n = 0; n < max && !ended; n++) {
        if (off + 2 > rom_size) return 0;
        if (is_ins[off >> 1]) { ended = 1; break; }    /* se une a código ya descubierto */
        starts[nstart++] = addr;
        u16 op = romw(off);
        int kind = m68k_decode(op), len = ins_len(off);
        if ((op == 0x0000 && romw(off + 2) == 0x0000) || kind == K_ILLEGAL || kind == K_LINEA || kind == K_LINEF) return 0;
        if (off + (u32)len > rom_size || !sane_operands(off, op, kind)) return 0;
        switch (kind) {
        case K_BCC: case K_DBCC: {
            u32 d8 = op & 0xFF;
            u32 to = addr + 2 + (kind == K_BCC && d8 ? sx8(d8) : sx16(romw(off + 2)));
            if (target_offset(off, addr, to) < 0) return 0;
            if (kind == K_BCC && (op >> 8 & 15) == 0) { ended = 1; break; }     /* BRA */
            if (to < addr) { for (int k = 0; k < nstart; k++) if (starts[k] == to) { evidence += 3; break; } }
            else if (to - addr < 0x400 && nfwd < PLAUSIBLE_LONG) fwd[nfwd++] = to;
            break; }
        case K_JMP: case K_JSR: {
            long t = jump_target(off, addr, op);
            if (t >= 0 && target_offset(off, addr, (u32)t) < 0) return 0;
            if (kind == K_JMP) { ended = 1; break; }
            if (t >= 0) {                                /* llamada a una rutina ya descubierta */
                long to = target_offset(off, addr, (u32)t);
                if (to >= 0 && is_ins[to >> 1]) evidence += 3;
            }
            break; }
        case K_RTS: case K_RTE: case K_RTR: ended = 1; break;
        default: evidence += abs_evidence(off, op, kind); break;
        }
        off += (u32)len;
        addr += (u32)len;
        if ((off ^ (off - (u32)len)) & ~(BANK_SIZE - 1)) return 0;     /* cruzó de banco */
    }
    if (n <= PLAUSIBLE_SHORT && (ended || !strict)) return 1;
    for (int j = 0; j < nfwd; j++)
        for (int k = 0; k < nstart; k++) if (starts[k] == fwd[j]) { evidence += 3; break; }
    return ended ? evidence >= 4 : evidence >= 8;
}

/* Accesos absolutos a la RAM, a la E/S o a los chips de la placa (evidencia de que es código de este juego) */
static int abs_target(u32 a)
{
    const BusRango *r = bus_rango(placa->mapa, a & 0xFFFFFF);
    return r && r->tipo != BUS_TIPO_ROM;
}

static int abs_evidence(size_t off, u16 op, int kind)
{
    int i = 1, e = 0;
    int ea[2][2] = { { op >> 3 & 7, op & 7 }, { op >> 6 & 7, op >> 9 & 7 } }, n = 0;
    switch (kind) {
    case K_MOVE: case K_MOVEA: n = 2; break;
    case K_TST: case K_UNARY: case K_ALU: case K_QUICK: n = 1; break;
    default: return 0;
    }
    int sz = kind == K_MOVE || kind == K_MOVEA ? ((op >> 12 & 3) == 1 ? 0 : (op >> 12 & 3) == 3 ? 1 : 2) : op >> 6 & 3;
    for (int k = 0; k < n; k++) {
        int mode = ea[k][0], reg = ea[k][1];
        if (mode == 7 && reg == 1 && abs_target(roml(off + 2 * (size_t)i))) e++;
        sane_ea(off, mode, reg, sz, &i);
    }
    return e;
}

/* Tabla de desplazamientos de 16 bits relativos a la base (move.w tbl(pc,d0.w),d1 / jmp tbl(pc,d1.w)). `paso` es lo que mide
 * cada registro: 2 bytes, o 4 si cada desplazamiento va con un dato */
static void scan_offset_table(u32 src_off, u32 src_addr, u32 base, int paso)
{
    long tb = target_offset(src_off, src_addr, base);
    if (tb < 0) return;
    int saved = cur_how;
    cur_how = HOW_TABLE;
    long end = (long)rom_size;
    int good = 0;
    for (int i = 0; i < 512; i++) {
        long p = tb + (long)paso * i;
        /* Se corta al llegar a código. Pero no si la ranura solo está marcada porque OTRA tabla apuntó ahí: una tabla vecina
         * leída una entrada de más toma la primera instrucción de la rutina que le sigue como desplazamiento (sfzch: la de
         * $0294B8 da con $02A4E6, dentro de la de $02A4E4, que se quedaba en una entrada) */
        if (p + 2 > end || (i && is_ins[p >> 1] && origin[p >> 1] != ORG_SPEC && how_at[p >> 1] != HOW_TABLE)) break;
        u32 t = (base + sx16(romw((size_t)p))) & 0xFFFFFF;
        long to = target_offset(src_off, src_addr, t);
        if (to < 0 || !(is_ins[to >> 1] || plausible((u32)to, t, 0))) break;
        if (to > tb && to < end) end = to;              /* la tabla termina antes de la primera rutina */
        push_work((u32)to, t);
        good++;
    }
    if (verbose) printf("  $%06X: tabla de desplazamientos en $%06X, %d entradas\n", src_addr, base, good);
    if (good) { stat_tables++; stat_table_entries += (unsigned)good; }
    cur_how = saved;
}

/* Tabla de saltos hecha de instrucciones (bra.w / bra.s / jmp, todas del mismo largo) */
static int scan_branch_table(u32 src_off, u32 src_addr, u32 base)
{
    long tb = target_offset(src_off, src_addr, base);
    if (tb < 0) return 0;
    int saved = cur_how;
    cur_how = HOW_TABLE;
    int size = 0, good = 0;
    for (int i = 0; i < 256; i++) {
        long p = tb + (long)i * size;
        if (p + 2 > (long)rom_size) break;
        u16 w = romw((size_t)p);
        int s = w == 0x6000 ? 4 : w == 0x4EF9 ? 6 : w == 0x4EF8 ? 4 : ((w & 0xFF00) == 0x6000 && !(w & 1)) ? 2 : 0;
        if (!s) break;
        if (!size) size = s;
        if (s != size) break;
        u32 a = (base + (u32)(i * size)) & 0xFFFFFF;
        u32 t = s == 6 ? roml((size_t)p + 2) : s == 4 && w == 0x4EF8 ? sx16(romw((size_t)p + 2)) :
                a + 2 + (s == 4 ? sx16(romw((size_t)p + 2)) : sx8(w & 0xFF));
        long to = target_offset((u32)p, a, t);
        if (to < 0 || !(is_ins[to >> 1] || plausible((u32)to, t & 0xFFFFFF, 0))) break;
        push_work((u32)p, a);
        good++;
    }
    if (verbose) printf("  $%06X: tabla de saltos en $%06X, %d entradas\n", src_addr, base, good);
    if (good) { stat_tables++; stat_table_entries += (unsigned)good; }
    cur_how = saved;
    return good;
}

/* Tabla de punteros de 32 bits (movea.l tbl(pc,d0.w),a0 / jmp (a0)). Las dos primeras pueden no ser punteros: hay despachadores
 * cuyo índice empieza en 4 u 8 (la tarea 0 no existe) y en ese hueco está el final de la rutina de antes (sf2hf, $0B91A4) */
static void scan_ptr_table(u32 src_off, u32 src_addr, u32 base)
{
    long tb = target_offset(src_off, src_addr, base);
    if (tb < 0) return;
    int saved = cur_how;
    cur_how = HOW_TABLE;
    int good = 0;
    for (int i = 0; i < 256; i++) {
        long p = tb + 4 * i;
        if (p + 4 > (long)rom_size || (i && is_ins[p >> 1] && origin[p >> 1] != ORG_SPEC)) break;
        u32 t = roml((size_t)p);
        long to = t >> 24 || t >= ROM_LINEAR ? -1 : gen_code_offset(t);
        if (to < 0 || !(is_ins[to >> 1] || plausible((u32)to, t, 0))) {
            if (!good && i < 2) continue;
            break;
        }
        push_work((u32)to, t);
        good++;
    }
    if (verbose) printf("  $%06X: tabla de punteros en $%06X, %d entradas\n", src_addr, base, good);
    if (good) { stat_tables++; stat_table_entries += (unsigned)good; }
    cur_how = saved;
}

/* JMP/JSR con un operando que no es constante: ¿de qué tabla sale el destino? */
/* ¿La tabla de desplazamientos es de registros de dos palabras? Otra MOVE.W de las de antes lee base+2 con su índice
 * (sf2hf, $0840B6: move.w tbl(pc,d0.w),d1 / move.w tbl+2(pc,d0.w),d0 / ... / jmp tbl(pc,d1.w)) */
static int tabla_de_pares(int h, u32 base)
{
    for (int i = h - 1; i >= 0 && i >= h - 8; i--) {
        u32 o = hist[i], b;
        u16 op = romw(o);
        int smode = op >> 3 & 7, sreg = op & 7;
        if ((op & 0xF000) != 0x3000 || !((smode == 7 && sreg == 3) || smode == 6)) continue;
        if (indexed_base(i, smode, sreg, romw(o + 2), ins_addr[o >> 1] + 2, &b) && b == base + 2) return 1;
    }
    return 0;
}

static void analyze_indirect(u32 off, u32 addr, u16 op)
{
    int mode = op >> 3 & 7, reg = op & 7, h = nhist - 1;      /* hist[h] es este JMP/JSR */
    u16 x = romw(off + 2);
    stat_ind++;
    if ((mode == 7 && reg == 3) || mode == 6) {
        u32 base, tbase, k;
        if (mode == 6 && !known_areg(h, reg, &k) && loaded_from_table(h, 1, reg, &tbase) == 2) {
            long pt = target_offset(off, addr, tbase);
            for (int i = 0; pt >= 0 && i < 64 && pt + 4 * (long)i + 4 <= (long)rom_size; i++) {
                u32 t = roml((size_t)pt + 4 * (size_t)i);
                if (t >> 24 || (t & 1) || target_offset(off, addr, t) < 0) break;
                int dup = 0;
                for (int j = 0; j < i && !dup; j++) dup = roml((size_t)pt + 4 * (size_t)j) == t;
                if (!dup) scan_offset_table(off, addr, t, 2);
            }
            return;
        }
        if (!indexed_base(h, mode, reg, x, addr + 2, &base)) return;
        int sz = loaded_from_table(h, (x & 0x8000) != 0, x >> 12 & 7, &tbase);
        if (sz == 1 && tbase == base) scan_offset_table(off, addr, base, tabla_de_pares(h, base) ? 4 : 2);
        else if (!scan_branch_table(off, addr, base)) {
            /* jmp blk(pc,d4.w) sin tabla: se entra a la mitad de un bloque desenrollado; el bloque es código */
            long tb = target_offset(off, addr, base);
            if (tb >= 0 && !is_ins[tb >> 1] && plausible((u32)tb, base, 0)) {
                int saved = cur_how;
                cur_how = HOW_TABLE;
                push_work((u32)tb, base);
                cur_how = saved;
            }
        }
        return;
    }
    if (mode == 2 || mode == 5) {
        u32 d = mode == 5 ? sx16(x) : 0, base, k;
        int sz = loaded_from_table(h, 1, reg, &base);
        if (sz == 2) { scan_ptr_table(off, addr, base); return; }
        /* lea tbl,a0 / move.w 0(a0,d0.w),d0 / lea 0(a0,d0.w),a0 / jsr (a0): desplazamientos desde tbl */
        for (int i = h - 1; !sz && i >= 0 && i >= h - 10; i--) {
            u32 o = hist[i];
            if (!writes_areg(o, reg)) continue;
            u16 lop = romw(o);
            int lm = lop >> 3 & 7, lr = lop & 7;
            if (m68k_decode(lop) == K_LEA && (lm == 6 || (lm == 7 && lr == 3))) {
                u16 lx = romw(o + 2);
                u32 b, tb;
                if (indexed_base(i, lm, lr, lx, ins_addr[o >> 1] + 2, &b) &&
                    loaded_from_table(i, (lx & 0x8000) != 0, lx >> 12 & 7, &tb) == 1 && tb == b) {
                    scan_offset_table(off, addr, b, 2);
                    return;
                }
            }
            break;
        }
        if (!sz && known_areg(h, reg, &k)) {                       /* lea rutina,a0 / jmp (a0) */
            int saved = cur_how;
            cur_how = HOW_TABLE;
            follow(off, addr, k + d);
            cur_how = saved;
        }
    }
}

/* Un despachador que recibe la tabla de punteros en un registro de direcciones (en TMNT2, el de 0x036392: move.b 5(a0),d0 / ext.w d0 /
 * lsl.w #2,d0 / movea.l 0(a6,d0.w),a6 / jmp (a6), al que llaman más de 300 sitios con LEA tabla,a6). Se reconoce la forma
 * movea.l 0(An,Dm.w),An / jmp (An) entre las primeras instrucciones del destino. Devuelve An, o -1 */
static int dispatcher_areg(u32 off)
{
    for (int i = 0; i < 8 && off + 6 <= rom_size; i++) {
        u16 op = romw(off), x = romw(off + 2);
        int an = op & 7;
        if ((op & 0xF1F8) == 0x2070 && (op >> 9 & 7) == an && (x & 0x88FF) == 0 && romw(off + 4) == (u16)(0x4ED0 | an)) return an;
        int kind = m68k_decode(op);
        if (kind == K_ILLEGAL || kind == K_JMP || kind == K_JSR || kind == K_RTS || kind == K_RTE || kind == K_BCC) return -1;
        off += (u32)ins_len(off);
    }
    return -1;
}

/* MOVE.L #rutina,... / MOVEA.L #rutina,An / PEA rutina / LEA rutina,An: un puntero a código que se guarda */
static void immediate_pointer(u32 off, u32 addr, u16 op)
{
    u32 t;
    if ((op >> 12) == 2 && (op & 0x3F) == 0x3C && (op >> 6 & 7) != 0) t = roml(off + 2);     /* no a un Dn */
    else if (op == 0x4879) t = roml(off + 2);
    else if (op == 0x487A) t = addr + 2 + sx16(romw(off + 2));
    else if ((op & 0xF1FF) == 0x41FA) t = addr + 2 + sx16(romw(off + 2));     /* LEA d16(PC),An */
    else if ((op & 0xF1FF) == 0x41F9) t = roml(off + 2);                     /* LEA (xxx).l,An */
    else return;
    if (t >> 24 || t >= ROM_LINEAR || t < placa->codigo_desde || (t & 1)) return;
    long to = gen_code_offset(t);
    u32 len = (u32)ins_len(off);
    int next_state = (op >> 12) == 2 && off + len + 2 <= rom_size && romw(off + len) == 0x4E75 &&
                     t >= addr + len + 2 && t <= addr + len + 2 + 16;
    if (to < 0 || is_ins[to >> 1] || !plausible((u32)to, t, !next_state)) return;
    int saved = cur_how;
    cur_how = HOW_IMM;
    push_work((u32)to, t);
    stat_imm++;
    cur_how = saved;
}

/* Tablas de punteros sueltas: cuatro o más largos con el mismo paso que apuntan a algo con pinta de rutina */
static void scan_pointer_runs(void)
{
    cur_how = HOW_RUN;
    cur_from = NO_PARENT;
    size_t lim = prog_size < ROM_LINEAR ? prog_size : ROM_LINEAR;
    u8 *ok = calloc(lim / 2 + 1, 1);     /* 0 sin calcular, 1 sí, 2 no */
    if (!ok) die("sin memoria");
    for (int stride = 4; stride <= 8; stride += 2) {
        for (size_t start = placa->codigo_desde; start < placa->codigo_desde + (size_t)stride && start + 4 <= lim; start += 2) {
            int run = 0;
            for (size_t o = start; o + 4 <= lim; o += (size_t)stride) {
                if (!ok[o >> 1]) {
                    u32 v = roml(o);
                    long to = -1;
                    if (!(v >> 24) && v >= placa->codigo_desde && v < lim && !(v & 1)) to = gen_code_offset(v);
                    ok[o >> 1] = to >= 0 && (is_ins[to >> 1] || plausible((u32)to, v, 1)) ? 1 : 2;
                }
                if (ok[o >> 1] != 1) { run = 0; continue; }
                run++;
                if (run < 4) continue;
                if (run == 4) stat_runs++;
                for (int k = run == 4 ? 3 : 0; k >= 0; k--) {
                    u32 kv = roml(o - (size_t)k * (size_t)stride);
                    push_work((u32)gen_code_offset(kv), kv);
                    stat_run_entries++;
                }
            }
        }
    }
    free(ok);
}

/* Anclas de máquinas de estados: move.l #X,(An) o move.l #X,d16(An) donde X es la instrucción que sigue */
static void scan_state_anchors(void)
{
    cur_how = HOW_IMM;
    cur_from = NO_PARENT;
    size_t lim = prog_size < ROM_LINEAR ? prog_size : ROM_LINEAR;
    for (size_t o = placa->codigo_desde; o + 8 <= lim; o += 2) {
        u16 op = romw(o);
        u32 len;
        if ((op & 0xF1FF) == 0x20BC) len = 6;                           /* move.l #imm,(An) */
        else if ((op & 0xF1FF) == 0x217C) len = 8;                      /* move.l #imm,d16(An) */
        else continue;
        u32 addr = (u32)o, t = roml(o + 2);
        int ok = t == addr + len;
        if (!ok && o + len + 2 <= lim && romw(o + len) == 0x4E75) ok = t >= addr + len + 2 && t <= addr + len + 2 + 16;
        if (!ok || is_ins[o >> 1]) continue;
        stat_imm++;
        push_work((u32)o, addr);
    }
}

/* Después de un final de rutina (RTS, JMP, BRA...) suele empezar otra: si lo que sigue parece código, se toma */
static void after_end(u32 off, u32 addr, int len)
{
    if (!use_spec) return;
    u32 n = off + (u32)len, a = addr + (u32)len;
    if (n + 2 > rom_size || (n ^ off) & ~(BANK_SIZE - 1) || is_ins[n >> 1]) return;
    if (!plausible(n, a, 1)) return;
    int saved = cur_how;
    cur_how = HOW_AFTER;
    push_work(n, a);
    stat_after++;
    cur_how = saved;
}

/* Sigue una cadena de instrucciones desde (off, addr) hasta un salto sin vuelta */
/* Tras una rama, los registros vienen de antes de ella: la historia del recorrido se reconstruye desde el salto, para
 * reconocer una tabla que se carga antes de un beq y se salta después (sf2hf, $0840B6 y $0840DC). Solo por el flujo del
 * programa: se corta en lo que se sembró desde una tabla o desde una llamada */
static void hist_desde(u32 from)
{
    u32 antes[12];
    int n = 0;
    for (u32 o = from; o != NO_PARENT && n < 12; o = parent[o >> 1]) {
        antes[n++] = o;
        int h = how_at[o >> 1];
        if (h != HOW_LINEAR && h != HOW_BRANCH && h != HOW_JMP) break;
    }
    while (n) hist_push(antes[--n]);
}

static void walk(Work wk)
{
    u32 off = wk.off, addr = wk.addr, prev = NO_PARENT;
    nhist = 0;
    if (wk.from != NO_PARENT && (wk.how == HOW_BRANCH || wk.how == HOW_JMP)) hist_desde(wk.from);
    for (;;) {
        if ((off & 1) || off + 2 > rom_size || (addr & 1)) return;
        if (is_ins[off >> 1]) return;
        u16 op = romw(off);
        int kind = m68k_decode(op);
        int len = ins_len(off);
        if (off + (u32)len > rom_size) return;
        /* un opcode inválido seguido del flujo son datos (salvo ILLEGAL a propósito o si lo dice la traza) */
        if (kind == K_ILLEGAL && op != 0x4AFC && wk.how != HOW_TRACE) return;
        is_ins[off >> 1] = 1;
        ins_addr[off >> 1] = addr;
        stat_insns++;
        stat_bytes += (unsigned)len;
        if (prev == NO_PARENT) {
            parent[off >> 1] = wk.from;
            how_at[off >> 1] = wk.how;
            origin[off >> 1] = wk.how == HOW_TRACE ? ORG_TRACE : wk.how == HOW_TABLE ? ORG_TABLE :
                               wk.how == HOW_RUN || wk.how == HOW_IMM || wk.how == HOW_AFTER ? ORG_SPEC :
                               wk.from != NO_PARENT ? origin[wk.from >> 1] : ORG_FLOW;
        } else {
            parent[off >> 1] = prev;
            how_at[off >> 1] = HOW_LINEAR;
            origin[off >> 1] = origin[prev >> 1];
        }
        prev = off;
        cur_from = off;
        hist_push(off);
        u32 next = addr + (u32)len;
        switch (kind) {
        case K_BCC: {
            u32 d8 = op & 0xFF;
            u32 to = addr + 2 + (d8 ? sx8(d8) : sx16(romw(off + 2)));
            int cc = op >> 8 & 15;
            cur_how = cc == 0 ? HOW_JMP : cc == 1 ? HOW_JSR : HOW_BRANCH;
            follow(off, addr, to);
            if (cc == 0) { after_end(off, addr, len); return; }     /* BRA */
            break; }
        case K_DBCC:
            cur_how = HOW_BRANCH;
            follow(off, addr, addr + 2 + sx16(romw(off + 2)));
            break;
        case K_JMP: case K_JSR: {
            long t = jump_target(off, addr, op);
            cur_how = kind == K_JMP ? HOW_JMP : HOW_JSR;
            if (t >= 0) {
                follow(off, addr, (u32)t);
                /* LEA tabla,An / JMP despachador: la tabla la usa el destino, así que se siembra desde el sitio que la pasa */
                long to = use_tables && nhist > 1 ? target_offset(off, addr, (u32)t) : -1;
                int an = to >= 0 ? dispatcher_areg((u32)to) : -1;
                if (an >= 0 && romw(hist[nhist - 2]) == (u16)(0x41F9 | an << 9)) scan_ptr_table(off, addr, roml(hist[nhist - 2] + 2));
            }
            else if (use_tables) analyze_indirect(off, addr, op);
            if (kind == K_JMP) { after_end(off, addr, len); return; }
            break; }
        case K_RTS: case K_RTE: case K_RTR:
            after_end(off, addr, len);
            return;
        case K_ILLEGAL: case K_LINEA: case K_LINEF:
            return;
        case K_MOVE: case K_MOVEA: case K_PEA: case K_LEA:
            if (use_spec) immediate_pointer(off, addr, op);
            break;
        default:
            break;
        }
        long t = target_offset(off, addr, next);
        if (t < 0) return;
        off = (u32)t;
        addr = next;
    }
}

static void drain(void)
{
    while (sure.n || spec.n) {
        if (sure.n) walk(sure.w[--sure.n]);
        else walk(spec.w[--spec.n]);
    }
}

/* Recorre todo lo pendiente; las tablas sueltas pueden agregar más y se repite */
static void discover(void)
{
    int runs_done = 0, anchors_done = 0;
    for (;;) {
        drain();
        unsigned before = stat_insns;
        if (use_spec && use_tables && !runs_done) { runs_done = 1; scan_pointer_runs(); }
        if (use_spec && !anchors_done) { anchors_done = 1; scan_state_anchors(); }
        drain();
        if (stat_insns == before) break;
    }
    cur_from = NO_PARENT;
}

static void seed(u32 off, u32 addr, int how)
{
    cur_from = NO_PARENT;
    cur_how = how;
    stat_seeds++;
    push_work(off, addr);
}

/* Las semillas son los vectores de excepción que apuntan al programa (los que valen 0 no se usan) */
static void seed_vectors(void)
{
    for (int v = 1; v < placa->vectores && (size_t)v * 4 + 4 <= rom_size; v++) {
        u32 a = roml((size_t)v * 4) & 0xFFFFFF;
        long off = (a & 1) || a < placa->codigo_desde ? -1 : gen_code_offset(a);
        if (off < 0) continue;
        if (verbose) printf("vector %2d = $%06X\n", v, a);
        seed((u32)off, a, HOW_VECTOR);
    }
}

/* Traza del intérprete: una línea "BB:DDDDDD" (hexadecimal) por instrucción de ROM ejecutada. BB es la ventana de 512 KB de la
 * dirección, como en GENRecomp; aquí basta con la dirección. */
static void load_trace(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) die("no se pudo abrir la traza %s", path);
    char line[128];
    while (fgets(line, sizeof line, f)) {
        unsigned long bank, addr;
        if (sscanf(line, "%lx:%lx", &bank, &addr) != 2) continue;
        (void)bank;
        if (addr < rom_size && !(addr & 1)) {
            if (!is_ins[addr >> 1]) stat_trace++;
            seed((u32)addr, (u32)addr, HOW_TRACE);
        }
    }
    fclose(f);
}

/* ------------------------------------------------------------------ */
/* Partición en funciones y emisión                                    */
/* ------------------------------------------------------------------ */

typedef struct { u32 lo, hi; unsigned n; } Func;     /* lo, hi: primera y última instrucción (desplazamientos) */
static Func *funcs;
static size_t nfuncs;
static u32 *fn_of;                  /* por palabra de ROM: índice de función + 1 */

static void partition(void)
{
    size_t cap = 0;
    fn_of = calloc(rom_size / 2 + 1, sizeof *fn_of);
    if (!fn_of) die("sin memoria");
    size_t i = 0;
    while (i < rom_size) {
        if (!is_ins[i >> 1]) { i += 2; continue; }
        if (nfuncs == cap) {
            cap = cap ? cap * 2 : 256;
            funcs = realloc(funcs, cap * sizeof *funcs);
            if (!funcs) die("sin memoria");
        }
        Func *f = &funcs[nfuncs++];
        *f = (Func){ (u32)i, (u32)i, 1 };
        fn_of[i >> 1] = (u32)nfuncs;
        size_t j = i + 2;
        while (j < rom_size && j / BANK_SIZE == i / BANK_SIZE && f->n < FUNC_MAX_INS) {
            if (is_ins[j >> 1]) {
                fn_of[j >> 1] = (u32)nfuncs;
                f->n++;
                f->hi = (u32)j;
                j += 2;
            } else {
                /* un hueco: se acepta si es corto y sigue código en el mismo banco */
                size_t k = j;
                while (k < rom_size && !is_ins[k >> 1] && k - j < FUNC_MAX_GAP && k / BANK_SIZE == i / BANK_SIZE) k += 2;
                if (k >= rom_size || !is_ins[k >> 1] || k / BANK_SIZE != i / BANK_SIZE) break;
                j = k;
            }
        }
        i = j;
    }
}

static const char *kind_name(int k)
{
    static const char *n[K_COUNT] = {
        "ILLEGAL", "LINEA", "LINEF", "IMM", "ICCR", "ISR", "BIT", "MOVEP", "MOVE", "MOVEA", "UNARY", "MOVEFSR",
        "MOVETCCR", "MOVETSR", "CHK", "LEA", "NBCD", "SWAP", "PEA", "EXT", "MOVEM", "MOVEMR", "TST", "TAS",
        "TRAP", "LINK", "UNLK", "MUSP", "RESET", "NOP", "STOP", "RTE", "RTS", "TRAPV", "RTR", "JSR", "JMP",
        "QUICK", "SCC", "DBCC", "BCC", "MOVEQ", "ALU", "ALUA", "MUL", "DIV", "BCD", "ADDX", "CMPM", "EXG",
        "SHIFTR", "SHIFTM",
    };
    return n[k];
}

/* ¿La instrucción en `target` (vista desde off) es de la misma función? */
static long in_func(u32 off, u32 target)
{
    target &= 0xFFFFFF;
    if (target & 1) return -1;
    long t = gen_code_offset(target);
    if (t < 0 || (u32)t / BANK_SIZE != off / BANK_SIZE) return -1;
    if (!is_ins[t >> 1] || ins_addr[t >> 1] != target || fn_of[t >> 1] != fn_of[off >> 1]) return -1;
    return t;
}

static void emit_ins(FILE *f, u32 off)
{
    u32 addr = ins_addr[off >> 1];
    u16 op = romw(off);
    int kind = m68k_decode(op), n = m68k_ext_words(op);
    u32 next = (addr + 2 + 2 * (u32)n) & 0xFFFFFF;

    char dis[96];
    disasm_at(off, addr, dis, sizeof dis);
    fprintf(f, "L_%06X: /* $%06X  %s */\n", off, addr, dis);
    if (n) {
        fprintf(f, "    { static const u16 e[%d] = {", n);
        for (int i = 0; i < n; i++) fprintf(f, "%s0x%04X", i ? ", " : " ", romw(off + 2 + 2 * (u32)i));
        fprintf(f, " };\n      npc = o_%04X(g, e, 0x%06X); }\n", op, addr);
    } else {
        fprintf(f, "    npc = o_%04X(g, noext, 0x%06X);\n", op, addr);
    }
    fprintf(f, "    AFTER(npc);\n");

    /* Sucesores conocidos dentro de la función */
    long succ[2];
    int ns = 0, fall = 1;
    switch (kind) {
    case K_BCC: {
        u32 d8 = op & 0xFF;
        u32 to = addr + 2 + (d8 ? sx8(d8) : sx16(romw(off + 2)));
        succ[ns++] = to;
        if ((op >> 8 & 15) <= 1) fall = 0;         /* BRA, BSR */
        break; }
    case K_DBCC: succ[ns++] = addr + 2 + sx16(romw(off + 2)); break;
    case K_JMP: case K_JSR: {
        long t = jump_target(off, addr, op);
        if (t >= 0) succ[ns++] = t;
        fall = 0;
        break; }
    case K_RTS: case K_RTE: case K_RTR: case K_ILLEGAL: case K_LINEA: case K_LINEF: case K_STOP:
        fall = 0;
        break;
    default: break;
    }
    if (fall) succ[ns++] = next;
    for (int i = 0; i < ns; i++) {
        long t = in_func(off, (u32)succ[i]);
        if (t >= 0) fprintf(f, "    if (npc == 0x%06X) goto L_%06X;\n", (u32)succ[i] & 0xFFFFFF, (u32)t);
    }
    fprintf(f, "    LEAVE(npc);\n");
}

static void emit_function(FILE *f, size_t idx)
{
    const Func *fn = &funcs[idx];
    fprintf(f, "/* ROM $%06X-$%06X (%u instrucciones) */\n", fn->lo, fn->hi, fn->n);
    fprintf(f, "int f_%06X(%s *g)\n{\n    M68k *c = &g->cpu;\n    u32 npc;\n    (void)c;\n    switch (c->pc) {\n", fn->lo,
            placa->tipo);
    for (u32 o = fn->lo; o <= fn->hi; o += 2)
        if (is_ins[o >> 1] && fn_of[o >> 1] == idx + 1)
            fprintf(f, "    case 0x%06X: goto L_%06X;\n", ins_addr[o >> 1], o);
    fprintf(f, "    default: return 0;\n    }\n");
    for (u32 o = fn->lo; o <= fn->hi; o += 2)
        if (is_ins[o >> 1] && fn_of[o >> 1] == idx + 1) emit_ins(f, o);
    fprintf(f, "}\n\n");
}

/* Un archivo de salida. Se escribe aparte (<nombre>.nuevo) y solo sustituye al que había si salió distinto: el que sale igual
 * conserva su fecha y el build no lo recompila. En binario, para que los bytes sean los mismos en todos los sistemas */
typedef struct {
    FILE *f;
    char path[1024], nuevo[1040];
} Salida;

static Salida open_out(const char *dir, const char *name)
{
    Salida s;
    snprintf(s.path, sizeof s.path, "%s/%s", dir, name);
    snprintf(s.nuevo, sizeof s.nuevo, "%s.nuevo", s.path);
    s.f = fopen(s.nuevo, "wb");
    if (!s.f) die("no se pudo crear %s", s.nuevo);
    return s;
}

static int mismo_contenido(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    int igual = fa && fb;
    for (size_t na = 1; igual && na;) {
        char ba[4096], bb[4096];
        na = fread(ba, 1, sizeof ba, fa);
        size_t nb = fread(bb, 1, sizeof bb, fb);
        igual = na == nb && !memcmp(ba, bb, na) && !ferror(fa) && !ferror(fb);
    }
    if (fa) fclose(fa);
    if (fb) fclose(fb);
    return igual;
}

static void close_out(Salida *s)
{
    int mal = ferror(s->f);
    if (fclose(s->f) != 0 || mal) {
        remove(s->nuevo);
        die("no se pudo escribir %s", s->nuevo);
    }
    if (mismo_contenido(s->nuevo, s->path)) {
        remove(s->nuevo);
        return;
    }
    remove(s->path);                    /* en Windows, rename no sustituye a un archivo que ya existe */
    if (rename(s->nuevo, s->path) != 0) die("no se pudo crear %s", s->path);
}

static void make_dir(const char *path)
{
    char tmp[1024];
    snprintf(tmp, sizeof tmp, "%s", path);
    for (char *p = tmp + 1; *p; p++)
        if (*p == '/' || *p == '\\') { char s = *p; *p = 0; MKDIR(tmp); *p = s; }
    MKDIR(tmp);
}

static void emit_header(const char *dir)
{
    char nombre[64];
    snprintf(nombre, sizeof nombre, "%s_gen.h", placa->prefijo);
    Salida s = open_out(dir, nombre);
    FILE *h = s.f;
    /* Cada código de operación que aparece en un archivo tiene ahí su función, con la k_* en línea y el código constante: el
     * compilador resuelve la decodificación y queda la instrucción sola. En línea en cada instrucción no se puede: con ~400 por
     * función clang se queda sin memoria */
    fprintf(h, "/* Generado por %s: no editar. */\n#ifndef M68K_GEN_SALIDA_H\n#define M68K_GEN_SALIDA_H\n"
               "#include \"m68k_ops.h\"\n#include \"%s_recomp.h\"\n\n"
               "#define OP(op, familia) \\\n"
               "    static __attribute__((noinline)) u32 o_##op(%s *g, const u16 *e, u32 pc) { return k_##familia(g, 0x##op, e, pc); }\n\n",
            placa->programa, placa->prefijo, placa->tipo);
    for (size_t i = 0; i < nfuncs; i++) fprintf(h, "int f_%06X(%s *g);\n", funcs[i].lo, placa->tipo);
    fprintf(h, "\n#endif\n");
    close_out(&s);
}

/* Los códigos de operación de las funciones [lo, hi), cada uno con su OP(), en orden */
static void emit_ops(FILE *f, size_t lo, size_t hi)
{
    static u8 usado[65536];
    memset(usado, 0, sizeof usado);
    for (size_t i = lo; i < hi; i++)
        for (u32 o = funcs[i].lo; o <= funcs[i].hi; o += 2)
            if (is_ins[o >> 1] && fn_of[o >> 1] == i + 1) usado[romw(o)] = 1;
    for (u32 op = 0; op < 65536; op++)
        if (usado[op]) fprintf(f, "OP(%04X, %s)\n", op, kind_name(m68k_decode((u16)op)));
    fprintf(f, "\n");
}

/* Las funciones van en M68K_GEN_ARCHIVOS archivos, en orden: el reparto es por número de funciones */
static void emit_code(const char *dir)
{
    for (unsigned part = 0; part < M68K_GEN_ARCHIVOS; part++) {
        char name[64];
        snprintf(name, sizeof name, "code_%02u.c", part);
        Salida s = open_out(dir, name);
        FILE *f = s.f;
        fprintf(f, "/* Generado por %s: no editar. */\n#include \"%s_gen.h\"\n\n"
                   "static const u16 noext[1] __attribute__((unused));   /* instrucciones sin palabras de extensión */\n\n",
                placa->programa, placa->prefijo);
        size_t lo = nfuncs * part / M68K_GEN_ARCHIVOS, hi = nfuncs * (part + 1) / M68K_GEN_ARCHIVOS;
        emit_ops(f, lo, hi);
        for (size_t i = lo; i < hi; i++) emit_function(f, i);
        close_out(&s);
    }
}

/* El despachador: por función, su rango y la tabla de páginas de 1 KB, para encontrar la función de un PC */
static void emit_dispatch(const char *dir)
{
    Salida s = open_out(dir, "dispatch.c");
    FILE *f = s.f;
    size_t nf = nfuncs ? nfuncs : 1;
    fprintf(f, "/* Generado por %s: no editar. */\n#include \"%s_gen.h\"\n\n#define NFUNCS %zu\n\n", placa->programa,
            placa->prefijo, nfuncs);
    fprintf(f, "static const u32 f_lo[%zu] = {", nf);
    for (size_t i = 0; i < nfuncs; i++) fprintf(f, "%s0x%X,", i % 8 ? "" : "\n    ", funcs[i].lo);
    if (!nfuncs) fprintf(f, "0");
    fprintf(f, "\n};\nstatic const u32 f_hi[%zu] = {", nf);
    for (size_t i = 0; i < nfuncs; i++) fprintf(f, "%s0x%X,", i % 8 ? "" : "\n    ", funcs[i].hi);
    if (!nfuncs) fprintf(f, "0");
    fprintf(f, "\n};\nstatic const RecompFn f_fn[%zu] = {", nf);
    for (size_t i = 0; i < nfuncs; i++) fprintf(f, "%sf_%06X,", i % 4 ? "" : "\n    ", funcs[i].lo);
    if (!nfuncs) fprintf(f, "0");
    size_t pages = (rom_size + 1023) >> 10;
    fprintf(f, "\n};\n\n/* Por KB de ROM: la primera función cuya última instrucción está en él o después */\n");
    fprintf(f, "static const u32 page_first[%zu] = {", pages);
    size_t fi = 0;
    for (size_t p = 0; p < pages; p++) {
        while (fi < nfuncs && funcs[fi].hi < p * 1024) fi++;
        fprintf(f, "%s%zu,", p % 16 ? "" : "\n    ", fi);
    }
    fprintf(f, "\n};\n\n");
    /* Las copias en RAM solo valen mientras la memoria tenga lo que se tradujo. Se mira función por función: una copia
     * puede traer variables entre el código, que cambian al correr (sf2koryu y sf2m6) */
    for (int i = 0; i < ncopias; i++) {
        fprintf(f, "static const u16 copia_%d[%u] = {", i, copia[i].largo / 2);
        for (u32 k = 0; k < copia[i].largo / 2; k++)
            fprintf(f, "%s0x%04X,", k % 8 ? "" : "\n    ", romw(copia[i].destino + 2 * k));
        fprintf(f, "\n};\n\n");
    }
    if (ncopias) {
        /* Dónde acaba cada función, contando las palabras de extensión de su última instrucción */
        fprintf(f, "static const u32 f_fin[%zu] = {", nf);
        for (size_t i = 0; i < nfuncs; i++)
            fprintf(f, "%s0x%X,", i % 8 ? "" : "\n    ",
                    funcs[i].hi + 2 + 2 * (u32)m68k_ext_words(romw(funcs[i].hi)));
        if (!nfuncs) fprintf(f, "0");
        fprintf(f, "\n};\n\nstatic int en_copia(%s *g, u32 lo, u32 fin)\n{\n", placa->tipo);
        for (int i = 0; i < ncopias; i++)
            fprintf(f, "    if (lo - 0x%Xu < 0x%Xu) {\n"
                       "        for (u32 a = lo; a < fin && a < 0x%Xu; a += 2)\n"
                       "            if (m68k_peek16(g, a) != copia_%d[(a - 0x%Xu) / 2]) return 0;\n"
                       "        return 1;\n    }\n", copia[i].destino, copia[i].largo,
                    copia[i].destino + copia[i].largo, i, copia[i].destino);
        fprintf(f, "    return 0;\n}\n\n");
    }
    fprintf(f, "RecompFn recomp_lookup(%s *g, u32 pc)\n{\n"
               "    if (pc & 1) return ram_lookup(g, pc);\n", placa->tipo);
    fprintf(f, "    if (pc >= 0x%zXu", prog_size);
    for (int i = 0; i < ncopias; i++) fprintf(f, " && pc - 0x%Xu >= 0x%Xu", copia[i].destino, copia[i].largo);
    fprintf(f, ") return ram_lookup(g, pc);\n"
               "    u32 i = page_first[pc >> 10];\n"
               "    while (i < NFUNCS && f_hi[i] < pc) i++;\n");
    if (ncopias)
        fprintf(f, "    if (pc >= 0x%zXu && i < NFUNCS && f_lo[i] <= pc && !en_copia(g, f_lo[i], f_fin[i]))\n"
                   "        return ram_lookup(g, pc);\n", prog_size);
    fprintf(f, "    return (i < NFUNCS && f_lo[i] <= pc) ? f_fn[i] : 0;\n}\n");
    close_out(&s);
}

/* ------------------------------------------------------------------ */
/* Programa principal                                                  */
/* ------------------------------------------------------------------ */

static void uso(FILE *f)
{
    fprintf(f, "uso: %s <carpeta del set padre %s> -o <carpeta de salida> [--set NOMBRE] [--trace archivo]... [--no-tables] "
               "[--no-spec] [-v]\n"
               "     %s --imagen ARCHIVO -o <carpeta de salida> ...   (una imagen cruda del programa, sin ROM de ningún juego)\n",
            placa->programa, placa->set_padre, placa->programa);
}

/* La imagen que se analiza: el programa y, cada una en su dirección de RAM, las rutinas que el programa arma allí */
static void poner_copias(void)
{
    ncopias = placa->copias(rom, prog_size, copia);
    size_t fin = prog_size;
    int n = 0;
    for (int i = 0; i < ncopias; i++) {
        M68kGenCopia c = copia[i];
        c.largo &= ~(uint32_t)1;
        if (!c.largo || c.largo > sizeof c.bytes || (c.destino & 1) || c.destino < prog_size || c.destino + c.largo > 0x1000000u)
            continue;
        int choca = 0;                  /* dos rutinas en el mismo sitio: se traduce la primera y la otra se interpreta */
        for (int j = 0; j < n && !choca; j++)
            choca = c.destino < copia[j].destino + copia[j].largo && copia[j].destino < c.destino + c.largo;
        if (choca) continue;
        copia[n++] = c;
        if (c.destino + c.largo > fin) fin = c.destino + c.largo;
    }
    ncopias = n;
    if (!n) return;
    uint8_t *imagen = calloc(fin, 1);
    if (!imagen) die("sin memoria");
    memcpy(imagen, rom, prog_size);
    for (int i = 0; i < n; i++) memcpy(imagen + copia[i].destino, copia[i].bytes, copia[i].largo);
    rom = imagen;
    rom_size = fin;
}

int m68k_gen(int argc, char **argv, const M68kGenPlaca *p)
{
    placa = p;
    const char *carpeta = NULL, *out = NULL, *set = NULL, *imagen = NULL;
    const char *traces[64];
    int ntraces = 0;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "-h") || !strcmp(a, "--help")) { uso(stdout); return 0; }
        if (!strcmp(a, "-v")) { verbose = 1; continue; }
        if (!strcmp(a, "--no-tables")) { use_tables = 0; continue; }
        if (!strcmp(a, "--no-spec")) { use_spec = 0; continue; }
        if (i + 1 < argc && !strcmp(a, "-o")) { out = argv[++i]; continue; }
        if (i + 1 < argc && !strcmp(a, "--set")) { set = argv[++i]; continue; }
        if (i + 1 < argc && !strcmp(a, "--imagen")) { imagen = argv[++i]; continue; }
        if (i + 1 < argc && !strcmp(a, "--trace")) {
            if (ntraces == 64) die("demasiadas trazas");
            traces[ntraces++] = argv[++i];
            continue;
        }
        if (a[0] == '-') { fprintf(stderr, "opción desconocida: %s\n", a); uso(stderr); return 2; }
        if (carpeta) { fprintf(stderr, "argumento de más: %s\n", a); return 2; }
        carpeta = a;
    }
    if ((!carpeta) == (!imagen) || !out) { uso(stderr); return 2; }
    if (!set) set = imagen ? "imagen" : placa->set_padre;

    char err[1200] = "";
    if (placa->cargar(carpeta, set, imagen, &rom, &rom_size, err, sizeof err) != 0) {
        fprintf(stderr, "%s: %s\n", placa->programa, err);
        return 1;
    }
    rom_size &= ~(size_t)1;
    prog_size = rom_size;
    if (placa->copias) poner_copias();
    size_t words = rom_size / 2 + 1;
    is_ins = calloc(words, 1);
    ins_addr = calloc(words, sizeof *ins_addr);
    parent = malloc(words * sizeof *parent);
    how_at = calloc(words, 1);
    origin = calloc(words, 1);
    if (!is_ins || !ins_addr || !parent || !how_at || !origin) die("sin memoria");
    for (size_t i = 0; i < words; i++) parent[i] = NO_PARENT;
    printf("%s: programa de %zu KB, %s\n", set, prog_size / 1024,
           imagen ? "imagen sin verificar (--imagen)" : "carga verificada con CRC-32 y SHA-1");

    /* Primero sin traza, y después con las trazas que se le pasen */
    seed_vectors();
    for (int i = 0; i < ncopias; i++) {                 /* el programa llega a ellas con un salto calculado */
        seed(copia[i].destino, copia[i].destino, HOW_TABLE);
        printf("código que el programa arma en RAM: $%06X (%u bytes)\n", copia[i].destino, copia[i].largo);
    }
    discover();
    unsigned base_insns = stat_insns;
    for (int i = 0; i < ntraces; i++) load_trace(traces[i]);
    discover();
    printf("código: %u instrucciones (%u bytes, %.2f%% del programa)", stat_insns, stat_bytes,
           100.0 * stat_bytes / (double)prog_size);
    if (ntraces)
        printf(", %u más al repetir el descubrimiento con las trazas (%u entradas de traza sin descubrir antes)",
               stat_insns - base_insns, stat_trace);
    printf("\n");
    if (verbose)
        printf("semillas: %u; saltos indirectos: %u, destinos fuera del programa: %u; tablas: %u (%u entradas), "
               "tablas sueltas: %u (%u entradas), punteros inmediatos: %u, tras un final: %u\n", stat_seeds, stat_ind,
               stat_unresolved, stat_tables, stat_table_entries, stat_runs, stat_run_entries, stat_imm, stat_after);

    partition();
    make_dir(out);
    emit_header(out);
    emit_code(out);
    emit_dispatch(out);
    printf("%zu funciones en %s (%s_gen.h, code_00..%02d.c, dispatch.c)\n", nfuncs, out, placa->prefijo, M68K_GEN_ARCHIVOS - 1);
    return 0;
}
