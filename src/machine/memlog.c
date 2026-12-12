#include "memlog.h"
#include <stdio.h>

MemLog g_memlog;

static void fail(const char *what, uint16_t a, uint8_t v)
{
    if (g_memlog.error)
        return;
    g_memlog.error = 1;
    if (g_memlog.pos < g_memlog.count) {
        const MemEvent *e = &g_memlog.ev[g_memlog.pos];
        snprintf(g_memlog.msg, sizeof g_memlog.msg,
                 "%s: intérprete %04X=%02X, recompilado tipo %d %04X=%02X (evento %d)",
                 what, a, v, e->kind, e->addr, e->val, g_memlog.pos);
    } else {
        snprintf(g_memlog.msg, sizeof g_memlog.msg,
                 "%s: intérprete %04X=%02X, pero el recompilado no hizo más accesos", what, a, v);
    }
}

void memlog_record(uint16_t a, uint8_t v, int write)
{
    if (g_memlog.count < MEMLOG_MAX) {
        MemEvent *e = &g_memlog.ev[g_memlog.count++];
        e->addr = a;
        e->val = v;
        e->kind = (uint8_t)(write ? 1 : 0);
    }
}

void memlog_record_setlines(uint8_t v)
{
    if (g_memlog.count < MEMLOG_MAX) {
        MemEvent *e = &g_memlog.ev[g_memlog.count++];
        e->addr = 0;
        e->val = v;
        e->kind = 2;
    }
}

uint8_t memlog_replay_read(uint16_t a)
{
    if (g_memlog.pos >= g_memlog.count || g_memlog.ev[g_memlog.pos].kind != 0 ||
        g_memlog.ev[g_memlog.pos].addr != a) {
        fail("lectura distinta", a, 0);
        return 0;
    }
    return g_memlog.ev[g_memlog.pos++].val;
}

void memlog_replay_write(uint16_t a, uint8_t v)
{
    if (g_memlog.pos >= g_memlog.count || g_memlog.ev[g_memlog.pos].kind != 1 ||
        g_memlog.ev[g_memlog.pos].addr != a || g_memlog.ev[g_memlog.pos].val != v) {
        fail("escritura distinta", a, v);
        return;
    }
    g_memlog.pos++;
}

void memlog_replay_setlines(uint8_t v)
{
    if (g_memlog.pos >= g_memlog.count || g_memlog.ev[g_memlog.pos].kind != 2 ||
        g_memlog.ev[g_memlog.pos].val != v) {
        fail("SETLN distinto", 0, v);
        return;
    }
    g_memlog.pos++;
}
