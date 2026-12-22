#include "savestate.h"
#include "romsets.h"
#include "../video/k052109.h"
#include "../video/k053247.h"
#include "../sound/k053260.h"
#include "../sound/ym2151.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* La firma incluye el tamaño de cada parte: si cambia alguna estructura, los
 * estados viejos se rechazan en vez de cargarse mal. La versión (el último dígito) sube cuando la
 * estructura cambia sin cambiar de tamaño, o por si acaso: SIMPSST2 es el K053260 sobre el núcleo común y SIMPSST3, el
 * Z80 sobre el núcleo común (el estado del Z80 y su reloj ya no son los de antes). */
#define MAGIC "SIMPSST3"

typedef struct Part {
    void *ptr;
    size_t size;
} Part;

static int parts(Machine *m, Part *p)
{
    int n = 0;
    /* Desde la CPU principal hasta el final: RAM, Z80, EEPROM, entradas,
     * último cuadro y audio. Las ROMs quedan antes y no se guardan. */
    size_t off = offsetof(Machine, cpu);
    p[n++] = (Part){ m ? (uint8_t *)m + off : NULL, sizeof(Machine) - off };
    p[n++] = (Part){ &g_k052109, sizeof g_k052109 };
    p[n++] = (Part){ &g_k053247, sizeof g_k053247 };
    p[n++] = (Part){ &g_k053251, sizeof g_k053251 };
    p[n++] = (Part){ &g_k053260, sizeof g_k053260 };
    p[n++] = (Part){ &g_ym2151, sizeof g_ym2151 };
    return n;
}

static void signature(Machine *m, char sig[64])
{
    Part p[8];
    int n = parts(m, p);
    int k = snprintf(sig, 64, MAGIC);
    for (int i = 0; i < n && k < 60; i++)
        k += snprintf(sig + k, (size_t)(64 - k), ":%zx", p[i].size);
}

size_t state_size(void)
{

    Part p[8];
    int n = parts(NULL, p);
    size_t s = 64;
    for (int i = 0; i < n; i++)
        s += p[i].size;
    return s;
}

void state_frame_range(size_t *off, size_t *len)
{
    *off = 64 + offsetof(Machine, frame) - offsetof(Machine, cpu);
    *len = sizeof(((Machine *)0)->frame);
}

void state_save(const Machine *mc, uint8_t *buf)
{
    Machine *m = (Machine *)mc;
    Part p[8];
    int n = parts(m, p);
    char sig[64];
    memset(sig, 0, sizeof sig);
    signature(m, sig);
    memcpy(buf, sig, 64);
    /* los punteros a las ROMs cambian en cada ejecución: se guardan en cero
     * para que el mismo estado dé siempre los mismos bytes */
    const uint8_t *r1 = g_k052109.rom, *r2 = g_k053247.rom, *r3 = g_k053260.rom;
    g_k052109.rom = NULL;
    g_k053247.rom = NULL;
    g_k053260.rom = NULL;
    size_t o = 64;
    for (int i = 0; i < n; i++) {
        memcpy(buf + o, p[i].ptr, p[i].size);
        o += p[i].size;
    }
    g_k052109.rom = r1;
    g_k053247.rom = r2;
    g_k053260.rom = r3;
}

int state_load(Machine *m, const uint8_t *buf, size_t len)
{
    char sig[64];
    memset(sig, 0, sizeof sig);
    signature(m, sig);
    if (len != state_size() || memcmp(buf, sig, 64))
        return -1;
    Part p[8];
    int n = parts(m, p);
    size_t o = 64;
    for (int i = 0; i < n; i++) {
        memcpy(p[i].ptr, buf + o, p[i].size);
        o += p[i].size;
    }
    machine_attach_chips(m); /* los punteros a las ROMs son de esta máquina, no del archivo */
    k052109_shadow_reset(); /* la sombra de la pantalla ancha no se guarda: sin información, todo válido */
    return 0;
}

/* Los archivos de estado llevan al final una cola con la versión del juego (la partida de un set no se
 * puede cargar en otro: el programa es distinto). Un archivo sin cola, de antes de existir las
 * versiones, es del set principal. La cola no forma parte del bloque de estado (state_save), así que
 * no cambia sus bytes ni las huellas. */
#define TRAILER_MAGIC "SIMPSET1"
#define TRAILER_SIZE 32
static char s_file_set[24];

const char *state_file_set(void) { return s_file_set; }

size_t state_file_size(void) { return state_size() + TRAILER_SIZE; }

size_t state_write(const Machine *m, uint8_t *buf)
{
    size_t n = state_size();
    state_save(m, buf);
    memset(buf + n, 0, TRAILER_SIZE);
    memcpy(buf + n, TRAILER_MAGIC, 8);
    const RomSet *rs = romset_get(m->romset);
    snprintf((char *)buf + n + 8, 24, "%s", rs ? rs->id : "simpsons");
    return n + TRAILER_SIZE;
}

int state_read(Machine *m, const uint8_t *buf, size_t len)
{
    size_t n = state_size();
    snprintf(s_file_set, sizeof s_file_set, "simpsons");
    if (len == n + TRAILER_SIZE && !memcmp(buf + n, TRAILER_MAGIC, 8)) {
        memcpy(s_file_set, buf + n + 8, 24);
        s_file_set[23] = 0;
        len = n;
    } else if (len != n) {
        return len ? -2 : -1;
    }
    const RomSet *rs = romset_get(m->romset);
    if (strcmp(s_file_set, rs ? rs->id : "simpsons"))
        return -3; /* de otra versión del juego */
    return state_load(m, buf, len) == 0 ? 0 : -2;
}

int state_save_file(const Machine *m, const char *path)
{
    uint8_t *buf = (uint8_t *)malloc(state_file_size());
    if (!buf)
        return -1;
    size_t n = state_write(m, buf);
    FILE *f = fopen(path, "wb");
    int ok = f && fwrite(buf, 1, n, f) == n;
    if (f && fclose(f))
        ok = 0;
    free(buf);
    return ok ? 0 : -1;
}

int state_load_file(Machine *m, const char *path)
{
    size_t max = state_file_size() + 1; /* uno de más para notar un archivo más largo */
    FILE *f = fopen(path, "rb");
    if (!f)
        return -1;
    uint8_t *buf = (uint8_t *)malloc(max);
    size_t got = buf ? fread(buf, 1, max, f) : 0;
    fclose(f);
    if (!buf)
        return -1;
    int r = state_read(m, buf, got);
    free(buf);
    return r;
}
