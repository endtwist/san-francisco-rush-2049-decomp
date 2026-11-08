/* deepsurvey.c — wave-1 rt/survey.c (read-only, gamecore/ported/rt) plus
 * libultra stubs (gamecore/wave2/vehicle/test/os_stubs.txt: return 0 immediately), so top-level game
 * functions that block on messages / touch cop0 run further in mipsi.
 * usage: deepsurvey DUMP ADDRLIST STUBLIST [BUDGET] [PARENTLIST] > tsv
 *   out: parent \t ok \t icount \t target:hits,... (targets = ADDRLIST) */
#include "mipsi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#define MAXF 4096
static uint32_t g_addr[MAXF], g_par[MAXF];
static int g_n, g_np;
static long g_hits[MAXF];
static int find(uint32_t a)
{
    int lo = 0, hi = g_n - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_addr[m] == a) return m; if (g_addr[m] < a) lo = m + 1; else hi = m - 1; }
    return -1;
}
static uint32_t g_ring[8]; static int g_ri;
static void obs(MipsCpu *c, uint32_t t, uint32_t site, void *u) { (void)c; (void)site; (void)u; g_ring[g_ri++ & 7] = t; int i = find(t); if (i >= 0) g_hits[i]++; }
static int stub(MipsCpu *c, uint32_t a, void *u) { (void)a; (void)u; c->r[2] = 0; return 1; }
static int cmpu(const void *a, const void *b) { uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b; return x < y ? -1 : x > y; }
int main(int argc, char **argv)
{
    if (argc < 4) return 2;
    uint8_t *base = calloc(1, MIPSI_MEM_SIZE);
    gzFile f = gzopen(argv[1], "rb");
    if (!f || gzread(f, base, MIPSI_RAM_SIZE) != (int)MIPSI_RAM_SIZE) { fprintf(stderr, "dump\n"); return 1; }
    gzclose(f);
    if (!(base[0x400] == 0x3C && base[0x401] == 0x08))
        for (uint32_t i = 0; i < MIPSI_RAM_SIZE; i += 4) {
            uint8_t t0 = base[i], t1 = base[i + 1];
            base[i] = base[i + 3]; base[i + 1] = base[i + 2]; base[i + 2] = t1; base[i + 3] = t0;
        }
    FILE *l = fopen(argv[2], "r"); unsigned a;
    while (g_n < MAXF && fscanf(l, "%x", &a) == 1) g_addr[g_n++] = a;
    fclose(l);
    qsort(g_addr, g_n, 4, cmpu);
    uint32_t stubs[256]; int ns = 0; char line[256];
    FILE *s = fopen(argv[3], "r");
    while (s && fgets(line, sizeof line, s)) if (line[0] != '#' && sscanf(line, "%x", &a) == 1 && ns < 256) stubs[ns++] = a;
    if (s) fclose(s);
    uint64_t budget = argc > 4 ? strtoull(argv[4], 0, 0) : 3000000;
    if (argc > 5) { FILE *p = fopen(argv[5], "r"); while (p && g_np < MAXF && fscanf(p, "%x", &a) == 1) g_par[g_np++] = a; if (p) fclose(p); }
    else { memcpy(g_par, g_addr, sizeof g_addr); g_np = g_n; }
    mipsi_mem = malloc(MIPSI_MEM_SIZE);
    mipsi_set_call_observer(obs, NULL);
    for (int p = 0; p < g_np; p++) {
        memcpy(mipsi_mem, base, MIPSI_MEM_SIZE);
        memset(g_hits, 0, sizeof g_hits);
        mipsi_clear_hooks();
        for (int i = 0; i < ns; i++) mipsi_set_hook(stubs[i], stub, NULL);
        MipsCpu c; mipsi_init(&c);
        int r = mipsi_call(&c, g_par[p], budget);
        printf("%08X\t%d\t%llu\t", g_par[p], r == 0, (unsigned long long)c.icount);
        int first = 1;
        for (int i = 0; i < g_n; i++) if (g_hits[i]) { printf("%s%08X:%ld", first ? "" : ",", g_addr[i], g_hits[i]); first = 0; }
        printf("\t%s", r ? c.fault_msg : "");
        if (r) for (int k = 0; k < 8; k++) printf(" %08X", g_ring[(g_ri + k) & 7]);
        printf("\n");
    }
    return 0;
}
