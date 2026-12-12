/* Konami 053248 — reset e interrupciones (comunes a todos los modos). */
#include "konami_cpu.h"

void k_reset(KCpu *c)
{
    c->dp = 0;
    c->cc |= CC_I | CC_F;
    c->lds = 0;
    c->nmi_pending = 0;
    c->pc = (uint16_t)(k_peek(0xFFFE) << 8 | k_peek(0xFFFF));
}

static void push_entire(KCpu *c)
{
    k_push16s(c, c->pc);
    k_push16s(c, c->u);
    k_push16s(c, c->y);
    k_push16s(c, c->x);
    k_push8s(c, c->dp);
    k_push8s(c, c->b);
    k_push8s(c, c->a);
    k_push8s(c, c->cc);
}

static uint16_t vec(uint16_t a)
{
    return (uint16_t)(k_peek(a) << 8 | k_peek((uint16_t)(a + 1)));
}

int k_check_interrupts(KCpu *c)
{
    if (c->nmi_pending) {
        c->nmi_pending = 0;
        c->cc |= CC_E;
        push_entire(c);
        c->cc |= CC_I | CC_F;
        c->pc = vec(0xFFFC);
        c->cycles -= 19;
        return 1;
    }
    if (c->firq_line && !(c->cc & CC_F)) {
        c->cc &= (uint8_t)~CC_E;
        k_push16s(c, c->pc);
        k_push8s(c, c->cc);
        c->cc |= CC_I | CC_F;
        c->pc = vec(0xFFF6);
        c->cycles -= 10;
        return 1;
    }
    if (c->irq_line && !(c->cc & CC_I)) {
        c->cc |= CC_E;
        push_entire(c);
        c->cc |= CC_I;
        c->pc = vec(0xFFF8);
        c->cycles -= 19;
        return 1;
    }
    return 0;
}
