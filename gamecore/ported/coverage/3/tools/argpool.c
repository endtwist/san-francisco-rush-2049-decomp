/* coverage/3/tools/argpool.c — harvest REAL argument vectors from a real
 * RDRAM dump: every address in ADDRLIST is run with zero args in mipsi (as
 * rt/survey.c does); at every call (jal/jalr) to an address in ADDRLIST the
 * callee's a0..a3 and f12/f14 are recorded (distinct vectors, capped per
 * target). These are arguments the ROM itself computed from the real state;
 * fuzzdirect.py feeds them (or a sibling function's) to functions no real
 * context reaches, as direct oracle cases on the same dump.
 * usage: argpool DUMP ADDRLIST [BUDGET] [CAP] > out.tsv
 *   out: target a0 a1 a2 a3 f12 f14 (hex) */
#include "mipsi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#define MAXF 16384
#define CAP_MAX 64
static uint32_t g_addr[MAXF];
static int g_n, g_cap = 24;
typedef struct { uint32_t v[6]; } Vec;
static Vec *g_vec;          /* [MAXF][CAP_MAX] */
static int g_nv[MAXF];

static int find(uint32_t a)
{
    int lo = 0, hi = g_n - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_addr[m] == a) return m; if (g_addr[m] < a) lo = m + 1; else hi = m - 1; }
    return -1;
}
static void obs(MipsCpu *c, uint32_t t, uint32_t site, void *u)
{
    (void)site; (void)u;
    int i = find(t);
    if (i < 0 || g_nv[i] >= g_cap) return;
    Vec v = {{ (uint32_t)c->r[4], (uint32_t)c->r[5], (uint32_t)c->r[6], (uint32_t)c->r[7], c->f[12], c->f[14] }};
    Vec *b = g_vec + (size_t)i * CAP_MAX;
    for (int k = 0; k < g_nv[i]; k++) if (!memcmp(&b[k], &v, sizeof v)) return;
    b[g_nv[i]++] = v;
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
    uint64_t budget = argc > 3 ? strtoull(argv[3], 0, 0) : 3000000;
    if (argc > 4) g_cap = atoi(argv[4]);
    if (g_cap > CAP_MAX) g_cap = CAP_MAX;
    g_vec = calloc((size_t)MAXF * CAP_MAX, sizeof(Vec));
    mipsi_mem = malloc(MIPSI_MEM_SIZE);
    mipsi_set_call_observer(obs, NULL);
    for (int p = 0; p < g_n; p++) {
        memcpy(mipsi_mem, base, MIPSI_MEM_SIZE);
        MipsCpu c;
        mipsi_init(&c);
        mipsi_call(&c, g_addr[p], budget);
    }
    for (int i = 0; i < g_n; i++)
        for (int k = 0; k < g_nv[i]; k++) {
            Vec *v = g_vec + (size_t)i * CAP_MAX + k;
            printf("%08X %08X %08X %08X %08X %08X %08X\n", g_addr[i], v->v[0], v->v[1], v->v[2], v->v[3], v->v[4], v->v[5]);
        }
    return 0;
}
