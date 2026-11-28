/* game/boot/test/lzss_check.c — ROM-vs-C check of the LZSS endpoint's
 * globals: the ROM decoder 0x80004AFC runs in mipsi on a
 * real front-end state with its PI side modelled (osPiStartDma copies the
 * cartridge bytes and posts one message on the queue it names; osRecvMesg
 * with NO_BLOCK takes one or returns -1; the cache op returns), for every
 * LZSS resource of the game's tables; then the boot port bsp_lzss_decode
 * (output from the resources folder) runs on the same state. Compared:
 * the decoded output, the return value, 0x800354A0 (next window ROM
 * address) and 0x80035480 (window toggle).
 * usage: lzss_check ROM.z64 RESOURCES_DIR DUMP */
#include "../tools/native/harness/n64_ser.h"
#include "runtime/pp_rt.h"
#include "runtime/pp_registry.h"
#include "runtime/test/mipsi.h"
#include "boot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

const PPPortInfo *const pp_registry[] = { 0 };
const int pp_registry_count = 0;

/* the port and the native globals of the decoder (native/types.h: gLzssSrc, gLzssToggle; the output goes to the host window of DST) */
s32 bsp_lzss(u32 rom, void *dst);
extern u32 gLzssSrc;
extern s32 gLzssToggle;
BootStats boot_stats;
void boot_os_spin(void) { pp_fault("lzss_check: not reached", 0); }
void boot_os_idle(void) { pp_fault("lzss_check: not reached", 0); for (;;) { } }

static u8 *g_rom; static long g_romlen; static int g_pending;
static u32 rd32(u32 a) { u8 *b = mipsi_mem + (a & 0x1FFFFFFFu); return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static int pi_hook(MipsCpu *c, u32 addr, void *u)
{
    (void)addr; (void)u;
    u32 sp = (u32)c->r[29], dev = (u32)c->r[7], dst = rd32(sp + 16), n = rd32(sp + 20);
    for (u32 i = 0; i < n; i++) mipsi_mem[(dst & 0x1FFFFFFFu) + i] = dev + i < (u32)g_romlen ? g_rom[dev + i] : 0;
    g_pending++;
    c->r[2] = 0;
    return 1;
}
static int recv_hook(MipsCpu *c, u32 addr, void *u)
{
    (void)addr; (void)u;
    if (g_pending > 0) { g_pending--; c->r[2] = 0; } else c->r[2] = (u64)(s64)-1;
    return 1;
}
static int ret_hook(MipsCpu *c, u32 addr, void *u) { (void)addr; (void)u; c->r[2] = 0; return 1; }

/* host stubs the boot port reaches (osInvalDCache through pp_call -> ROM in mipsi is fine) */
int main(int argc, char **argv)
{
    if (argc != 4) { fprintf(stderr, "usage: lzss_check ROM.z64 RESOURCES_DIR DUMP\n"); return 2; }
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror(argv[1]); return 2; }
    fseek(f, 0, SEEK_END); g_romlen = ftell(f); fseek(f, 0, SEEK_SET);
    g_rom = malloc((size_t)g_romlen);
    if (fread(g_rom, 1, (size_t)g_romlen, f) != (size_t)g_romlen) return 2;
    fclose(f);
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem;
    pp_scratch = mipsi_mem + GC_RDRAM_SIZE;
    pp_prefer_ports = 0;
    u8 *snap = malloc(PP_MEM_SIZE), *ref = malloc(PP_MEM_SIZE);
    memset(mipsi_mem, 0, PP_MEM_SIZE);
    if (gc_rdram_load_dump(argv[3]) != (long)GC_RDRAM_SIZE) { fprintf(stderr, "dump %s\n", argv[3]); return 2; }
    memcpy(snap, mipsi_mem, PP_MEM_SIZE);
    if (boot_res_open(argv[2]) != 0) return 2;
    mipsi_set_hook(0x80008630u, pi_hook, NULL);
    mipsi_set_hook(0x80007270u, recv_hook, NULL);
    mipsi_set_hook(0x800084E0u, ret_hook, NULL);
    const u32 DST = 0x80500000u;
    u8 *out = malloc(0x2F0000u);
    int n = 0, bad = 0;
    for (u32 id = 0; id < 183; id++) {
        if (rd32(0x80123564u + 4 * id) != 1) continue;
        u32 rom = rd32(0x8011B5BCu + 4 * id), size = rd32(0x8002E580u + 4 * id);
        if (size > 0x2F0000u) continue;
        memcpy(mipsi_mem, snap, PP_MEM_SIZE);
        g_pending = 0;
        MipsCpu c; mipsi_init(&c);
        c.r[29] = (u64)(s64)(s32)(PP_STACK_TOP_N64 - 0x800);
        c.r[4] = rom; c.r[5] = (u64)(s64)(s32)DST;
        if (mipsi_call(&c, 0x80004AFCu, 2000000000ull)) { printf("FAIL id %u: REF fault %s\n", id, c.fault_msg); bad++; continue; }
        u32 rv = (u32)c.r[2], a0 = rd32(0x800354A0u), t0 = rd32(0x80035480u);
        memcpy(ref, mipsi_mem, PP_MEM_SIZE);
        memcpy(mipsi_mem, snap, PP_MEM_SIZE);
        pp_sp_set_n64(PP_STACK_TOP_N64 - 0x800);
        /* the port decodes into a host buffer (the destination is a native pointer; the check has no native state of the image, where
         * n64_map_host(DST) would be a token whose bytes are not the window the ROM decoder wrote) */
        memset(out, 0, 0x2F0000u);
        u32 cv = (u32)bsp_lzss(rom, out);
        u32 b0 = gLzssSrc, b1 = (u32)gLzssToggle;
        int out_ok = rv == cv && !memcmp(ref + (DST & 0x1FFFFFFFu), out, rv);
        int ok = out_ok && a0 == b0 && t0 == b1;
        n++;
        if (!ok) bad++;
        printf("%s id %3u rom 0x%06X: ret ROM 0x%X C 0x%X, 0x800354A0 ROM 0x%08X C 0x%08X, 0x80035480 ROM %u C %u%s\n",
               ok ? "ok  " : "FAIL", id, rom, rv, cv, a0, b0, t0, b1, out_ok ? "" : " (output differs)");
    }
    printf("%s lzss_check: %d LZSS resources, %d mismatch\n", bad ? "FAIL" : "PASS", n, bad);
    return bad ? 1 : 0;
}
