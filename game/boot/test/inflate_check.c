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
 *   3. with INFLATE_DESIGNED=CASES:STREAMS:DUMPS in the environment: every whole-decoder line (`inf_ram`) of the designed streams of
 *      gen_cases_inflate.py (stored / fixed / dynamic blocks at their limits, bad blocks, incomplete and over-subscribed codes, zlib streams
 *      of every level and strategy), C vs ROM on the line's entry state with the heap block hooked as in 1. A line whose ROM run starts the
 *      cartridge refill DMA (0x80008630, stubbed: the ROM waits for a DMA a RAM source never started, boot_inflate.c) is the ROM's undefined
 *      case: counted as such, its result not compared.
 * The native decoder runs on the native state of the image (harness/state_native.c dc_native_import: the default heap its Huffman block is
 * taken from); the ROM decoder's own state words are left out of every compare (DECODER_GLOBALS_LO below).
 * usage: inflate_check ROM.z64 RESOURCES_DIR DUMP [CAPTURE.bin(.gz)] */
#include "runtime/pp_rt.h"
#include "runtime/pp_mem.h"
#include "runtime/test/mipsi.h"
#include "runtime/pp_registry.h"
#include "runtime/pp_shadow.h"
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/dc_iface.h"
#include "boot.h"
#include <zlib.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

const PPPortInfo *const pp_registry[] = { 0 };
const int pp_registry_count = 0;
BootStats boot_stats;
/* the replay engine's hooks the native state module (harness/state_native.c) calls: no recorded case here */
int (*boot_os_si_read_hook)(u8 *block);
const DcPtrRoot dc_ptr_roots[1];
const unsigned dc_nptr_roots = 0;
void dc_assume_word(u32 n64, u32 v) { (void)n64; (void)v; }
void dc_assume_entry_word(u32 n64, u32 v) { (void)n64; (void)v; }
int dc_seed_word(u32 n64, u32 v) { (void)n64; (void)v; return 0; }
int dc_case_exit_word(u32 n64, u32 *val) { (void)n64; (void)val; return 0; }
const u32 *dc_real_callee_words(u32 *n, u32 lo, u32 hi) { (void)lo; (void)hi; *n = 0; return NULL; }
const u32 *dc_si_recorded_read(u32 *n, u32 lo, u32 hi) { (void)lo; (void)hi; *n = 0; return NULL; }
int dc_si_answer(u8 *block) { (void)block; return 0; }
u32 dc_case_running_function(void) { return 0; }   /* no diffcheck case runs here: no function under test */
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

/* the ROM decoder's own state words (input pointer / end 0x800354B0 / B4, output pointer B8, bit buffer BC, bit count C0, Huffman pool base / used /
 * size C4 / C8 / CC: game/runtime/state.h inptr .. inflate_pool_size): the ROM keeps the decoder state there, the native decoder in its Inflater
 * (boot_inflate.c), so the C run leaves them as they were. No code outside the decoder reads them: in the native tree only inflate_rom (boot_spine.c,
 * the cartridge path) writes inptr / inend / outptr before it decodes, and nothing reads any of the eight words. Left out of every compare. */
#define DECODER_GLOBALS_LO 0x000354B0u
#define DECODER_GLOBALS_HI 0x000354D0u

static u8 *g_whole; static u32 g_whole_len;    /* a split stream of 3.: head + tail as one buffer (NULL: not a split stream) */
extern jmp_buf *pp_fault_jmp;   /* runtime/pp_registry.c: pp_fault longjmps here when it is set */

/* the designed streams (3.): a stubbed callee of a line (stub=ADDR[:V0]/NARGS) answers V0 and returns; the refill DMA is counted */
static int g_dma_hits;
static int stub_ret_hook(MipsCpu *c, u32 addr, void *u)
{
    c->r[2] = (u64)(s64)(s32)(u32)(uintptr_t)u;
    if (addr == 0x80008630u) g_dma_hits++;
    return 1;
}

/* ROM vs C on the current mipsi_mem state; returns the C return value, -1 on a mismatch / fault, -2 when the ROM run started the refill DMA
 * (the C decoder still runs; nothing is compared), -3 when both the ROM and the C decoder stop with a fault (C = ROM) */
static long run_pair(u32 src, u32 len, u32 dst, const char *what)
{
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);
    MipsCpu c; mipsi_init(&c);
    c.r[29] = (u64)(s64)(s32)(PP_STACK_TOP_N64 - 0x800);
    c.r[4] = (u64)(s64)(s32)src; c.r[5] = len; c.r[6] = (u64)(s64)(s32)dst;
    pp_prefer_ports = 0;
    g_dma_hits = 0;
    int rom_fault = mipsi_call(&c, 0x8000697Cu, 4000000000ull);
    if (g_dma_hits == 1 && !rom_fault && g_whole) {
        /* a split stream (3.): the ROM read its head at src and, after the one refill, its tail from the window. The native decoder has no
         * refill (a RAM source; the cartridge path hands it the whole stream): it decodes head + tail as one buffer. The observable effect of
         * the refill is the decoded bytes: return value and output compared */
        u32 rv = (u32)c.r[2];
        u8 *out = malloc(0x400000);
        jmp_buf jb;
        pp_fault_jmp = &jb;
        long cv = -1;
        memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
        pp_sp_set_n64(PP_STACK_TOP_N64 - 0x800);
        dc_native_import(mipsi_mem, pp_scratch);
        if (setjmp(jb) == 0) cv = boot_inflate_ram(g_whole, g_whole_len, out, 0x400000);
        pp_fault_jmp = NULL;
        memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
        mipsi_init(&c);
        c.r[29] = (u64)(s64)(s32)(PP_STACK_TOP_N64 - 0x800);
        c.r[4] = (u64)(s64)(s32)src; c.r[5] = len; c.r[6] = (u64)(s64)(s32)dst;
        pp_prefer_ports = 0;
        g_dma_hits = 0;
        (void)mipsi_call(&c, 0x8000697Cu, 4000000000ull);
        int same = cv == (long)rv && !memcmp(out, mipsi_mem + (dst & 0x1FFFFFFFu), rv);
        free(out);
        if (same) return -4;
        printf("FAIL %s: split stream: ROM 0x%X bytes, C 0x%lX bytes%s\n", what, rv, cv, cv == (long)rv ? " (content differs)" : "");
        return -1;
    }
    if (g_dma_hits) {
        memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
        pp_sp_set_n64(PP_STACK_TOP_N64 - 0x800);
        dc_native_import(mipsi_mem, pp_scratch);
        jmp_buf jb;
        pp_fault_jmp = &jb;
        if (setjmp(jb) == 0) (void)bi_inflate_ram(src, len, dst);
        pp_fault_jmp = NULL;
        return -2;
    }
    if (rom_fault) {      /* the ROM decoder faults (a TLB miss: the game thread stops): the C decoder has to stop with the game's fault too */
        memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
        pp_sp_set_n64(PP_STACK_TOP_N64 - 0x800);
        dc_native_import(mipsi_mem, pp_scratch);
        jmp_buf jb;
        pp_fault_jmp = &jb;
        int c_fault = setjmp(jb) != 0;
        if (!c_fault) (void)bi_inflate_ram(src, len, dst);
        pp_fault_jmp = NULL;
        if (c_fault) return -3;
        printf("FAIL %s: ROM fault %s, the C decoder returned\n", what, c.fault_msg);
        return -1;
    }
    u32 rv = (u32)c.r[2];
    memcpy(g_ref, mipsi_mem, PP_MEM_SIZE);
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    pp_prefer_ports = 1;
    pp_sp_set_n64(PP_STACK_TOP_N64 - 0x800);
    dc_native_import(mipsi_mem, pp_scratch);   /* the native state of the call (the default heap the Huffman block is taken from: harness/state_native.c) */
    u32 cv = bi_inflate_ram(src, len, dst);
    long nd = 0; u32 first = 0;
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++)
        if (mipsi_mem[i] != g_ref[i] && !(i >= g_skip_lo && i < g_skip_hi) && !(i >= DECODER_GLOBALS_LO && i < DECODER_GLOBALS_HI)) {
            if (!nd) first = i;
            nd++;
        }
    if (nd || cv != rv) {
        printf("FAIL %s: return ROM 0x%X C 0x%X, %ld bytes differ (first 0x%08X)\n", what, rv, cv, nd, 0x80000000u | first);
        return -1;
    }
    return cv;
}

/* 3.: the inf_ram lines of gen_cases_inflate.py's case file: NAME DUMP [load=ADDR:FILE] [poke=ADDR:SIZE:HEX,..] args=SRC,LEN,DST [stub=..] */
static int designed(const char *spec)
{
    char cases[512], streams[512], dumps[512];
    if (sscanf(spec, "%511[^:]:%511[^:]:%511s", cases, streams, dumps) != 3) { printf("FAIL INFLATE_DESIGNED: CASES:STREAMS:DUMPS\n"); return 1; }
    FILE *f = fopen(cases, "r");
    if (!f) { perror(cases); return 1; }
    char line[2048], loaded[1024] = "";
    u8 *base = malloc(PP_MEM_SIZE);
    int n = 0, bad = 0, undefined = 0, skipped = 0, faults = 0, invalid = 0, split = 0;
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "inf_ram ", 8)) continue;
        char *hash = strchr(line, '#');
        if (hash) *hash = 0;
        char dump[512], path[1024];
        if (sscanf(line + 8, "%511s", dump) != 1) continue;
        const char *dn = strncmp(dump, "${DUMPS}/", 9) == 0 ? dump + 9 : dump;
        snprintf(path, sizeof path, "%s/%s", dumps, dn);
        if (strcmp(path, loaded)) {
            if (load_state(path)) { skipped++; continue; }
            memcpy(base, mipsi_mem, PP_MEM_SIZE);
            snprintf(loaded, sizeof loaded, "%s", path);
        }
        memcpy(mipsi_mem, base, PP_MEM_SIZE);
        u32 args[3] = { 0, 0, 0 };
        char *a = strstr(line, " args=");
        if (!a || sscanf(a + 6, "%x,%x,%x", &args[0], &args[1], &args[2]) != 3) { skipped++; continue; }
        char *ld = strstr(line, " load=");        /* load=ADDR:FILE[;ADDR:FILE..] (a split stream: its tail in the refill window 0x80084A50) */
        int load_bad = 0;
        static u8 whole[0x100000];
        u32 head_len = 0, tail_len = 0;
        g_whole = NULL;
        for (char *q = ld ? ld + 6 : NULL; q; ) {
            u32 at; char file[512];
            if (sscanf(q, "%x:%511[^; \n]", &at, file) != 2) { load_bad = 1; break; }
            snprintf(path, sizeof path, "%s/%s", streams, file);
            FILE *sf = fopen(path, "rb");
            if (!sf) { load_bad = 1; break; }
            size_t got = fread(mipsi_mem + (at & 0x1FFFFFFFu), 1, 0x80000, sf);
            fclose(sf);
            if (at == args[0]) { head_len = (u32)got; memcpy(whole, mipsi_mem + (at & 0x1FFFFFFFu), got); }
            else if (at == 0x80084A50u && head_len) { tail_len = (u32)got; memcpy(whole + head_len, mipsi_mem + (at & 0x1FFFFFFFu), got); }
            q = strpbrk(q, "; \n");
            q = q && *q == ';' ? q + 1 : NULL;
        }
        if (load_bad) { skipped++; continue; }
        if (tail_len) { g_whole = whole; g_whole_len = head_len + tail_len; }
        char *pk = strstr(line, " poke=");
        for (char *q = pk ? pk + 6 : NULL; q; ) {
            u32 pa, sz; char hex[64];
            if (sscanf(q, "%x:%u:%63[0-9A-Fa-f]", &pa, &sz, hex) != 3) break;
            u32 v = (u32)strtoul(hex, NULL, 16);
            for (u32 i = 0; i < sz; i++) mipsi_mem[(pa & 0x1FFFFFFFu) + i] = (u8)(v >> (8 * (sz - 1 - i)));
            q = strpbrk(q, ", \n");
            q = q && *q == ',' ? q + 1 : NULL;
        }
        u32 sa[8]; int ns = 0;
        char *st = strstr(line, " stub=");
        for (char *q = st ? st + 6 : NULL; q && ns < 8; ) {
            u32 sad, v0 = 0;
            if (sscanf(q, "%x", &sad) != 1) break;
            char *e = strpbrk(q, ", \n");
            char *colon = memchr(q, ':', e ? (size_t)(e - q) : strlen(q));
            if (colon) v0 = (u32)strtoul(colon + 1, NULL, 16);
            sa[ns++] = sad | 0x80000000u;
            mipsi_set_hook(sad | 0x80000000u, stub_ret_hook, (void *)(uintptr_t)v0);
            q = e && *e == ',' ? e + 1 : NULL;
        }
        char what[64]; snprintf(what, sizeof what, "designed line %d", n);
        if (getenv("INFLATE_VERBOSE")) { printf("RUN %s: %s\n", what, line + 8); fflush(stdout); }
        /* is the stream valid DEFLATE (zlib, raw)? A stream zlib rejects is one boot_inflate.c's header lists: the ROM's result then depends on
         * memory outside the stream and the output (unused pool slots of an incomplete code, the bytes before the destination, the heap block past
         * the pool), where the native decoder stops at the bad code */
        const char *zerr = NULL;
        {
            z_stream zs; memset(&zs, 0, sizeof zs);
            static u8 sink[0x10000];
            inflateInit2(&zs, -15);
            zs.next_in = g_whole ? g_whole : mipsi_mem + (args[0] & 0x1FFFFFFFu); zs.avail_in = g_whole ? g_whole_len : args[1];
            int zr;
            do { zs.next_out = sink; zs.avail_out = sizeof sink; zr = inflate(&zs, Z_NO_FLUSH); } while (zr == Z_OK && zs.avail_in);
            if (zr == Z_DATA_ERROR) zerr = zs.msg ? zs.msg : "data error";
            inflateEnd(&zs);
        }
        long cv = run_pair(args[0], args[1], args[2], what);
        for (int i = 0; i < ns; i++) mipsi_del_hook(sa[i]);
        n++;
        if (cv == -2) undefined++;
        else if (cv == -3) faults++;
        else if (cv == -4) split++;
        else if (cv < 0 && zerr) { invalid++; printf("   UNDEFINED (an invalid stream, zlib: %s): %s\n", zerr, line + 8); }
        else if (cv < 0) { bad++; printf("   line: %s\n", line + 8); }
    }
    fclose(f);
    free(base);
    printf("%s inflate_check designed: %d whole-decoder lines (inf_ram), %d C = ROM (%d of them: both stop with a fault; %d split streams through the "
           "ROM's refill: output and return), %d mismatch, %d the ROM's undefined result of an invalid stream (listed above), %d the ROM's undefined "
           "refill (more than one refill, or no tail: C run, not compared), %d skipped (no dump / stream)\n",
           bad ? "FAIL" : "PASS", n, n - bad - undefined - invalid, faults, split, bad, invalid, undefined, skipped);
    return bad ? 1 : 0;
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
    if (getenv("INFLATE_DESIGNED")) {
        mipsi_set_hook(0x800CC3C0u, pool_hook, NULL);
        mipsi_set_hook(0x800960D4u, pool_hook, NULL);
        g_skip_lo = 0x007C0000u; g_skip_hi = 0x007C0000u + 0x2EE0u;
        bad += designed(getenv("INFLATE_DESIGNED"));
    }
    return bad ? 1 : 0;
}
