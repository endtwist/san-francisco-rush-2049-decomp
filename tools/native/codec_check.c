/*
 * codec_check.c -- nat_inflate_decompress and nat_lzss_decompress (game/native/nat_host.c) against the game's own compressed data:
 * for every deflate / lzss resource of the resources MANIFEST, the stream in the ROM image is decoded and must equal the resource
 * file the extractor wrote (which the game's decoders produced). Development tool: reads the ROM and the resources folder given on
 * the command line, writes nothing, commits nothing.
 *
 *   codec_check ROM.z64 RESOURCES_DIR
 */
#include "native/nat_host.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

u8 *pp_scratch;
u32 pp_sp;
u8 *pp_p_slow(u32 a, u32 n) { fprintf(stderr, "pp_p_slow 0x%08X +%u\n", a, n); abort(); }
void pp_fault(const char *what, u32 addr) { fprintf(stderr, "FAULT %s 0x%08X\n", what, addr); abort(); }
u32 pp_call_i(u32 a, const char *s, const char *l, int n, ...) { (void)a; (void)s; (void)l; (void)n; abort(); }
void pp_call_v(u32 a, const char *s, const char *l, int n, ...) { (void)a; (void)s; (void)l; (void)n; abort(); }

static unsigned char *slurp(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    b = (unsigned char *)malloc(*n ? *n : 1);
    if (fread(b, 1, *n, f) != *n) { fclose(f); free(b); return NULL; }
    fclose(f);
    return b;
}

int main(int argc, char **argv)
{
    size_t romn, mn;
    unsigned char *rom, *man;
    char path[1024];
    int nd = 0, nl = 0, okd = 0, okl = 0, bad = 0;
    if (argc != 3) { fprintf(stderr, "usage: codec_check ROM.z64 RESOURCES_DIR\n"); return 2; }
    rom = slurp(argv[1], &romn);
    snprintf(path, sizeof path, "%s/data/MANIFEST.txt", argv[2]);
    man = slurp(path, &mn);
    if (!rom || !man) { fprintf(stderr, "cannot read the ROM or the manifest\n"); return 2; }
    man = (unsigned char *)realloc(man, mn + 1);
    man[mn] = 0;
    for (char *line = strtok((char *)man, "\n"); line; line = strtok(NULL, "\n")) {
        char file[512], kind[16];
        unsigned romoff, size, sz2 = 0;
        char *tab[10];
        int k = 0;
        char *p = line;
        if (strncmp(line, "res/", 4) != 0) continue;
        tab[k++] = p;
        for (; *p && k < 10; p++) if (*p == '\t') { *p = 0; tab[k++] = p + 1; }
        if (k < 10) continue;
        snprintf(file, sizeof file, "%s", tab[0]);
        snprintf(kind, sizeof kind, "%s", tab[3]);
        romoff = (unsigned)strtoul(tab[2], NULL, 0);
        size = (unsigned)strtoul(tab[4], NULL, 0);
        sz2 = (unsigned)strtoul(tab[9], NULL, 0);
        int is_d = !strcmp(kind, "deflate"), is_l = !strcmp(kind, "lzss");
        if (!is_d && !is_l) continue;
        size_t fn;
        snprintf(path, sizeof path, "%s/data/%s", argv[2], file);
        unsigned char *want = slurp(path, &fn);
        if (!want) { printf("cannot read %s\n", path); bad++; continue; }
        unsigned char *out = (unsigned char *)malloc(fn + 64);
        size_t avail = romoff < romn ? romn - romoff : 0, srclen = sz2 + 0x40 < avail ? sz2 + 0x40 : avail;
        int32_t n = is_d ? nat_inflate_decompress(rom + romoff, srclen, out, fn + 64) : nat_lzss_decompress(rom + romoff, srclen, out, fn + 64);
        int ok = n == (int32_t)fn && memcmp(out, want, fn) == 0;
        (void)size;
        if (is_d) { nd++; okd += ok; } else { nl++; okl += ok; }
        if (!ok) { bad++; printf("%s (%s): decoded %d bytes, file %zu\n", file, kind, n, fn); }
        free(out);
        free(want);
    }
    printf("codec_check: deflate %d/%d resources equal, lzss %d/%d resources equal\n", okd, nd, okl, nl);
    return bad != 0;
}
