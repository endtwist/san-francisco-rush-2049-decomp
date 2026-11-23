/*
 * survey — finds which game functions each game function reaches when run in mipsi.
 *
 * A command-line tool for choosing capture parents for the oracle: it loads an RDRAM dump
 * (gzip accepted; word-swapped mupen dumps are de-swapped, detected by the boot entry word at
 * 0x400), then runs each function of an address list in the mipsi interpreter with zero
 * arguments and a step budget, and records which of the target addresses it reaches. A parent
 * that reaches a target does so with real arguments and memory, which makes it a usable capture
 * context.
 * usage: survey DUMP.bin[.gz] ADDRLIST.txt [BUDGET] > out.tsv; each output row is parent, ok (1 or 0),
 * instruction count, then target:hits pairs.
 *
 * ROM: none (C helper)
 */
#include "mipsi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include <setjmp.h>

/* the interpreter's watchdog names the driver's fault state (the ports' runtime, pp_registry.c, defines it for the other programs) */
jmp_buf *pp_fault_jmp;
char pp_fault_msg[200];

#define MAXF 2048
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
        printf("%08X\t%d\t%llu\t", g_addr[p], r == 0, c.icount);
        int first = 1;
        for (int i = 0; i < g_n; i++)
            if (g_hits[i]) { printf("%s%08X:%ld", first ? "" : ",", g_addr[i], g_hits[i]); first = 0; }
        printf("\n");
    }
    return 0;
}
