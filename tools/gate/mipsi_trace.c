/* tools/gate/mipsi_trace.c — DEVELOPMENT-ONLY analysis (docs/075): run one ROM
 * function in the mipsi interpreter on a real RDRAM dump and log every data write
 * inside [LO, HI) with the writing PC, and every call (target, site). Used to find
 * which menu code writes the menu outputs (the code bytes come from the emulator
 * dump; nothing here ships).
 *
 * usage: mipsi_trace DUMP FUNC [--args A,B,..] [--poke ADDR:SIZE:HEX,..] [--stub ADDR[:V0],..]
 *                    [--range LO-HI] [--calls] [--budget N] [--out FILE]
 * --out FILE writes the 8 MB mirror after the call (big-endian). */
#include "mipsi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include <setjmp.h>
/* the watchdog in mipsi.c refers to the ported runtime's fault slot */
jmp_buf *pp_fault_jmp; char pp_fault_msg[200];

static MipsCpu *g_cpu;
static uint32_t g_lo = 0, g_hi = 0;
static int g_calls;
static uint32_t g_stub_v0[64], g_stub_a[64]; static int g_nstub;

static void wr(uint32_t phys, int sz)
{
    uint32_t a = 0x80000000u | phys;
    if (a < g_lo || a >= g_hi) return;
    uint32_t v = 0;
    for (int i = 0; i < sz && i < 4; i++) v = v << 8 | mipsi_mem[phys + i];
    printf("W pc=%08X addr=%08X sz=%d old=%0*X\n", g_cpu ? g_cpu->pc : 0, a, sz, sz * 2 > 8 ? 8 : sz * 2, v);
}
static void call_obs(MipsCpu *c, uint32_t target, uint32_t site, void *u)
{
    (void)u;
    if (g_calls) printf("C site=%08X -> %08X a0=%08X a1=%08X a2=%08X a3=%08X\n", site, target, (uint32_t)c->r[4], (uint32_t)c->r[5], (uint32_t)c->r[6], (uint32_t)c->r[7]);
}
static int stub_hook(MipsCpu *c, uint32_t addr, void *user)
{
    (void)addr;
    c->r[2] = (uint64_t)(int64_t)(int32_t)g_stub_v0[(int)(intptr_t)user];
    return 1;
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: mipsi_trace DUMP FUNC [opts]\n"); return 2; }
    mipsi_mem = calloc(1, MIPSI_MEM_SIZE);
    gzFile f = gzopen(argv[1], "rb");
    if (!f || gzread(f, mipsi_mem, MIPSI_RAM_SIZE) != (int)MIPSI_RAM_SIZE) { fprintf(stderr, "bad dump %s\n", argv[1]); return 2; }
    gzclose(f);
    /* de-swap detection: boot entry 0x80000400 starts lui t0,0x8003 (3C088003) */
    if (mipsi_mem[0x400] == 0x03 && mipsi_mem[0x403] == 0x3C)
        for (uint32_t i = 0; i < MIPSI_RAM_SIZE; i += 4) { uint8_t t = mipsi_mem[i]; mipsi_mem[i] = mipsi_mem[i + 3]; mipsi_mem[i + 3] = t; t = mipsi_mem[i + 1]; mipsi_mem[i + 1] = mipsi_mem[i + 2]; mipsi_mem[i + 2] = t; }
    uint32_t fn = (uint32_t)strtoul(argv[2], 0, 16);
    uint32_t args[8] = { 0 }; int nargs = 0;
    uint64_t budget = 200000000ull;
    const char *out = NULL;
    MipsCpu c; mipsi_init(&c);
    for (int i = 3; i < argc; i++) {
        if (!strcmp(argv[i], "--args") && i + 1 < argc) {
            char b[512]; snprintf(b, sizeof b, "%s", argv[++i]);
            for (char *q = strtok(b, ","); q && nargs < 8; q = strtok(NULL, ",")) args[nargs++] = (uint32_t)strtoul(q, 0, 16);
        } else if (!strcmp(argv[i], "--poke") && i + 1 < argc) {
            char b[4096]; snprintf(b, sizeof b, "%s", argv[++i]);
            for (char *q = strtok(b, ","); q; q = strtok(NULL, ",")) {
                unsigned a, s; unsigned long long v;
                if (sscanf(q, "%x:%u:%llx", &a, &s, &v) != 3) continue;
                for (unsigned k = 0; k < s; k++) mipsi_mem[(a & 0x1FFFFFFFu) + k] = (uint8_t)(v >> (8 * (s - 1 - k)));
            }
        } else if (!strcmp(argv[i], "--stub") && i + 1 < argc) {
            char b[2048]; snprintf(b, sizeof b, "%s", argv[++i]);
            for (char *q = strtok(b, ","); q && g_nstub < 64; q = strtok(NULL, ",")) {
                g_stub_a[g_nstub] = (uint32_t)strtoul(q, 0, 16) | 0x80000000u;
                char *cc = strchr(q, ':'); g_stub_v0[g_nstub] = cc ? (uint32_t)strtoul(cc + 1, 0, 16) : 0;
                mipsi_set_hook(g_stub_a[g_nstub], stub_hook, (void *)(intptr_t)g_nstub);
                g_nstub++;
            }
        } else if (!strcmp(argv[i], "--range") && i + 1 < argc) {
            sscanf(argv[++i], "%x-%x", &g_lo, &g_hi);
        } else if (!strcmp(argv[i], "--calls")) g_calls = 1;
        else if (!strcmp(argv[i], "--budget") && i + 1 < argc) budget = strtoull(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) out = argv[++i];
    }
    g_cpu = &c;
    mipsi_wr_hook = wr;
    mipsi_set_call_observer(call_obs, NULL);
    c.r[29] = (uint64_t)(int64_t)(int32_t)(MIPSI_STACK_TOP - 0x1000);
    for (int i = 0; i < nargs && i < 4; i++) c.r[4 + i] = (uint64_t)(int64_t)(int32_t)args[i];
    int rc = mipsi_call(&c, fn, budget);
    printf("END rc=%d v0=%08X icount=%llu %s\n", rc, (uint32_t)c.r[2], (unsigned long long)c.icount, c.fault ? c.fault_msg : "");
    if (out) { FILE *o = fopen(out, "wb"); if (o) { fwrite(mipsi_mem, 1, MIPSI_RAM_SIZE, o); fclose(o); } }
    return rc ? 1 : 0;
}
