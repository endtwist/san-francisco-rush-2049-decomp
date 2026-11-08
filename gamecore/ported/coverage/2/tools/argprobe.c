/* argprobe.c — print the REAL arguments a target function receives when a
 * parent runs (zero args) in mipsi on a real RDRAM dump. Used to turn real
 * calls of a callee into direct oracle cases for its thin wrappers (e.g.
 * sign_extend_call -> func_8008E26C), so wrapper inputs are genuine.
 *   argprobe DUMP PARENTHEX TARGETHEX [MAXHITS]
 * prints: hit a0 a1 a2 a3 sp+16 sp+20 sp+24 f12 f14 (hex words; floats as bits+value)
 * Build: cc -O2 -I gamecore/ported/rt argprobe.c gamecore/ported/rt/mipsi.c -lz */
#include "mipsi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

static int g_hits, g_max;
static uint32_t rd32(uint32_t va) { int ok; uint32_t p = mipsi_phys(va, &ok); if (!ok) return 0;
    return (uint32_t)mipsi_mem[p] << 24 | mipsi_mem[p+1] << 16 | mipsi_mem[p+2] << 8 | mipsi_mem[p+3]; }
static int hook(MipsCpu *c, uint32_t addr, void *u)
{
    (void)addr; (void)u;
    float f12, f14; memcpy(&f12, &c->f[12], 4); memcpy(&f14, &c->f[14], 4);
    uint32_t sp = (uint32_t)c->r[29];
    printf("%d %08X %08X %08X %08X %08X %08X %08X f12=%08X(%g) f14=%08X(%g) s0=%08X s1=%08X ra=%08X\n", g_hits,
           (uint32_t)c->r[4], (uint32_t)c->r[5], (uint32_t)c->r[6], (uint32_t)c->r[7],
           rd32(sp + 16), rd32(sp + 20), rd32(sp + 24), c->f[12], f12, c->f[14], f14,
           (uint32_t)c->r[16], (uint32_t)c->r[17], (uint32_t)c->r[31]);
    return ++g_hits >= g_max ? 2 : 0;
}
int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "usage: argprobe DUMP PARENT TARGET [MAX]\n"); return 2; }
    mipsi_mem = calloc(1, MIPSI_MEM_SIZE);
    gzFile f = gzopen(argv[1], "rb");
    if (!f || gzread(f, mipsi_mem, MIPSI_RAM_SIZE) != (int)MIPSI_RAM_SIZE) { fprintf(stderr, "dump\n"); return 1; }
    gzclose(f);
    if (!(mipsi_mem[0x400] == 0x3C && mipsi_mem[0x401] == 0x08))
        for (uint32_t i = 0; i < MIPSI_RAM_SIZE; i += 4) {
            uint8_t t0 = mipsi_mem[i], t1 = mipsi_mem[i + 1];
            mipsi_mem[i] = mipsi_mem[i + 3]; mipsi_mem[i + 1] = mipsi_mem[i + 2]; mipsi_mem[i + 2] = t1; mipsi_mem[i + 3] = t0;
        }
    g_max = argc > 4 ? atoi(argv[4]) : 8;
    mipsi_set_hook((uint32_t)strtoul(argv[3], 0, 16), hook, NULL);
    MipsCpu c; mipsi_init(&c);
    int r = mipsi_call(&c, (uint32_t)strtoul(argv[2], 0, 16), 300000000);
    fprintf(stderr, "parent %s rc %d hits %d %s\n", argv[2], r, g_hits, c.fault ? c.fault_msg : "");
    return 0;
}
