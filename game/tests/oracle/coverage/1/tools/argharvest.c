/* coverage/1/tools/argharvest.c — real argument values seen at calls.
 * Like rt/survey.c (every game function run zero-arg in mipsi on a real dump),
 * but the call observer records, per callee in ADDRLIST, the distinct register
 * argument tuples (a0..a3, f12, f14, f16 bits) it was entered with (max 48
 * per callee). Feeds the direct-case generator's per-parameter value pools.
 * usage: argharvest DUMP ADDRLIST [BUDGET] > out.tsv  (callee a0 a1 a2 a3 f12 f14 f16) */
#include "mipsi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#define MAXF 2048
#define PER 48
static uint32_t g_addr[MAXF]; static int g_n;
static uint32_t g_tup[MAXF][PER][7]; static int g_cnt[MAXF];
static int find(uint32_t a) { int lo = 0, hi = g_n - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_addr[m] == a) return m; if (g_addr[m] < a) lo = m + 1; else hi = m - 1; } return -1; }
static void obs(MipsCpu *c, uint32_t t, uint32_t site, void *u)
{
    (void)site; (void)u;
    int i = find(t); if (i < 0 || g_cnt[i] >= PER) return;
    uint32_t v[7] = { (uint32_t)c->r[4], (uint32_t)c->r[5], (uint32_t)c->r[6], (uint32_t)c->r[7], c->f[12], c->f[14], c->f[16] };
    for (int k = 0; k < g_cnt[i]; k++) if (!memcmp(g_tup[i][k], v, sizeof v)) return;
    memcpy(g_tup[i][g_cnt[i]++], v, sizeof v);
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
        for (uint32_t i = 0; i < MIPSI_RAM_SIZE; i += 4) { uint8_t t0 = base[i], t1 = base[i + 1];
            base[i] = base[i + 3]; base[i + 1] = base[i + 2]; base[i + 2] = t1; base[i + 3] = t0; }
    FILE *l = fopen(argv[2], "r"); unsigned a;
    while (g_n < MAXF && fscanf(l, "%x", &a) == 1) g_addr[g_n++] = a;
    fclose(l);
    qsort(g_addr, g_n, 4, cmpu);
    mipsi_mem = malloc(MIPSI_MEM_SIZE);
    mipsi_set_call_observer(obs, NULL);
    uint64_t budget = argc > 3 ? strtoull(argv[3], 0, 0) : 3000000;
    for (int p = 0; p < g_n; p++) {
        memcpy(mipsi_mem, base, MIPSI_MEM_SIZE);
        MipsCpu c; mipsi_init(&c); mipsi_call(&c, g_addr[p], budget);
    }
    for (int i = 0; i < g_n; i++) for (int k = 0; k < g_cnt[i]; k++) {
        printf("%08X", g_addr[i]);
        for (int j = 0; j < 7; j++) printf(" %08X", g_tup[i][k][j]);
        printf("\n");
    }
    return 0;
}
