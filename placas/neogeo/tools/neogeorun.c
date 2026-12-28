/*
 * Lo que comparten los programas sin ventana de los juegos de Neo Geo (ngrun.h).
 */
#include <stdio.h>
#include <string.h>

#include "neogeo_video.h"
#include "ngrun.h"

long ng_run_dsw = 0xFF;

int ng_run_cargar(Neogeo *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    /* la hora de encendido que MAME toma de una repetición vacía: 1 de enero de 2026, jueves, a mediodía */
    static const Upd4990aHora ENCENDIDO = { 26, 1, 1, 5, 12, 0, 0 };
    if (o->imagen ? neogeo_cargar_imagen(g, o->imagen, err, errn) : neogeo_cargar_set(g, o->carpeta, o->set, err, errn)) return 1;
    g->dip = (u8)ng_run_dsw;
    if (nvram) memcpy(g->sram, nvram, sizeof g->sram);
    else memset(g->sram, 0, sizeof g->sram);
    neogeo_encender(g, &ENCENDIDO);
    return 0;
}

const char *ng_run_comparar(const Neogeo *a, const Neogeo *b)
{
    if (memcmp(a->pal, b->pal, sizeof a->pal)) return "paleta";
    if (memcmp(a->vram, b->vram, sizeof a->vram) || a->vram_dir != b->vram_dir || a->vram_modulo != b->vram_modulo) return "VRAM";
    if (memcmp(a->sram, b->sram, sizeof a->sram)) return "RAM con pila";
    if (memcmp(a->zram, b->zram, sizeof a->zram) || a->z.cyc != b->z.cyc || a->z.cpu.pc != b->z.cpu.pc || a->z.cpu.sp != b->z.cpu.sp ||
        a->z.cpu.a != b->z.cpu.a || a->z.cpu.f != b->z.cpu.f || a->z.nmi != b->z.nmi || a->z.cpu.iff1 != b->z.cpu.iff1)
        return "Z80";
    if (a->rep.base != b->rep.base || a->rep.objetivo != b->rep.objetivo || a->rep.limite != b->rep.limite) return "reparto del tiempo";
    /* sin los punteros a las muestras, que son de cada máquina */
    Ym2610 ya, yb;
    memcpy(&ya, &a->ym, sizeof ya);
    memcpy(&yb, &b->ym, sizeof yb);
    ya.rom_a = ya.rom_b = yb.rom_a = yb.rom_b = NULL;
    if (memcmp(&ya, &yb, sizeof ya)) return "YM2610";
    if (a->mezclas != b->mezclas || a->aud_n != b->aud_n || memcmp(a->aud, b->aud, sizeof a->aud)) return "audio";
    if (a->latch != b->latch || a->latch_z80 != b->latch_z80 || a->latch_68k != b->latch_68k ||
        a->latch_pendiente != b->latch_pendiente || a->nmi_abierta != b->nmi_abierta)
        return "latches";
    if (a->linea != b->linea || a->anim_cont != b->anim_cont || a->irq2_ctrl != b->irq2_ctrl || a->contador != b->contador)
        return "vídeo o temporizadores";
    return memcmp(a->imagen, b->imagen, sizeof a->imagen) ? "imagen" : NULL;
}

void ng_run_ficha(Neogeo *g, long k, const RunOpciones *o)
{
    const u8 monedas = (u8)((k % 500 >= 300 && k % 500 < 303) ? 1 : 0);
    const u8 start = (u8)((k % 500 >= 330 && k % 500 < 333) ? 1 : 0);
    const unsigned b = (unsigned)((k / 40) * 7 + o->seed) % 8u;
    const u8 p1 = (u8)(k % 40 < 8 ? 1u << b : 0);
    neogeo_entradas(g, p1, 0, monedas, start);
}

const uint8_t *ng_run_dibujar(Neogeo *g, long k)
{
    (void)k;
    return neogeo_video_imagen(g);
}

void ng_run_medir_irq(Neogeo *g) { g->al_leer_vector = run_vector; }

uint8_t *ng_run_nvram(Neogeo *g) { return g->sram; }

void ng_run_resumen(const Neogeo *g, const char *set)
{
    const uint32_t *n = g->plan.atendidas;
    printf("%s: IRQ de vblank %lu, de posición %lu, de encendido %lu; reinicios_watchdog=%lu\n", set, (unsigned long)n[NG_IRQ_VBLANK],
           (unsigned long)n[NG_IRQ_POSICION], (unsigned long)n[NG_IRQ_ENCENDIDO], (unsigned long)g->plan.reinicios);
    printf("%s: accesos sin dispositivo del Z80: %lu (el último, puerto o dirección %04X)\n", set, (unsigned long)g->z_sin_dispositivo,
           g->z_ult_sin_dispositivo);
}
