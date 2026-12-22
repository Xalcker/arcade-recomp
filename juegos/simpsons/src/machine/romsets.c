#include "romsets.h"
#include <stdio.h>
#include <string.h>

#define R(name, crc) { name, crc }
#define ROMSET(id, parent, players, title, p0, p1, p2, p3, audio, nv) \
    { #id, parent, players, title, { p0, p1, p2, p3 }, audio, nv },

static const RomSet k_sets[] = {
#include "romsets.def"
};

#undef ROMSET
#undef R

#define NSETS ((int)(sizeof k_sets / sizeof k_sets[0]))

/* Gráficos y sonido: iguales en todas las versiones. */
static const RomCommon k_common[] = {
    { "072-b07.18h", 0x80000, 0xba1ec910 }, { "072-b06.16h", 0x80000, 0xcf2bbcab },
    { "072-b08.3n", 0x100000, 0x7de500ad }, { "072-b09.8n", 0x100000, 0xaa085093 },
    { "072-b10.12n", 0x100000, 0x577dbd53 }, { "072-b11.16l", 0x100000, 0x55fab05d },
    { "072-d05.1f", 0x100000, 0x1397a73b }, { "072-d04.1d", 0x40000, 0x78778013 },
};

int romset_count(void) { return NSETS; }

const RomSet *romset_get(int i) { return i >= 0 && i < NSETS ? &k_sets[i] : NULL; }

int romset_find(const char *id)
{
    for (int i = 0; i < NSETS; i++)
        if (!strcmp(k_sets[i].id, id))
            return i;
    return -1;
}

const RomCommon *romset_common(int *count)
{
    if (count)
        *count = (int)(sizeof k_common / sizeof k_common[0]);
    return k_common;
}

uint32_t romset_crc32(const uint8_t *p, size_t n)
{
    static uint32_t tab[256];
    if (!tab[1])
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++)
                c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
            tab[i] = c;
        }
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++)
        c = tab[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return ~c;
}

/* ¿Existe el archivo con exactamente ese tamaño? */
static int file_has_size(const char *path, size_t size)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    int ok = 0;
    if (fseek(f, 0, SEEK_END) == 0) {
        long n = ftell(f);
        ok = n >= 0 && (size_t)n == size;
    }
    fclose(f);
    return ok;
}

/* Nombres con el mismo CRC en las demás versiones (alternativas para el mismo archivo). */
static int alt_names(const RomFile *f, const char **out, int max)
{
    int n = 0;
    for (int i = 0; i < NSETS && n < max; i++) {
        const RomFile *c[6] = { &k_sets[i].prog[0], &k_sets[i].prog[1], &k_sets[i].prog[2], &k_sets[i].prog[3],
                                &k_sets[i].audio, &k_sets[i].nv };
        for (int k = 0; k < 6 && n < max; k++) {
            if (c[k]->crc != f->crc || !strcmp(c[k]->name, f->name))
                continue;
            int dup = 0;
            for (int j = 0; j < n; j++)
                if (!strcmp(out[j], c[k]->name))
                    dup = 1;
            if (!dup)
                out[n++] = c[k]->name;
        }
    }
    return n;
}

int romset_locate(const char *root, int set, const RomFile *f, size_t size, char *path, size_t pathlen)
{
    const char *names[16];
    int nn = 0;
    names[nn++] = f->name;
    nn += alt_names(f, names + 1, 15);
    /* carpetas: la del set, la raíz y las de las demás versiones */
    for (int d = -2; d < NSETS; d++) {
        char dir[1024];
        if (d == -2)
            snprintf(dir, sizeof dir, "%s/%s", root, k_sets[set].id);
        else if (d == -1)
            snprintf(dir, sizeof dir, "%s", root);
        else if (d == set)
            continue;
        else
            snprintf(dir, sizeof dir, "%s/%s", root, k_sets[d].id);
        for (int k = 0; k < nn; k++) {
            char p[1280];
            snprintf(p, sizeof p, "%s/%s", dir, names[k]);
            if (file_has_size(p, size)) {
                snprintf(path, pathlen, "%s", p);
                return 0;
            }
        }
    }
    return -1;
}

static int check_file(const char *root, int set, const RomFile *f, size_t size, char *why, size_t whylen)
{
    char p[1280];
    if (romset_locate(root, set, f, size, p, sizeof p) == 0)
        return 0;
    snprintf(why, whylen, "falta %s (%u bytes)", f->name, (unsigned)size);
    return -1;
}

int romset_check_program(const char *root, int set, char *why, size_t whylen)
{
    if (set < 0 || set >= NSETS) {
        snprintf(why, whylen, "versión desconocida");
        return -1;
    }
    for (int i = 0; i < 4; i++)
        if (check_file(root, set, &k_sets[set].prog[i], ROMSET_PROG_SIZE, why, whylen))
            return -1;
    return check_file(root, set, &k_sets[set].audio, ROMSET_PROG_SIZE, why, whylen);
}

int romset_check(const char *root, int set, char *why, size_t whylen)
{
    if (romset_check_program(root, set, why, whylen))
        return -1;
    if (check_file(root, set, &k_sets[set].nv, ROMSET_NV_SIZE, why, whylen))
        return -1;
    int n;
    const RomCommon *c = romset_common(&n);
    for (int i = 0; i < n; i++) {
        RomFile f = { c[i].name, c[i].crc };
        if (check_file(root, set, &f, c[i].size, why, whylen))
            return -1;
    }
    return 0;
}

void romset_coverage_path(const char *parent_cov, int set, char *out, size_t outlen)
{
    if (set <= ROMSET_PARENT || set >= NSETS) {
        snprintf(out, outlen, "%s", parent_cov);
        return;
    }
    const char *slash = strrchr(parent_cov, '/');
    const char *bslash = strrchr(parent_cov, '\\');
    if (bslash && (!slash || bslash > slash))
        slash = bslash;
    int dirlen = slash ? (int)(slash - parent_cov) + 1 : 0;
    snprintf(out, outlen, "%.*s%s_cov.txt", dirlen, parent_cov, k_sets[set].id);
}
