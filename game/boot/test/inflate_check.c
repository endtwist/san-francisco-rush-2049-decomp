/* game/boot/test/inflate_check.c — gate of the ported DEFLATE decoder (game/boot/boot_inflate.c, references/audio-musyx.md)
 * on real game data, every function of the decoder running as C (the 11 ports installed as hand entries, as
 * boot_install() does in production; their callees memset / memcpy / heap alloc / free run as ROM code in mipsi):
 *
 *   1. every DEFLATE resource of the game's resource table (method 2): its compressed stream (read from the ROM:
 *      a development input, never shipped) is copied into RDRAM and inflated through inflate_ram 0x8000697C, the
 *      RAM-source entry the game uses at run time. The C output must equal the decoded resource in the resources
 *      folder (the shipped file: independent of this decoder, extracted by tools/standalone/extract.py) byte for
 *      byte and in length (heap alloc / free stubbed to one fixed block on both sides), and all 8 MB of RDRAM must equal the ROM decoder's (inflate_ram run as ROM code in mipsi
 *      on the same state);
 *   2. the real RAM-path call of the ghost2 session (emulator entry capture of 0x8000697C at the results screen,
 *      dumps/fA/caps; optional): C vs ROM, all 8 MB.
 * usage: inflate_check ROM.z64 RESOURCES_DIR DUMP [CAPTURE.bin(.gz)] */
#include "runtime/pp_rt.h"
#include "runtime/pp_mem.h"
#include "runtime/test/mipsi.h"
#include "boot.h"
#include <zlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

const PPPortInfo *const pp_registry[] = { 0 };
const int pp_registry_count = 0;
BootStats boot_stats;
void boot_os_spin(void) { pp_fault("inflate_check: not reached", 0); }
void boot_os_idle(void) { pp_fault("inflate_check: not reached", 0); for (;;) { } }

u32 boot_inflate_ram(const u8 *src, u32 len, u8 *dst, u32 dst_cap);
/* inflate_ram (0x8000697C) on the words of a caller: the stream and the destination are bytes of the image */
static u32 bi_inflate_ram(u32 src, u32 len, u32 dst)
{
    enum { CAPACITY = 0x400000 };
    u8 *scratch = (u8 *)malloc(CAPACITY);
    u32 written = boot_inflate_ram(mipsi_mem + (src & 0x1FFFFFFFu), len, scratch, CAPACITY);

    memcpy(mipsi_mem + (dst & 0x1FFFFFFFu), scratch, written);
    free(scratch);
    return written;
}

static u8 *g_rom; static long g_romlen;
static u8 *g_snap, *g_ref;
static u32 rd32(u32 a) { u8 *b = mipsi_mem + (a & 0x1FFFFFFFu); return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }

static int pool_hook(MipsCpu *c, u32 addr, void *u)
{
    (void)u;
    c->r[2] = addr == 0x800CC3C0u ? (u64)(s64)(s32)0x807C0000u : 0;
    return 1;
}

static int load_state(const char *path)
{
    memset(mipsi_mem, 0, PP_MEM_SIZE);
    size_t l = strlen(path);
    if (l > 3 && !strcmp(path + l - 3, ".gz")) {
        gzFile z = gzopen(path, "rb");
        if (!z) return -1;
        int got = gzread(z, mipsi_mem, GC_RDRAM_SIZE);
        gzclose(z);
        return got == (int)GC_RDRAM_SIZE ? 0 : -1;
    }
    return gc_rdram_load_dump(path) == (long)GC_RDRAM_SIZE ? 0 : -1;
}

/* the freed Huffman-table pool, excluded from the 8 MB compare of the resource runs only: huft_build copies its
 * stack temporary `struct huft r` whole (8 bytes) into the tables, and two padding bytes plus the unused half of
 * r.v are whatever its stack slot held. With every decoder function in C that slot never held the ROM's saved
 * registers, so those dead bytes differ (in 4 of the 134 resources). Nothing reads them: the
 * decoder reads only e, b and the used half of v, and the block is freed (0x800960D4) on return. The per-function
 * oracle (oracle_boot, one function in C) compares the pool byte for byte. 0 = compare everything. */
static u32 g_skip_lo, g_skip_hi;

/* ROM vs C on the current mipsi_mem state; returns the C return value, -1 on a mismatch / fault */
static long run_pair(u32 src, u32 len, u32 dst, const char *what)
{
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);
    MipsCpu c; mipsi_init(&c);
    c.r[29] = (u64)(s64)(s32)(PP_STACK_TOP - 0x800);
    c.r[4] = (u64)(s64)(s32)src; c.r[5] = len; c.r[6] = (u64)(s64)(s32)dst;
    pp_prefer_ports = 0;
    if (mipsi_call(&c, 0x8000697Cu, 4000000000ull)) { printf("FAIL %s: ROM fault %s\n", what, c.fault_msg); return -1; }
    u32 rv = (u32)c.r[2];
    memcpy(g_ref, mipsi_mem, PP_MEM_SIZE);
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    pp_prefer_ports = 1;
    pp_sp = PP_STACK_TOP - 0x800;
    u32 cv = bi_inflate_ram(src, len, dst);
    long nd = 0; u32 first = 0;
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++)
        if (mipsi_mem[i] != g_ref[i] && !(i >= g_skip_lo && i < g_skip_hi)) { if (!nd) first = i; nd++; }
    if (nd || cv != rv) {
        printf("FAIL %s: return ROM 0x%X C 0x%X, %ld bytes differ (first 0x%08X)\n", what, rv, cv, nd, 0x80000000u | first);
        return -1;
    }
    return cv;
}

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "usage: inflate_check ROM.z64 RESOURCES_DIR DUMP [CAPTURE]\n"); return 2; }
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror(argv[1]); return 2; }
    fseek(f, 0, SEEK_END); g_romlen = ftell(f); fseek(f, 0, SEEK_SET);
    g_rom = malloc((size_t)g_romlen);
    if (fread(g_rom, 1, (size_t)g_romlen, f) != (size_t)g_romlen) return 2;
    fclose(f);
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem;
    pp_scratch = mipsi_mem + GC_RDRAM_SIZE;
    g_snap = malloc(PP_MEM_SIZE); g_ref = malloc(PP_MEM_SIZE);
    u8 *base = malloc(PP_MEM_SIZE);
    if (load_state(argv[3])) { fprintf(stderr, "dump %s\n", argv[3]); return 2; }
    memcpy(base, mipsi_mem, PP_MEM_SIZE);
    if (boot_res_open(argv[2]) != 0) return 2;
    /* the resources run on the base state with the game heap replaced by one fixed block (heap alloc 0x800CC3C0 returns
     * 0x807C0000, free 0x800960D4 returns; the same on both sides), so a megabyte of output at 0x80100000 cannot
     * overwrite heap blocks the free walks; input at 0x80600000 */
    const u32 SRC = 0x80600000u, DST = 0x80100000u;
    mipsi_set_hook(0x800CC3C0u, pool_hook, NULL);
    mipsi_set_hook(0x800960D4u, pool_hook, NULL);
    g_skip_lo = 0x007C0000u; g_skip_hi = 0x007C0000u + 0x2EE0u;
    int n = 0, bad = 0;
    long total = 0;
    for (u32 id = 0; id < 183; id++) {
        memcpy(mipsi_mem, base, PP_MEM_SIZE);    /* the resource table is read from the base state */
        if (rd32(0x80123564u + 4 * id) != 2) continue;
        u32 rom = rd32(0x8011B5BCu + 4 * id), size = rd32(0x8002E580u + 4 * id);
        if (size > SRC - DST) { printf("skip id %u: 0x%X bytes\n", id, size); continue; }
        /* the stream's length (zlib, raw DEFLATE: a test-side measure only; the ROM decoder needs no length) */
        u32 len = 0;
        {
            z_stream zs; memset(&zs, 0, sizeof zs);
            static u8 sink[0x10000];
            inflateInit2(&zs, -15);
            zs.next_in = g_rom + rom; zs.avail_in = (u32)g_romlen - rom;
            int zr;
            do { zs.next_out = sink; zs.avail_out = sizeof sink; zr = inflate(&zs, Z_NO_FLUSH); } while (zr == Z_OK);
            len = (u32)zs.total_in + 8;     /* the ROM's 16-bit reads look ahead past the last code */
            inflateEnd(&zs);
            if (zr != Z_STREAM_END || len > 0x100000u) { printf("FAIL resource %u: not a raw DEFLATE stream (zlib %d)\n", id, zr); bad++; continue; }
        }
        memcpy(mipsi_mem, base, PP_MEM_SIZE);
        memcpy(mipsi_mem + (SRC & 0x1FFFFFFFu), g_rom + rom, len);
        char what[64]; snprintf(what, sizeof what, "resource %u (rom 0x%06X)", id, rom);
        long cv = run_pair(SRC, len, DST, what);
        n++;
        if (cv < 0) { bad++; continue; }
        /* the shipped decoded resource (boot_res.c: the bytes the host loader serves for this ROM offset) */
        u8 *got = malloc((size_t)cv + 1);
        memcpy(got, mipsi_mem + (DST & 0x1FFFFFFFu), (size_t)cv);
        long wl = boot_res_load_by_rom_n64(rom, pp_p(DST, SRC - DST), SRC - DST);
        int ok = wl == cv && !memcmp(got, mipsi_mem + (DST & 0x1FFFFFFFu), (size_t)cv);
        if (!ok) { bad++; printf("FAIL %s: C output 0x%lX bytes, resources folder 0x%lX bytes%s\n", what, cv, wl, wl == cv ? " (content differs)" : ""); }
        else total += cv;
        free(got);
    }
    mipsi_del_hook(0x800CC3C0u);
    mipsi_del_hook(0x800960D4u);
    g_skip_lo = g_skip_hi = 0;
    printf("%s inflate_check: %d DEFLATE resources inflated by the C port = ROM decoder = resources folder (%ld bytes), %d mismatch\n",
           bad ? "FAIL" : "PASS", n, total, bad);
    if (argc > 4) {
        if (load_state(argv[4])) printf("SKIP inflate_check capture %s: missing\n", argv[4]);
        else {
            long cv = run_pair(0x80218A78u, 0x654u, 0x8028FEA0u, "ghost2 capture");
            if (cv < 0) bad++;
            else printf("PASS inflate_check: the real RAM-path call (ghost2, 0x800CBE08) inflates 0x654 -> 0x%lX bytes, C = ROM (8 MB; pool 0x%08X)\n", cv, rd32(0x800354C4u));
        }
    }
    return bad ? 1 : 0;
}
