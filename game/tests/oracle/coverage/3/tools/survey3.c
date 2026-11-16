/* coverage/3 copy of gamecore/ported/rt/survey.c with MAXF raised (extra overlay parents). */
/* survey.c — which game functions does each game function reach when run in
 * mipsi from a real dump with zero args? Used to find capture parents
 * (contexts that reach a target with REAL arguments and memory).
 * Copied from tools/plan/port_proto/rt/survey.c; change: word-swapped mupen
 * dumps are de-swapped on load (detected by the boot entry word at 0x400).
 * usage: survey DUMP.bin[.gz] ADDRLIST.txt [BUDGET] > out.tsv
 *   out: parent \t ok(1/0) \t icount \t target:hits,target:hits,... */
#include "mipsi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#define MAXF 16384
static uint32_t g_addr[MAXF];
static int g_n;
static long g_hits[MAXF];

static int find(uint32_t a)
{
    int lo = 0, hi = g_n - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_addr[m] == a) return m; if (g_addr[m] < a) lo = m + 1; else hi = m - 1; }
    return -1;
}
static void obs(MipsCpu *c, uint32_t t, uint32_t site, void *u)
{
    (void)c; (void)site; (void)u;
    int i = find(t);
    if (i >= 0) g_hits[i]++;
}
static int cmpu(const void *a, const void *b) { uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b; return x < y ? -1 : x > y; }

int main(int argc, char **argv)
{
    if (argc < 3) return 2;
    uint8_t *base = calloc(1, MIPSI_MEM_SIZE);
    gzFile f = gzopen(argv[1], "rb");
    if (!f || gzread(f, base, MIPSI_RAM_SIZE) != (int)MIPSI_RAM_SIZE) { fprintf(stderr, "dump\n"); return 1; }
    gzclose(f);
    if (!(base[0x400] == 0x3C && base[0x401] == 0x08))
        for (uint32_t i = 0; i < MIPSI_RAM_SIZE; i += 4) {
            uint8_t t0 = base[i], t1 = base[i + 1];
            base[i] = base[i + 3]; base[i + 1] = base[i + 2]; base[i + 2] = t1; base[i + 3] = t0;
        }
    FILE *l = fopen(argv[2], "r");
    unsigned a;
    while (g_n < MAXF && fscanf(l, "%x", &a) == 1) g_addr[g_n++] = a;
    fclose(l);
    qsort(g_addr, g_n, 4, cmpu);
    mipsi_mem = malloc(MIPSI_MEM_SIZE);
    mipsi_set_call_observer(obs, NULL);
    uint64_t budget = argc > 3 ? strtoull(argv[3], 0, 0) : 3000000;
    for (int p = 0; p < g_n; p++) {
        memcpy(mipsi_mem, base, MIPSI_MEM_SIZE);
        memset(g_hits, 0, sizeof g_hits);
        MipsCpu c;
        mipsi_init(&c);
        int r = mipsi_call(&c, g_addr[p], budget);
        printf("%08X\t%d\t%llu\t", g_addr[p], r == 0, (unsigned long long)c.icount);
        int first = 1;
        for (int i = 0; i < g_n; i++)
            if (g_hits[i]) { printf("%s%08X:%ld", first ? "" : ",", g_addr[i], g_hits[i]); first = 0; }
        printf("\n");
    }
    return 0;
}
