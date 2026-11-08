/* ipacheck.c — is a DIRECT oracle case meaningful? A direct case passes the
 * C parameters in o32 registers (a0-a3 / f12,f14 / stack). An -O3 group
 * function whose ROM code takes parameters in other registers (IPA: $t1,
 * $s0, $f20 ...) would then run on whatever those registers hold, and a PASS
 * would not be evidence. This tool runs the ROM function in mipsi twice on the
 * same dump and o32 arguments, once with every NON-argument register zero and
 * once filled with junk; if RDRAM or the return value differ, the ROM reads a
 * non-o32 register (IPA) and the direct case is flagged.
 *   ipacheck CASEFILE ADDRMAP   (ADDRMAP: "NAME HEXADDR SIG" lines)
 *   prints: NAME DUMP  OK|IPA|FAULT
 * Build: cc -O2 -I gamecore/ported/rt ipacheck.c gamecore/ported/rt/mipsi.c -lz */
#include "mipsi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

static uint8_t *base, *r1;
static char lastdump[1024];
static int load(const char *p)
{
    if (!strcmp(p, lastdump)) return 1;
    gzFile f = gzopen(p, "rb");
    if (!f || gzread(f, base, MIPSI_RAM_SIZE) != (int)MIPSI_RAM_SIZE) { if (f) gzclose(f); return 0; }
    gzclose(f);
    if (!(base[0x400] == 0x3C && base[0x401] == 0x08))
        for (uint32_t i = 0; i < MIPSI_RAM_SIZE; i += 4) {
            uint8_t t0 = base[i], t1 = base[i + 1];
            base[i] = base[i + 3]; base[i + 1] = base[i + 2]; base[i + 2] = t1; base[i + 3] = t0;
        }
    snprintf(lastdump, sizeof lastdump, "%s", p);
    return 1;
}
static uint32_t rd32(uint32_t va) { int ok; uint32_t p = mipsi_phys(va, &ok);
    return (uint32_t)mipsi_mem[p] << 24 | mipsi_mem[p+1] << 16 | mipsi_mem[p+2] << 8 | mipsi_mem[p+3]; }
static void wr32(uint32_t va, uint32_t v) { int ok; uint32_t p = mipsi_phys(va, &ok);
    mipsi_mem[p] = v >> 24; mipsi_mem[p+1] = v >> 16; mipsi_mem[p+2] = v >> 8; mipsi_mem[p+3] = v; }

static int run(uint32_t addr, const char *sig, char **tok, int ntok, int junk, uint64_t *v0, uint32_t *f0)
{
    memcpy(mipsi_mem, base, MIPSI_RAM_SIZE);
    memset(mipsi_mem + MIPSI_RAM_SIZE, 0, MIPSI_MEM_SIZE - MIPSI_RAM_SIZE);
    MipsCpu c; mipsi_init(&c);
    if (junk) {
        for (int r = 1; r < 32; r++) if (r != 29 && r != 31 && !(r >= 4 && r <= 7)) c.r[r] = 0x80123450u + 0x1111 * r;
        for (int f = 0; f < 32; f++) if (f != 12 && f != 13 && f != 14 && f != 15) c.f[f] = 0x3F800000u + 0x10101 * f;
    }
    uint32_t sp = (uint32_t)c.r[29];
    int slot = 0, nf = 0, fp_ok = 1;
    for (int i = 0; sig[i] && i < ntok; i++) {
        char k = sig[i]; const char *t = tok[i];
        uint32_t w;
        if (!strncmp(t, "f:", 2)) { float fv = strtof(t + 2, 0); memcpy(&w, &fv, 4); }
        else if (t[0] == '*') w = rd32((uint32_t)strtoul(t + 1, 0, 0));
        else w = (uint32_t)strtoll(t, 0, 0);
        if (k == 'f' && fp_ok && nf < 2) { c.f[12 + 2 * nf] = w; nf++; slot++; continue; }
        fp_ok = 0;
        if (slot < 4) c.r[4 + slot] = (uint64_t)(int64_t)(int32_t)w; else wr32(sp + 4 * slot, w);
        slot++;
    }
    int rc = mipsi_call(&c, addr, 200000000);
    *v0 = c.r[2]; *f0 = c.f[0];
    return rc;
}

int main(int argc, char **argv)
{
    if (argc < 3) return 2;
    base = calloc(1, MIPSI_MEM_SIZE); r1 = malloc(MIPSI_RAM_SIZE);
    mipsi_mem = calloc(1, MIPSI_MEM_SIZE);
    static char names[4096][64], sigs[4096][24], rets[4096][4]; static uint32_t addrs[4096]; static int bits[4096]; int n = 0;
    FILE *m = fopen(argv[2], "r");
    while (n < 4096 && fscanf(m, "%63s %x %23s %3s %d", names[n], &addrs[n], sigs[n], rets[n], &bits[n]) == 5) { if (!strcmp(sigs[n], "-")) sigs[n][0] = 0; n++; }
    fclose(m);
    FILE *cf = fopen(argv[1], "r"); char line[2048];
    const char *root = getenv("ROOT"), *var = getenv("COV2VAR");
    while (fgets(line, sizeof line, cf)) {
        if (strncmp(line, "direct ", 7)) continue;
        char *tok[24]; int nt = 0;
        for (char *t = strtok(line, " \t\n"); t && nt < 24 && t[0] != '#'; t = strtok(NULL, " \t\n")) tok[nt++] = t;
        if (nt < 3) continue;
        int fi = -1; for (int i = 0; i < n; i++) if (!strcmp(names[i], tok[1])) fi = i;
        if (fi < 0) continue;
        char path[1200]; const char *d = tok[2];
        if (!strncmp(d, "${ROOT}", 7)) snprintf(path, sizeof path, "%s%s", root, d + 7);
        else if (!strncmp(d, "${COV2VAR}", 10)) snprintf(path, sizeof path, "%s%s", var, d + 10);
        else snprintf(path, sizeof path, "%s", d);
        if (!load(path)) { printf("%s %s NODUMP\n", tok[1], d); continue; }
        uint64_t a0, b0; uint32_t af, bf;
        int ra = run(addrs[fi], sigs[fi], tok + 3, nt - 3, 0, &a0, &af);
        memcpy(r1, mipsi_mem, MIPSI_RAM_SIZE);
        int rb = run(addrs[fi], sigs[fi], tok + 3, nt - 3, 1, &b0, &bf);
        /* RDRAM words that differ only because a junk register was SAVED
         * (libultra thread context, spills) hold the junk constant verbatim:
         * ignore those; any other difference is computation on a non-o32 reg. */
        long comp = 0;
        for (uint32_t i = 0; i < MIPSI_RAM_SIZE; i += 4) {
            if (!memcmp(r1 + i, mipsi_mem + i, 4)) continue;
            uint32_t w = (uint32_t)mipsi_mem[i] << 24 | mipsi_mem[i+1] << 16 | mipsi_mem[i+2] << 8 | mipsi_mem[i+3];
            int isjunk = 0;
            for (int r = 1; r < 32; r++) if (w == 0x80123450u + 0x1111u * r || w == 0x3F800000u + 0x10101u * r) isjunk = 1;
            if (!isjunk) comp++;
        }
        int retdiff = 0;
        if (rets[fi][0] == 'i') { uint32_t mk = bits[fi] >= 32 ? 0xFFFFFFFFu : ((1u << bits[fi]) - 1); retdiff = (((uint32_t)a0 ^ (uint32_t)b0) & mk) != 0; }
        else if (rets[fi][0] == 'f' || rets[fi][0] == 'd') retdiff = af != bf;
        const char *v = (ra || rb) ? "FAULT" : (comp || retdiff) ? "IPA" : "OK";
        printf("%s %s %s\n", tok[1], strrchr(d, '/') ? strrchr(d, '/') + 1 : d, v);
    }
    return 0;
}
