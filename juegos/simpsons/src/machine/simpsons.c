/*
 * The Simpsons (Konami GX072) — mapa de memoria, E/S y planificación.
 *
 * CPU principal (053248, 3 MHz efectivos):
 *   0000-0FFF  K052109 / RAM de paleta (bit 0 de vbank)
 *   1000-1FFF  K052109, con E/S en 1F80-1FCF
 *   2000-3FFF  K052109 / RAM de sprites + RAM (bit 1 de vbank)
 *   4000-5FFF  RAM de trabajo
 *   6000-7FFF  ROM con banco (SETLN & 0x3F)
 *   8000-FFFF  ROM fija (región 0x78000)
 * CPU de sonido (Z80, 3.58 MHz): ROM, banco 8000-BFFF, RAM F000, YM2151 F800,
 *   rearme de NMI FA00, K053260 FC00, banco FE00.
 */
#include "simpsons.h"
#include "romsets.h"
#include "../simpsons_maquina.h"
#include "memlog.h"
#include "../cpu/kruntime.h"
#include "../video/chips.h"
#include "../video/video.h"
#include "../sound/k053260.h"
#include "../sound/ym2151.h"
#include "../mods/mods.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Machine *g_m;
unsigned g_dbg_snd[4];

/* ------------------------------------------------------------------ */
/* Carga de ROMs                                                        */
/* ------------------------------------------------------------------ */

/* Carga un archivo de ROM de la versión 'set' (ver romset_locate: busca en la carpeta del set,
 * en la raíz y en las de las demás versiones, también por los nombres alternativos). */
static int load_file(const char *dir, int set, const char *name, size_t size, uint32_t crc,
                     uint8_t **out, char *err, int errlen)
{
    char path[1280];
    RomFile rf = { name, crc };
    if (romset_locate(dir, set, &rf, size, path, sizeof path)) {
        snprintf(err, (size_t)errlen, "No se encontró %s/%s (%u bytes) para «%s»", dir, name, (unsigned)size,
                 romset_get(set)->id);
        return -1;
    }
    FILE *f = fopen(path, "rb");
    if (!f) {
        snprintf(err, (size_t)errlen, "No se encontró %s", path);
        return -1;
    }
    uint8_t *buf = (uint8_t *)malloc(size);
    size_t rd = fread(buf, 1, size, f);
    fclose(f);
    if (rd != size) {
        snprintf(err, (size_t)errlen, "%s: tamaño incorrecto (se esperaban %u bytes)", name, (unsigned)size);
        free(buf);
        return -1;
    }
    if (crc && romset_crc32(buf, size) != crc)
        fprintf(stderr, "aviso: %s tiene un CRC distinto al esperado (%08X)\n", name, crc);
    *out = buf;
    return 0;
}

int machine_available_sets(const char *dir, int *idx, int max)
{
    int n = 0;
    for (int i = 0; i < romset_count() && n < max; i++) {
        char why[160];
        if (kruntime_has_set(romset_get(i)->id) && romset_check(dir, i, why, sizeof why) == 0)
            idx[n++] = i;
    }
    return n;
}

int machine_factory_nvram(const char *dir, int set, uint8_t *out)
{
    const RomSet *rs = romset_get(set);
    char path[1280];
    if (!rs || romset_locate(dir, set, &rs->nv, ROMSET_NV_SIZE, path, sizeof path))
        return -1;
    FILE *f = fopen(path, "rb");
    if (!f)
        return -1;
    size_t n = fread(out, 1, ROMSET_NV_SIZE, f);
    fclose(f);
    return n == ROMSET_NV_SIZE ? 0 : -1;
}

int machine_pick_set(const char *dir, const char *wanted)
{
    int idx[32];
    int n = machine_available_sets(dir, idx, 32);
    int w = wanted ? romset_find(wanted) : -1;
    for (int i = 0; i < n; i++)
        if (idx[i] == w)
            return w;
    for (int i = 0; i < n; i++)
        if (idx[i] == ROMSET_PARENT)
            return ROMSET_PARENT;
    return n ? idx[0] : -1;
}

void machine_free_roms(Machine *m)
{
    free(m->tiles);
    free(m->sprites);
    free(m->pcm);
    m->tiles = m->sprites = m->pcm = NULL;
}

int machine_load_roms(Machine *m, const char *dir, char *err, int errlen)
{
    return machine_load_set(m, ROMSET_PARENT, dir, err, errlen);
}

int machine_load_set(Machine *m, int set, const char *dir, char *err, int errlen)
{
    const RomSet *rs = romset_get(set);
    uint8_t *b;
    if (!rs) {
        snprintf(err, (size_t)errlen, "Versión del juego desconocida.");
        return -1;
    }
    machine_free_roms(m); /* por si se carga de nuevo desde el launcher */
    m->romset = set;
    m->nplayers = arcade_set(&simpsons_sets, rs->id, NULL, 0)->jugadores; /* las pruebas ven que estén los mismos sets */
    for (int i = 0; i < 4; i++) {
        if (load_file(dir, set, rs->prog[i].name, 0x20000, rs->prog[i].crc, &b, err, errlen))
            return -1;
        memcpy(m->maincpu + i * 0x20000, b, 0x20000);
        free(b);
    }
    /* Z80: los primeros 32 KB en 0, el resto a partir de 0x10000 */
    if (load_file(dir, set, rs->audio.name, 0x20000, rs->audio.crc, &b, err, errlen))
        return -1;
    memset(m->audiocpu, 0xFF, sizeof m->audiocpu);
    memcpy(m->audiocpu, b, 0x8000);
    memcpy(m->audiocpu + 0x10000, b + 0x8000, 0x18000);
    free(b);

    /* tiles: palabras de 32 bits, b07 en los bytes 0-1, b06 en los 2-3 */
    uint8_t *t07, *t06;
    if (load_file(dir, set, "072-b07.18h", 0x80000, 0xba1ec910, &t07, err, errlen))
        return -1;
    if (load_file(dir, set, "072-b06.16h", 0x80000, 0xcf2bbcab, &t06, err, errlen)) {
        free(t07);
        return -1;
    }
    m->tiles = (uint8_t *)malloc(0x100000);
    for (int i = 0; i < 0x40000; i++) {
        m->tiles[i * 4 + 0] = t07[i * 2];
        m->tiles[i * 4 + 1] = t07[i * 2 + 1];
        m->tiles[i * 4 + 2] = t06[i * 2];
        m->tiles[i * 4 + 3] = t06[i * 2 + 1];
    }
    free(t07);
    free(t06);

    /* sprites: palabras de 64 bits, cuatro carriles de 16 bits */
    static const struct { const char *name; uint32_t crc; } spr[4] = {
        { "072-b08.3n", 0x7de500ad }, { "072-b09.8n", 0xaa085093 },
        { "072-b10.12n", 0x577dbd53 }, { "072-b11.16l", 0x55fab05d },
    };
    m->sprites = (uint8_t *)malloc(0x400000);
    for (int r = 0; r < 4; r++) {
        if (load_file(dir, set, spr[r].name, 0x100000, spr[r].crc, &b, err, errlen))
            return -1;
        for (int i = 0; i < 0x80000; i++) {
            m->sprites[i * 8 + r * 2] = b[i * 2];
            m->sprites[i * 8 + r * 2 + 1] = b[i * 2 + 1];
        }
        free(b);
    }

    /* PCM del K053260 */
    m->pcm = (uint8_t *)malloc(0x140000);
    if (load_file(dir, set, "072-d05.1f", 0x100000, 0x1397a73b, &b, err, errlen))
        return -1;
    memcpy(m->pcm, b, 0x100000);
    free(b);
    if (load_file(dir, set, "072-d04.1d", 0x40000, 0x78778013, &b, err, errlen))
        return -1;
    memcpy(m->pcm + 0x100000, b, 0x40000);
    free(b);

    if (load_file(dir, set, rs->nv.name, 128, rs->nv.crc, &b, err, errlen))
        return -1;
    memcpy(m->eeprom_default, b, 128);
    free(b);

    machine_attach_chips(m);
    return 0;
}

/* Conecta los chips globales a las ROMs de esta máquina. */
void machine_attach_chips(Machine *m)
{
    g_m = m;
    g_k052109.rom = m->tiles;
    g_k052109.rom_mask = 0xFFFFF;
    g_k053247.rom = m->sprites;
    g_k053247.rom_mask = 0x3FFFFF;
    g_k053247.dx = -43;
    g_k053247.dy = 23;
    g_k053260.rom = m->pcm;
    g_k053260.rom_size = 0x140000;
}

int machine_load_nvram(Machine *m, const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return -1;
    uint8_t buf[128];
    size_t n = fread(buf, 1, 128, f);
    fclose(f);
    if (n != 128)
        return -1;
    /* Una EEPROM borrada por completo (todo 0xFF) no es una configuración
     * válida: el juego la marca como "BAD" en la prueba de RAM/ROM y arranca
     * con la pantalla volteada. Se conserva la imagen de fábrica. */
    for (int i = 0; i < 128; i++) {
        if (buf[i] != 0xFF) {
            memcpy(m->eeprom.mem, buf, 128);
            return 0;
        }
    }
    return -1;
}

int machine_save_nvram(Machine *m, const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f)
        return -1;
    fwrite(m->eeprom.mem, 1, 128, f);
    fclose(f);
    m->eeprom.dirty = 0;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Bus de la CPU principal                                              */
/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/* Volcado por cuadro (simpsons-cli --dump-frames)                      */
/* ------------------------------------------------------------------ */

/* Formato v1 del oráculo (arcade-recomp, docs/ORACULO.md); lo mismo escribe mame/volcado_cuadros.lua. Un cuadro es una
 * entrada a la IRQ de la CPU principal, con el contexto ya apilado y antes del manejador:
 *   H cuadro ram zram                 FNV-1a de 32 bits de la RAM de trabajo (0x4000-0x5FFF) y de la del Z80
 *   W cuadro main 1fc6|1fc7 valor     escritura de la CPU principal en un puerto del K053260
 *   R cuadro main 1fc4 valor          lectura que pide la IRQ del Z80
 *   R cuadro main 1f81|1fca valor     las primeras `primeras` lecturas (por omisión 128; estado inicial: EEPROM y vigilancia)
 *   W cuadro audio f800|f801|fc00-fc2f valor   (solo con chips = 1) escrituras del Z80 al YM2151 y al K053260
 * Las escrituras y lecturas anteriores a la primera IRQ llevan cuadro 0. */
#define DUMP_PRIMERAS 128 /* por omisión */
static FILE *s_dump;
static uint64_t s_dump_samples; /* entradas a la IRQ contadas */
static uint64_t s_dump_max;     /* 0 = sin límite */
static int s_dump_done;         /* ya se alcanzó el límite: no se escribe nada más */
static int s_dump_chips;        /* también las escrituras del Z80 a los chips de sonido */
static unsigned s_dump_n1f81, s_dump_n1fca; /* lecturas ya anotadas de esas direcciones */
static unsigned s_dump_primeras; /* cuántas anotar de cada una */

static uint32_t fnv1a32(const uint8_t *b, size_t n)
{
    uint32_t h = 0x811C9DC5u;
    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 0x01000193u;
    return h;
}

int machine_dump_open(const char *path, uint64_t max_samples, int chips, unsigned primeras)
{
    s_dump = fopen(path, "wb"); /* binario: LF también en Windows, como pide el formato */
    if (!s_dump)
        return -1;
    s_dump_samples = 0;
    s_dump_max = max_samples;
    s_dump_done = 0;
    s_dump_chips = chips;
    s_dump_primeras = primeras;
    s_dump_n1f81 = s_dump_n1fca = 0;
    const RomSet *rs = g_m ? romset_get(g_m->romset) : NULL;
    fprintf(s_dump,
            "# oraculo 1\n# juego simpsons\n# set %s\n# emisor recomp simpsons-cli\n# hash fnv1a32\n"
            "# region ram main 4000 2000\n# region zram audio f000 800\n# region ram_sin_pila main 4000 1db0\n"
            "# nota ram_sin_pila deja fuera 5db0-5fff: los marcos de pila de la IRQ dependen del punto exacto donde llega\n"
            "# observa W main 1fc6 1fc7\n# observa R main 1fc4 1fc4\n"
            "# observa R main 1f81 1f81 primeras %d\n# observa R main 1fca 1fca primeras %d\n",
            rs ? rs->id : "simpsons", primeras, primeras);
    if (chips)
        fputs("# observa W audio f800 f801\n# observa W audio fc00 fc2f\n", s_dump);
    return 0;
}

int machine_dump_done(void)
{
    return s_dump_done;
}

void machine_dump_close(void)
{
    if (!s_dump)
        return;
    fprintf(s_dump, "# fin cuadros %llu fotogramas %llu\n", (unsigned long long)s_dump_samples,
            (unsigned long long)(g_m ? g_m->frame_no : 0));
    fclose(s_dump);
    s_dump = NULL;
}

/* Lo llama kcpu_run al atender la IRQ, antes de ejecutar el manejador (el mismo punto que la muestra de MAME). */
void k_irq_taken(void)
{
    if (!s_dump || s_dump_done)
        return;
    if (s_dump_max && s_dump_samples >= s_dump_max) {
        s_dump_done = 1;
        return;
    }
    s_dump_samples++;
    fprintf(s_dump, "H %llu %08x %08x %08x\n", (unsigned long long)s_dump_samples,
            (unsigned)fnv1a32(g_m->ram, sizeof g_m->ram), (unsigned)fnv1a32(g_m->zram, sizeof g_m->zram),
            (unsigned)fnv1a32(g_m->ram, 0x1db0));
}

static void dump_cmd_w(uint16_t a, uint8_t v)
{
    if (s_dump && !s_dump_done)
        fprintf(s_dump, "W %llu main %04x %02x\n", (unsigned long long)s_dump_samples, (unsigned)a, (unsigned)v);
}

/* Escritura del Z80 al YM2151 (F800-F801) o al K053260 (FC00-FC2F) */
static void dump_audio_w(uint16_t a, uint8_t v)
{
    if (s_dump && s_dump_chips && !s_dump_done)
        fprintf(s_dump, "W %llu audio %04x %02x\n", (unsigned long long)s_dump_samples, (unsigned)a, (unsigned)v);
}

/* Lecturas observadas de la CPU principal (solo las reales, con efectos) */
static void dump_read(uint16_t a, uint8_t v)
{
    if (!s_dump || s_dump_done)
        return;
    if (a == 0x1F81) {
        if (s_dump_n1f81++ >= s_dump_primeras)
            return;
    } else if (a == 0x1FCA) {
        if (s_dump_n1fca++ >= s_dump_primeras)
            return;
    } else if (a != 0x1FC4) {
        return;
    }
    fprintf(s_dump, "R %llu main %04x %02x\n", (unsigned long long)s_dump_samples, (unsigned)a, (unsigned)v);
}

static uint8_t io_read_raw(Machine *m, uint16_t a, int side_effects)
{
    switch (a) {
    case 0x1F80: /* las versiones de 2 jugadores no tienen monedas 3 y 4 */
        return (uint8_t)~(m->in.coin & (m->nplayers == 2 ? 0x03 : 0x0F));
    case 0x1F81: {
        uint8_t v = 0xCE;
        if (!m->in.service) v |= 0x01;
        if (eeprom_read_do(&m->eeprom)) v |= 0x10;
        v |= 0x20; /* EEPROM lista */
        return v;
    }
    case 0x1F90: case 0x1F91: case 0x1F92: case 0x1F93:
        if (m->nplayers == 2 && a >= 0x1F92)
            return 0xFF; /* sin jugadores 3 y 4: puertos sin usar */
        return (uint8_t)~m->in.player[a - 0x1F90];
    case 0x1FC4:
        if (side_effects) {
            m->z80.irq = 1;
            m->z80_irq_hold = 1;
        }
        return 0;
    case 0x1FC6: case 0x1FC7:
        return k053260_main_read(a - 0x1FC6);
    case 0x1FC8: case 0x1FC9:
        return k053246_read(&g_k053247, a - 0x1FC8);
    case 0x1FCA:
        return 0;
    default:
        return k052109_read(&g_k052109, a, simpsons_tile);
    }
}

static uint8_t io_read(Machine *m, uint16_t a, int side_effects)
{
    uint8_t v = io_read_raw(m, a, side_effects);
    if (side_effects)
        dump_read(a, v);
    return v;
}

static int is_io(uint16_t a)
{
    return (a >= 0x1F80 && a <= 0x1F93 && (a <= 0x1F81 || a >= 0x1F90)) ||
           (a >= 0x1FA0 && a <= 0x1FA7) || (a >= 0x1FB0 && a <= 0x1FBF) ||
           (a >= 0x1FC0 && a <= 0x1FCA);
}

static uint8_t bus_read(uint16_t a, int side_effects)
{
    Machine *m = g_m;
    if (a >= 0x8000)
        return m->maincpu[0x78000 + (a - 0x8000)];
    if (a >= 0x6000)
        return m->maincpu[(uint32_t)m->bank * 0x2000 + (a - 0x6000)];
    if (a >= 0x4000)
        return m->ram[a - 0x4000];
    if (a >= 0x2000) {
        if (m->vbank & 2)
            return a < 0x3000 ? m->spriteram[a - 0x2000] : m->ram3000[a - 0x3000];
        return k052109_read(&g_k052109, a, simpsons_tile);
    }
    if (a < 0x1000 && (m->vbank & 1))
        return m->palram[a];
    if (a >= 0x1F80 && is_io(a))
        return io_read(m, a, side_effects);
    return k052109_read(&g_k052109, a, simpsons_tile);
}

static void eeprom_w(Machine *m, uint8_t v)
{
    if (v == 0xFF)
        return;
    m->vbank = v & 3;
    m->firq_enable = (v >> 2) & 1;
    if (!m->firq_enable)
        m->cpu.firq_line = 0;
    eeprom_write_lines(&m->eeprom, (v >> 3) & 1, (v >> 4) & 1, (v >> 7) & 1);
}

static void bus_write(uint16_t a, uint8_t v)
{
    Machine *m = g_m;
    if (a >= 0x6000)
        return; /* ROM */
    if (a >= 0x4000) {
        m->ram[a - 0x4000] = v;
        return;
    }
    if (a >= 0x2000) {
        if (m->vbank & 2) {
            if (a < 0x3000)
                m->spriteram[a - 0x2000] = v;
            else
                m->ram3000[a - 0x3000] = v;
        } else {
            simpsons_k052109_write(a, v);
        }
        return;
    }
    if (a < 0x1000 && (m->vbank & 1)) {
        m->palram[a] = v;
        return;
    }
    if (a >= 0x1FA0 && a <= 0x1FA7) { k053246_write(&g_k053247, a - 0x1FA0, v); return; }
    if (a >= 0x1FB0 && a <= 0x1FBF) { k053251_write(&g_k053251, a - 0x1FB0, v); return; }
    switch (a) {
    case 0x1FC0:
        g_k052109.rmrd = (v >> 3) & 1;
        g_k053247.objcha = !((v >> 5) & 1);
        return;
    case 0x1FC2:
        eeprom_w(m, v);
        return;
    case 0x1FC6: case 0x1FC7:
        g_dbg_snd[2]++;
        dump_cmd_w(a, v);
        k053260_main_write(a - 0x1FC6, v);
        return;
    case 0x1FC4: case 0x1FC8: case 0x1FC9: case 0x1FCA:
        return;
    default:
        break;
    }
    {
        uint8_t prev_irq = g_k052109.irq_enable;
        simpsons_k052109_write(a, v);
        if (a == 0x1D00 && prev_irq && !g_k052109.irq_enable)
            m->cpu.irq_line = 0;
    }
}

uint8_t k_rd(uint16_t a)
{
    if (g_memlog.mode == MEMLOG_REPLAY)
        return memlog_replay_read(a);
    uint8_t v = bus_read(a, 1);
    if (g_memlog.mode == MEMLOG_RECORD)
        memlog_record(a, v, 0);
    return v;
}

void k_wr(uint16_t a, uint8_t v)
{
    if (g_memlog.mode == MEMLOG_REPLAY) {
        memlog_replay_write(a, v);
        return;
    }
    if (g_memlog.mode == MEMLOG_RECORD)
        memlog_record(a, v, 1);
    bus_write(a, v);
}

uint8_t k_peek(uint16_t a)
{
    Machine *m = g_m;
    if (a >= 0x8000)
        return m->maincpu[0x78000 + (a - 0x8000)];
    if (a >= 0x6000)
        return m->maincpu[(uint32_t)m->bank * 0x2000 + (a - 0x6000)];
    if (a >= 0x4000)
        return m->ram[a - 0x4000];
    return bus_read(a, 0);
}

uint8_t k_current_bank(void)
{
    return g_m->bank;
}

void k_force_bank(uint8_t b)
{
    g_m->bank = b & 0x3F;
}

void k_setlines_cb(uint8_t v)
{
    if (g_memlog.mode == MEMLOG_REPLAY) {
        memlog_replay_setlines(v);
        return;
    }
    if (g_memlog.mode == MEMLOG_RECORD)
        memlog_record_setlines(v);
    g_m->bank = v & 0x3F;
}

/* ------------------------------------------------------------------ */
/* Bus del Z80                                                          */
/* ------------------------------------------------------------------ */



uint8_t z80_read(Machine *m, uint16_t a)
{
    if (a < 0x8000)
        return m->audiocpu[a];
    if (a < 0xC000) {
        static const uint32_t base[8] = { 0x10000, 0x10000, 0x10000, 0x14000, 0x18000, 0x1C000, 0x20000, 0x24000 };
        return m->audiocpu[base[m->zbank] + (a - 0x8000)];
    }
    if (a >= 0xF000 && a < 0xF800)
        return m->zram[a - 0xF000];
    if (a == 0xF800 || a == 0xF801)
        return ym2151_read();
    if (a >= 0xFC00 && a < 0xFC30)
        return k053260_read(a - 0xFC00);
    return 0xFF;
}

void z80_write(Machine *m, uint16_t a, uint8_t v)
{
    if (a >= 0xF000 && a < 0xF800) {
        m->zram[a - 0xF000] = v;
        return;
    }
    if (a == 0xF800 || a == 0xF801) {
        g_dbg_snd[0]++;
        dump_audio_w(a, v);
        ym2151_write(a & 1, v);
        return;
    }
    if (a == 0xFA00) {
        /* Rearme del NMI: el siguiente pulso SH1 del K053260 (cada 64
         * ciclos, después de un bloqueo de 4 ciclos) dispara otro NMI. */
        /* z80_total todavía vale el inicio de la instrucción; la única
         * escritura del juego es LD (FA00),A, de 13 ciclos, cuyo ciclo de
         * escritura es el último. Sin esto, el NMI podía llegar antes del HALT
         * que sigue y el Z80 se quedaba detenido para siempre (sin sonido). */
        uint64_t t = m->z80_total + 13 + 4;
        m->z80_nmi_at = (t + 63) & ~(uint64_t)63;
        if (!m->z80_nmi_at)
            m->z80_nmi_at = 64;
        return;
    }
    if (a >= 0xFC00 && a < 0xFC30) {
        g_dbg_snd[1]++;
        dump_audio_w(a, v);
        k053260_write(a - 0xFC00, v);
        return;
    }
    if (a == 0xFE00) {
        m->zbank = v & 7;
        return;
    }
}

uint8_t z80_in(Machine *m, uint16_t port) { (void)m; (void)port; return 0xFF; }
void z80_out(Machine *m, uint16_t port, uint8_t v) { (void)m; (void)port; (void)v; }

/* Reinicia el Z80 y su reloj. Tras el reset, el primer pulso SH1 del K053260 (a los 64 ciclos) ya dispara un NMI: la línea
 * NMI la activa cada pulso y solo la limpia una escritura en FA00. */
static void z80_board_reset(Machine *m)
{
    z80_reset(&m->z80);
    m->z80_total = 0;
    m->z80_cycles = 0;
    m->z80_irq_hold = 0;
    m->z80_insns = 0;
    m->z80_nmi_at = 64;
}

/* Corre el Z80 al menos `cycles` ciclos T (la última instrucción puede pasarse y el exceso se descuenta de la siguiente
 * llamada). El NMI del K053260 llega cuando el reloj alcanza z80_nmi_at, y la INT que pide la CPU principal se baja al
 * aceptarla. */
static void z80_run(Machine *m, int cycles)
{
    Z80 *z = &m->z80;
    m->z80_cycles += cycles;
    while (m->z80_cycles > 0) {
        if (m->z80_nmi_at && m->z80_total >= m->z80_nmi_at) {
            m->z80_nmi_at = 0;
            z->nmi = 1;
        }
        int acepta_int = !z->nmi && z->irq && z->iff1 && !z->ei; /* lo que z80_step va a atender, si hay algo */
        int t = z80_step(m, z);
        if (acepta_int && m->z80_irq_hold)
            z->irq = 0;
        m->z80_cycles -= t;
        m->z80_total += (uint64_t)t;
        m->z80_insns++;
    }
}

/* ------------------------------------------------------------------ */
/* Reset y planificación                                                */
/* ------------------------------------------------------------------ */

void machine_reset(Machine *m)
{
    g_m = m;
    memset(m->ram, 0, sizeof m->ram);
    memset(m->palram, 0, sizeof m->palram);
    memset(m->spriteram, 0, sizeof m->spriteram);
    memset(m->ram3000, 0, sizeof m->ram3000);
    memset(m->zram, 0, sizeof m->zram);
    m->bank = 0;
    m->vbank = 0;
    m->firq_enable = 0;
    m->firq_start = -1;
    m->firq_end = -1;
    m->zbank = 0;
    m->sound_acc = 0;
    m->z80_acc = 0;
    m->frame_no = 0;
    simpsons_k052109_reset();
    k053247_reset(&g_k053247);
    k053251_reset(&g_k053251);
    k053260_reset();
    ym2151_init(Z80_CLOCK);
    memset(&m->cpu, 0, sizeof m->cpu);
    k_reset(&m->cpu);
    z80_board_reset(m);
}

static void run_main(Machine *m, int cycles)
{
    kcpu_run(&m->cpu, cycles);
}

static void sound_line(Machine *m)
{

    double zc = Z80_CLOCK / (FRAME_RATE * LINES_PER_FRAME);
    m->z80_acc += zc;
    int n = (int)m->z80_acc;
    m->z80_acc -= n;
    z80_run(m, n);

    m->sound_acc += SOUND_RATE / (FRAME_RATE * LINES_PER_FRAME);
    while (m->sound_acc >= 1.0) {
        int32_t yl, yr, kl, kr;
        m->sound_acc -= 1.0;
        ym2151_sample(&yl, &yr);
        k053260_sample(&kl, &kr);
        /* Mezcla de la placa según simpsons.cpp de MAME: el YM2151 va a 0,5 y solo está conectada su salida izquierda, que llega a los
         * dos lados (la derecha no suena); el K053260 va a 0,5 por cada lado. */
        (void)yr;
        int32_t l = (yl + kl) / 2, r = (yl + kr) / 2;
        if (l > 32767) l = 32767;
        if (l < -32768) l = -32768;
        if (r > 32767) r = 32767;
        if (r < -32768) r = -32768;
        if (m->audio_count < 2048) {
            m->audio[m->audio_count * 2] = (int16_t)l;
            m->audio[m->audio_count * 2 + 1] = (int16_t)r;
            m->audio_count++;
        }
    }
}

/* ---- Modo solo sonido (prueba de sonido del lanzador) ----
 * Reinicia y ejecuta únicamente el Z80, el YM2151 y el K053260; la CPU
 * principal y el video quedan detenidos. Los comandos se envían como lo
 * hace el juego: código en el puerto 0 del K053260, parámetro en el 1 y
 * una IRQ al Z80 (lectura de 1FC4). */
void machine_sound_reset(Machine *m)
{
    g_m = m;
    memset(m->zram, 0, sizeof m->zram);
    m->zbank = 0;
    m->sound_acc = 0;
    m->z80_acc = 0;
    k053260_reset();
    ym2151_init(Z80_CLOCK);
    z80_board_reset(m);
}

void machine_sound_command(Machine *m, uint8_t cmd, uint8_t param)
{
    g_m = m;
    k053260_main_write(0, cmd);
    k053260_main_write(1, param);
    m->z80.irq = 1;
    m->z80_irq_hold = 1;
}

void machine_run_sound_frame(Machine *m)
{
    g_m = m;
    m->audio_count = 0;
    for (int line = 0; line < LINES_PER_FRAME; line++)
        sound_line(m);
}

void machine_run_frame(Machine *m)
{
    g_m = m;
    m->audio_count = 0;
#ifndef SIMPSONS_NO_MODS
    if (g_mods) /* parches de RAM de los mods; con g_mods == 0 no se toca nada */
        mods_frame(m);
#endif
    /* Las líneas negativas del primer cuadro (ver FRAME_PHASE_LINES) solo corren la CPU y el sonido. */
    for (int line = (m->frame_no == 0 ? -FRAME_PHASE_LINES : 0); line < LINES_PER_FRAME; line++) {
        if (line == 16)
            simpsons_k052109_latch();
        if (line == VBLANK_LINE) {
            /* inicio del vblank */
            if (g_k052109.irq_enable)
                m->cpu.irq_line = 1;
            if (k053246_irq_enabled(&g_k053247)) {
                k053247_dma(&g_k053247, m->spriteram);
                /* FIRQ de 42.67 us a 384 us después (en ciclos de 3 MHz) */
                m->firq_start = 128;
                m->firq_end = 1152;
            }
            video_render_frame(m->frame, m->palram);
        }
        /* CPU principal con los eventos de FIRQ dentro de la línea */
        int done = 0;
        while (done < MAIN_CYCLES_PER_LINE) {
            int slice = MAIN_CYCLES_PER_LINE - done;
            if (m->firq_start >= 0 && m->firq_start < slice)
                slice = m->firq_start > 0 ? m->firq_start : 0;
            if (m->firq_end >= 0 && m->firq_end < slice)
                slice = m->firq_end > 0 ? m->firq_end : 0;
            if (m->firq_start == 0) {
                if (m->firq_enable)
                    m->cpu.firq_line = 1;
                m->firq_start = -1;
            }
            if (m->firq_end == 0) {
                m->cpu.firq_line = 0;
                m->firq_end = -1;
            }
            if (slice <= 0)
                continue;
            run_main(m, slice);
            done += slice;
            if (m->firq_start > 0) m->firq_start -= slice;
            if (m->firq_end > 0) m->firq_end -= slice;
        }
        sound_line(m);
    }
    m->frame_no++;
}
