/*
 * Despachador de la CPU principal.
 *
 * Cada bloque recompilado es una función C que ejecuta un bloque básico,
 * fija c->pc con la dirección siguiente y regresa. El despachador busca el
 * bloque por (banco, PC), revisa interrupciones entre bloques y, si el
 * bloque no existe:
 *   - en modo puro: detiene la emulación con un mensaje claro;
 *   - en modo descubrimiento: interpreta hasta volver a código conocido y
 *     anota la dirección para la siguiente recompilación.
 */
#include "kruntime.h"
#include "kgen.h"
#include "kset.h"
#include "konami_isa.h"
#include "../machine/memlog.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef SIMPSONS_WITH_INTERP
int k_interp_step(KCpu *c);
#endif

static KBlockFn s_fixed[0x8000];
static KBlockFn s_banked[64][0x2000];
static int s_mode;
static char s_error[512];
static uint64_t s_blocks, s_interp, s_validated;

#define MAX_NEW 65536
static uint32_t s_new[MAX_NEW];
static uint32_t s_new_from[MAX_NEW]; /* bloque o instrucción desde donde se llegó */
static uint32_t s_last_key = 0xFFFFFFFFu;
static int s_nnew;
static uint8_t s_seen_fixed[0x8000];
static uint8_t s_seen_banked[64][0x2000];

static int s_set = -1; /* versión cuyo código se usa (índice de k_set_code) */

int kruntime_set_count(void) { return k_set_code_count; }
const char *kruntime_set_id(int i) { return i >= 0 && i < k_set_code_count ? k_set_code[i].id : NULL; }

int kruntime_total_blocks(void)
{
    int t = 0;
    for (int i = 0; i < k_set_code_count; i++)
        t += *k_set_code[i].nblocks;
    return t;
}

int kruntime_has_set(const char *id)
{
    for (int i = 0; i < k_set_code_count; i++)
        if (!strcmp(k_set_code[i].id, id))
            return 1;
    return 0;
}

/* Elige la versión cuyo código recompilado se usa. Devuelve 0, o -1 si esa versión no se
 * recompiló en este binario. Las entradas de cobertura pendientes de la versión anterior se
 * descartan: guárdalas antes (kruntime_save_coverage). */
int kruntime_select_set(const char *id)
{
    for (int i = 0; i < k_set_code_count; i++) {
        if (strcmp(k_set_code[i].id, id))
            continue;
        if (i != s_set) {
            s_set = i;
            s_nnew = 0;
            s_last_key = 0xFFFFFFFFu;
            memset(s_seen_fixed, 0, sizeof s_seen_fixed);
            memset(s_seen_banked, 0, sizeof s_seen_banked);
            zruntime_select(k_set_code[i].zblocks, *k_set_code[i].znblocks);
        }
        return 0;
    }
    return -1;
}

const char *kruntime_current_set(void)
{
    return s_set >= 0 ? k_set_code[s_set].id : NULL;
}

int kruntime_init(int mode)
{
    if (s_set < 0 && k_set_code_count > 0) {
        /* sin elección previa: el set principal, si se recompiló, o el primero */
        if (kruntime_select_set("simpsons"))
            kruntime_select_set(k_set_code[0].id);
    }
    if (s_set < 0)
        return 0;
    const KBlockEntry *tab = k_set_code[s_set].blocks;
    const int ntab = *k_set_code[s_set].nblocks;
    memset(s_fixed, 0, sizeof s_fixed);
    memset(s_banked, 0, sizeof s_banked);
    for (int i = 0; i < ntab; i++) {
        uint32_t key = tab[i].key;
        int bank = (int)(key >> 16) & 0xFF;
        uint16_t pc = (uint16_t)key;
        if (bank == 0xFF && pc >= 0x8000)
            s_fixed[pc - 0x8000] = tab[i].fn;
        else if (bank < 64 && pc >= 0x6000 && pc < 0x8000)
            s_banked[bank][pc - 0x6000] = tab[i].fn;
    }
#ifndef SIMPSONS_WITH_INTERP
    mode = KMODE_RECOMP;
#endif
    s_mode = mode;
    s_error[0] = 0;
    return ntab;
}

int kruntime_mode(void) { return s_mode; }

int kruntime_has_interp(void)
{
#ifdef SIMPSONS_WITH_INTERP
    return 1;
#else
    return 0;
#endif
}

const char *kruntime_error(void) { return s_error[0] ? s_error : zruntime_error(); }
uint64_t kruntime_blocks_run(void) { return s_blocks; }
uint64_t kruntime_interp_insns(void) { return s_interp; }
uint64_t kruntime_validated(void) { return s_validated; }
int kruntime_new_entries(void) { return s_nnew; }

static inline KBlockFn lookup(uint16_t pc)
{
    if (pc >= 0x8000)
        return s_fixed[pc - 0x8000];
    if (pc >= 0x6000)
        return s_banked[k_current_bank()][pc - 0x6000];
    return NULL;
}

void k_rt_illegal(KCpu *c)
{
    if (!s_error[0])
        snprintf(s_error, sizeof s_error, "Opcode ilegal en %04X (banco %02X)", c->pc, k_current_bank());
    c->pc++;
}

void k_rt_badidx(KCpu *c)
{
    (void)c;
}

/* Entrada descubierta por otro despachador (el del Z80 usa el banco 0xFE). */
void kruntime_note_key(uint32_t key, uint32_t from)
{
    if (s_nnew < MAX_NEW) {
        s_new_from[s_nnew] = from;
        s_new[s_nnew++] = key;
    }
}

static void note_missing(uint16_t pc)
{
    uint32_t key;
    if (pc >= 0x8000) {
        if (s_seen_fixed[pc - 0x8000])
            return;
        s_seen_fixed[pc - 0x8000] = 1;
        key = 0xFF0000u | pc;
    } else if (pc >= 0x6000) {
        int b = k_current_bank();
        if (s_seen_banked[b][pc - 0x6000])
            return;
        s_seen_banked[b][pc - 0x6000] = 1;
        key = ((uint32_t)b << 16) | pc;
    } else {
        return; /* código en RAM: siempre interpretado */
    }
    if (s_nnew < MAX_NEW)
    {
        s_new_from[s_nnew] = s_last_key;
        s_new[s_nnew++] = key;
    }
}

#ifdef SIMPSONS_WITH_INTERP
/* Dirección que sigue en secuencia a la última instrucción interpretada.
 * Si la ejecución continúa ahí, no es un punto de entrada nuevo: el
 * recompilador la encuentra al seguir el flujo desde la entrada anterior. */
static uint32_t s_seq_pc = 0x10000;
static int s_resync;
void kruntime_resync(void) { s_resync = 1; }

/* Gancho de mods en la dirección actual (solo con algún mod activo). Misma
 * semántica que el código recompilado: 1 omite la instrucción (solo si no es
 * un salto incondicional, llamada, retorno ni cambio de banco), 2 = el gancho
 * ya fijó PC. Devuelve 1 si la instrucción quedó consumida. */
static int interp_hook(KCpu *c, const KInsn *in, int len)
{
    uint32_t key = ((c->pc >= 0x8000 ? 0xFFu : (uint32_t)k_current_bank()) << 16) | c->pc;
    for (int i = 0; i < k_hook_count; i++) {
        if (k_hook_table[i].key != key || !(g_mods & k_hook_table[i].mask))
            continue;
        uint16_t pc0 = c->pc;
        int h = k_hook_table[i].fn(c);
        int flow = k_opinfo[in->op].flow;
        if (h == 2 || (h == 1 && (flow == KF_NONE || flow == KF_BRANCH || flow == KF_LOOP))) {
            c->cycles -= k_cycles(in);
            c->insns++;
            if (h == 1)
                c->pc = (uint16_t)(pc0 + len);
            s_interp++;
            s_seq_pc = 0x10000;
            return 1;
        }
        return 0;
    }
    return 0;
}

static void interp_one(KCpu *c)
{
    uint8_t buf[6];
    uint16_t pc0 = c->pc;
    for (int i = 0; i < 6; i++)
        buf[i] = k_peek((uint16_t)(pc0 + i));
    KInsn in;
    int len = k_decode(buf, pc0, &in);
    if (g_mods && interp_hook(c, &in, len))
        return;
    int r = k_interp_step(c);
    s_seq_pc = (c->pc == (uint16_t)(pc0 + len)) ? c->pc : 0x10000;
    if (r < 0 && !s_error[0])
        snprintf(s_error, sizeof s_error, "Opcode ilegal %02X en %04X (banco %02X)",
                 k_peek((uint16_t)(c->pc - 1)), (uint16_t)(c->pc - 1), k_current_bank());
    s_interp++;
}

static void validate_block(KCpu *c, KBlockFn fn)
{
    static KCpu shadow;
    if (g_mods) {
        /* los ganchos tocan memoria y registros fuera del intérprete de referencia */
        if (!s_error[0])
            snprintf(s_error, sizeof s_error,
                     "La validación solo se admite con todos los mods apagados (g_mods = %u).", (unsigned)g_mods);
        return;
    }
    uint16_t pc0 = c->pc;
    uint8_t bank0 = k_current_bank();
    shadow = *c;
    g_memlog.count = 0;
    g_memlog.pos = 0;
    g_memlog.error = 0;
    g_memlog.mode = MEMLOG_RECORD;
    fn(c);
    g_memlog.mode = MEMLOG_REPLAY;
    uint64_t n = c->insns - shadow.insns;
    /* Un SETLN (siempre al final del bloque) pudo cambiar el banco: el
     * intérprete debe leer el código con el banco original. */
    uint8_t bank_after = k_current_bank();
    k_force_bank(bank0);
    for (uint64_t i = 0; i < n && !g_memlog.error; i++)
        k_interp_step(&shadow);
    k_force_bank(bank_after);
    g_memlog.mode = MEMLOG_OFF;
    int bad = g_memlog.error;
    if (!bad && g_memlog.pos != g_memlog.count) {
        bad = 1;
        snprintf(g_memlog.msg, sizeof g_memlog.msg, "el intérprete hizo %d accesos y el recompilado %d",
                 g_memlog.pos, g_memlog.count);
    }
    if (!bad && (shadow.a != c->a || shadow.b != c->b || shadow.x != c->x || shadow.y != c->y ||
                 shadow.u != c->u || shadow.s != c->s || shadow.pc != c->pc || shadow.cc != c->cc ||
                 shadow.dp != c->dp || shadow.cycles != c->cycles)) {
        bad = 1;
        snprintf(g_memlog.msg, sizeof g_memlog.msg,
                 "registros distintos: recomp A=%02X B=%02X X=%04X Y=%04X U=%04X S=%04X PC=%04X CC=%02X cyc=%d | "
                 "interp A=%02X B=%02X X=%04X Y=%04X U=%04X S=%04X PC=%04X CC=%02X cyc=%d",
                 c->a, c->b, c->x, c->y, c->u, c->s, c->pc, c->cc, c->cycles,
                 shadow.a, shadow.b, shadow.x, shadow.y, shadow.u, shadow.s, shadow.pc, shadow.cc, shadow.cycles);
    }
    if (bad && !s_error[0])
        snprintf(s_error, sizeof s_error, "Divergencia en el bloque %02X:%04X: %s", bank0, pc0, g_memlog.msg);
    s_validated++;
}
#endif

void kcpu_run(KCpu *c, int cycles)
{
    c->cycles += cycles;
    while (c->cycles > 0) {
        if (s_error[0]) {
            /* detenido: consumir el tiempo sin ejecutar */
            c->cycles = 0;
            break;
        }
        if (k_check_interrupts(c) == 2)
            k_irq_taken(); /* punto de muestra del volcado por cuadro (--dump-frames); no hace nada sin él */
#ifdef SIMPSONS_WITH_INTERP
        if (s_mode == KMODE_INTERP) {
            interp_one(c);
            continue;
        }
#endif
        KBlockFn fn = lookup(c->pc);
        uint32_t cur_key = ((c->pc >= 0x8000 ? 0xFFu : (uint32_t)k_current_bank()) << 16) | c->pc;
        if (fn) {
#ifdef SIMPSONS_WITH_INTERP
            if (s_mode == KMODE_VALIDATE) {
                validate_block(c, fn);
                s_blocks++;
                s_last_key = cur_key;
                continue;
            }
#endif
            fn(c);
            s_blocks++;
            s_last_key = cur_key;
#ifdef SIMPSONS_WITH_INTERP
            s_seq_pc = 0x10000;
            s_resync = 0;
#endif
            continue;
        }
#ifdef SIMPSONS_WITH_INTERP
        if (s_mode != KMODE_RECOMP || s_resync) {
            /* tras cargar un estado guardado a mitad de bloque, se interpreta
             * hasta llegar al inicio de un bloque; eso no es código faltante */
            if (s_resync) {
                interp_one(c);
                continue;
            }
            if (c->pc != s_seq_pc)
                note_missing(c->pc);
            interp_one(c);
            s_last_key = cur_key;
            continue;
        }
#endif
        snprintf(s_error, sizeof s_error,
                 "Falta código recompilado en %02X:%04X (se llegó desde %02X:%04X). Ejecuta en modo "
                 "descubrimiento y vuelve a recompilar.",
                 c->pc >= 0x8000 ? 0xFF : k_current_bank(), c->pc, (s_last_key >> 16) & 0xFF, s_last_key & 0xFFFF);
        note_missing(c->pc);
    }
}

#ifndef SIMPSONS_WITH_INTERP
void kruntime_resync(void) {} /* sin intérprete no hay cómo llegar al siguiente bloque */
#endif

int kruntime_save_coverage(const char *path)
{
    if (!s_nnew)
        return 0;
    FILE *f = fopen(path, "a");
    if (!f)
        return -1;
    for (int i = 0; i < s_nnew; i++) {
        uint32_t k = s_new[i];
        int b = (int)(k >> 16);
        if (b == 0xFE)
            fprintf(f, "Z:%04X", k & 0xFFFF);
        else if (b == 0xFF)
            fprintf(f, "F:%04X", k & 0xFFFF);
        else
            fprintf(f, "%02X:%04X", b, k & 0xFFFF);
        uint32_t from = s_new_from[i];
        if (from != 0xFFFFFFFFu)
            fprintf(f, ((from >> 16) & 0xFF) == 0xFE ? "  # desde Z:%04X" : "  # desde %02X:%04X",
                    ((from >> 16) & 0xFF) == 0xFE ? from & 0xFFFF : (from >> 16) & 0xFF, from & 0xFFFF);
        fprintf(f, "\n");
    }
    fclose(f);
    int n = s_nnew;
    s_nnew = 0;
    return n;
}
