/*
 * Despachador del Z80 de sonido. Usa el mismo modo que la CPU principal
 * (kruntime_mode): código recompilado (zgen.c), intérprete de referencia
 * (z80.c, solo si se compiló con SIMPSONS_WITH_INTERP) o validación lockstep
 * del código recompilado contra el intérprete.
 */
#include <stdio.h>
#include <string.h>

#include "kruntime.h"
#include "zgen.h"
#include "../machine/memlog.h"

uint8_t z80_szp[256];
uint8_t z80_sz[256];
static int s_tables;

void z80_init_tables(void)
{
    for (int i = 0; i < 256; i++) {
        int p = 0;
        for (int b = 0; b < 8; b++)
            p ^= (i >> b) & 1;
        z80_sz[i] = (uint8_t)((i & 0x80 ? FS : 0) | (i == 0 ? FZ : 0) | (i & (FX | FY)));
        z80_szp[i] = (uint8_t)(z80_sz[i] | (p ? 0 : FP));
    }
    s_tables = 1;
}

void z80_reset(Z80 *z)
{
    if (!s_tables)
        z80_init_tables();
    memset(z, 0, sizeof(*z));
    z->a = z->f = 0xFF;
    z->sp = 0xFFFF;
}

int z80_take_irq(Z80 *z)
{
    int c;
    if (z->nmi_at && z->total_cycles >= z->nmi_at) {
        z->nmi_at = 0;
        z->nmi_pending = 1;
    }
    if (z->nmi_pending) {
        z->nmi_pending = 0;
        if (z->halted) { z->halted = 0; z->pc++; }
        z->iff2 = z->iff1;
        z->iff1 = 0;
        z_push(z, z->pc);
        z->pc = 0x66;
        c = 11;
    } else if (z->irq_line && z->iff1 && !z->ei_delay) {
        if (z->halted) { z->halted = 0; z->pc++; }
        z->iff1 = z->iff2 = 0;
        if (z->irq_hold)
            z->irq_line = 0;
        z_push(z, z->pc);
        if (z->im == 2) {
            z->pc = z_rd16((uint16_t)(z->i << 8 | 0xFF));
            c = 19;
        } else {
            z->pc = 0x38;
            c = 13;
        }
    } else {
        return 0;
    }
    z->cycles -= c;
    z->total_cycles += (uint64_t)c;
    return c;
}

static ZFn s_map[0x8000];
static int s_ready;
static const ZEntry *s_ztab;
static int s_zn;
static char s_err[256];
static uint64_t s_zvalidated;
#ifdef SIMPSONS_WITH_INTERP
static uint16_t s_seq = 0xFFFF; /* pc que sigue a la última instrucción interpretada */
static uint16_t s_last;         /* pc de la última entrada despachada */
static uint8_t s_seen[0x8000];
#endif

static void zinit(void)
{
    memset(s_map, 0, sizeof s_map);
    for (int i = 0; i < s_zn; i++)
        s_map[s_ztab[i].pc & 0x7FFF] = s_ztab[i].fn;
    s_ready = 1;
}

/* Tabla del Z80 de la versión elegida (la llama kruntime_select_set). */
void zruntime_select(const struct ZEntry *table, int count)
{
    s_ztab = table;
    s_zn = count;
    s_ready = 0;
    s_err[0] = 0;
#ifdef SIMPSONS_WITH_INTERP
    memset(s_seen, 0, sizeof s_seen);
    s_seq = 0xFFFF;
#endif
}

int zruntime_blocks(void) { return s_zn; }
const char *zruntime_error(void) { return s_err[0] ? s_err : NULL; }
uint64_t zruntime_validated(void) { return s_zvalidated; }

#ifdef SIMPSONS_WITH_INTERP
static void note_missing(uint16_t pc, uint16_t from)
{
    if (pc >= 0x8000 || s_seen[pc])
        return;
    s_seen[pc] = 1;
    kruntime_note_key(0xFE0000u | pc, 0xFE0000u | from);
}

static int same_state(const Z80 *a, const Z80 *b, char *msg, size_t n)
{
#define CMP(fld) if (a->fld != b->fld) { snprintf(msg, n, #fld " recompilado=%X interpretado=%X", (unsigned)a->fld, (unsigned)b->fld); return 0; }
    CMP(a) CMP(f) CMP(b) CMP(c) CMP(d) CMP(e) CMP(h) CMP(l)
    CMP(a2) CMP(f2) CMP(b2) CMP(c2) CMP(d2) CMP(e2) CMP(h2) CMP(l2)
    CMP(ix) CMP(iy) CMP(sp) CMP(pc) CMP(i) CMP(r) CMP(iff1) CMP(iff2) CMP(im) CMP(halted)
    CMP(ei_delay) CMP(nmi_at) CMP(cycles) CMP(total_cycles) CMP(insns)
#undef CMP
    return 1;
}

/* Ejecuta el bloque grabando sus accesos a memoria; luego el intérprete
 * repite el mismo número de instrucciones sobre ese registro y se comparan
 * los estados. */
static void validate(Z80 *z, ZFn fn)
{
    Z80 s = *z;
    uint16_t pc0 = z->pc;
    g_memlog.mode = MEMLOG_RECORD;
    g_memlog.count = 0;
    g_memlog.pos = 0;
    g_memlog.error = 0;
    g_memlog.msg[0] = 0;
    fn(z);
    Z80 r = *z;
    uint64_t n = r.insns - s.insns;
    *z = s;
    g_memlog.mode = MEMLOG_REPLAY;
    for (uint64_t i = 0; i < n && !g_memlog.error; i++)
        z80_exec(z);
    g_memlog.mode = MEMLOG_OFF;
    char msg[160];
    if (g_memlog.error)
        snprintf(s_err, sizeof s_err, "Z80: divergencia en %04X: %s", pc0, g_memlog.msg);
    else if (g_memlog.pos != g_memlog.count)
        snprintf(s_err, sizeof s_err, "Z80: divergencia en %04X: el intérprete hizo %d accesos y el recompilado %d",
                 pc0, g_memlog.pos, g_memlog.count);
    else if (!same_state(&r, z, msg, sizeof msg))
        snprintf(s_err, sizeof s_err, "Z80: divergencia en %04X tras %u instrucciones: %s", pc0, (unsigned)n, msg);
    *z = r;
    s_zvalidated++;
}
#endif

static void run_fn(Z80 *z, ZFn fn)
{
#ifdef SIMPSONS_WITH_INTERP
    if (kruntime_mode() == KMODE_VALIDATE) {
        validate(z, fn);
        return;
    }
#endif
    fn(z);
}

int z80_run(Z80 *z, int cycles)
{
    if (!s_ready)
        zinit();
    uint64_t t0 = z->total_cycles;
    z->cycles += cycles;
    int mode = kruntime_mode();
    while (z->cycles > 0) {
        if (s_err[0]) {
            z->cycles = 0;
            break;
        }
        z80_take_irq(z);
        if (z->cycles <= 0)
            break;
#ifdef SIMPSONS_WITH_INTERP
        if (mode == KMODE_INTERP) {
            z80_exec(z);
            continue;
        }
#endif
        uint16_t pc = z->pc;
        ZFn fn = pc < 0x8000 ? s_map[pc] : NULL;
        if (fn) {
            if (z->ei_delay) {
                /* tras EI se ejecuta exactamente una instrucción antes de
                 * volver a mirar las interrupciones */
                int rest = z->cycles - 1;
                z->cycles = 1;
                z->ei_delay = 0; /* como z80_exec: se limpia al empezar la instrucción */
                run_fn(z, fn);
                z->cycles += rest;
            } else {
                run_fn(z, fn);
            }
#ifdef SIMPSONS_WITH_INTERP
            s_seq = 0xFFFF;
            s_last = pc;
#endif
            continue;
        }
#ifdef SIMPSONS_WITH_INTERP
        if (mode != KMODE_RECOMP) {
            if (pc != s_seq)
                note_missing(pc, s_last);
            z80_exec(z);
            s_seq = (uint16_t)(z->pc - pc) <= 4 ? z->pc : 0xFFFF; /* siguió en secuencia */
            s_last = pc;
            continue;
        }
#endif
        (void)mode;
        snprintf(s_err, sizeof s_err,
                 "Falta código recompilado del Z80 en %04X. Ejecuta en modo descubrimiento y vuelve a recompilar.", pc);
    }
    return (int)(z->total_cycles - t0);
}
