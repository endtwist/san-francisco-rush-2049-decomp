/*
 * libc_rom_check.c -- the boot segment's byte routines of the native tree (game/native/nat_libc.c nat_bcopy / nat_bcmp, game/native/nat_host.h
 * nat_bzero) against the ROM's own code run in the MIPS interpreter (game/runtime/test/mipsi.c) on a real RDRAM image: bcopy 0x8000D2B0,
 * bcmp 0x8000F8D0, bzero 0x80008590. No game state is involved: each routine sees only its buffers. For every case both sides start from the
 * same 8 MB; the ROM routine runs in mipsi, the native one on the same bytes (host pointers into the image), and the return value and all 8 MB
 * are compared.
 *
 * Cases (seeded random, fixed seed): lengths 0..64 and some up to 4 KB; every source / destination alignment 0..7; bcopy with disjoint buffers
 * and with every overlap distance -9..9 in both directions (the ROM copies forward when dst < src or dst >= src + n, else backward);
 * bcmp with equal buffers, one differing byte at every position of short buffers, and a differing byte at the first and the last position;
 * bzero over the same lengths and alignments. Negative lengths are left out: the ROM's loops then run through the address space (a crash),
 * nat_bcopy faults and nat_bcmp / nat_bzero do nothing; nothing in the game passes one.
 *
 *   libc_rom_check IMAGE.gz     a big-endian 8 MB image holding the boot segment (dumps/fA/caps/fA_ghost2_f8000697C_0.bin.gz); exit 0 iff every case agrees
 *   build: cc -O2 -std=gnu11 -w -I game -I game/runtime -I game/core tools/native/libc_rom_check.c game/native/nat_libc.c game/runtime/test/mipsi.c -lz
 * Result on native/merge-6 53b3aac52: 11859 cases (bcopy 4075, bcmp 5584, bzero 2200), 0 differ.
 */
#include "runtime/test/mipsi.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

typedef uint8_t u8;
typedef uint32_t u32;
typedef int32_t s32;
void *nat_bcopy(const void *src, void *dst, s32 n);
s32 nat_bcmp(const void *a, const void *b, s32 n);
/* the runtime's fault (game/runtime/pp_registry.c), which mipsi.c and nat_libc.c name: no case here faults on either side */
#include <setjmp.h>
jmp_buf *pp_fault_jmp;
char pp_fault_msg[200];
void pp_fault(const char *what, u32 addr) { fprintf(stderr, "fault: %s (0x%08X)\n", what, addr); exit(3); }
static void nat_bzero_c(void *p, size_t n) { if (n) memset(p, 0, n); }    /* nat_host.h nat_bzero (static inline there) */

#define ROM_BCOPY 0x8000D2B0u
#define ROM_BCMP  0x8000F8D0u
#define ROM_BZERO 0x80008590u
#define AREA      0x80600000u          /* the buffers: a free stretch of the image (input at 0x80600000 in inflate_check) */

static u8 *g_base, *g_ref;
static long g_cases, g_bad;
static unsigned long long g_rng = 0x9E3779B97F4A7C15ull;
static u32 rnd(void) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 7; g_rng ^= g_rng << 17; return (u32)(g_rng >> 16); }
static u8 *host(u32 a) { return mipsi_mem + (a & 0x1FFFFFFFu); }

static int load(const char *path)
{
    gzFile z = gzopen(path, "rb");
    if (!z) return -1;
    int got = gzread(z, mipsi_mem, MIPSI_RAM_SIZE);
    gzclose(z);
    return got == (int)MIPSI_RAM_SIZE ? 0 : -1;
}

/* fill the area with random bytes, then: ROM run, snapshot, restore, native run, compare */
static void one(const char *what, u32 fn, u32 a0, u32 a1, u32 a2)
{
    for (u32 i = 0; i < 0x3000; i++) host(AREA)[i] = (u8)rnd();
    memcpy(g_base, mipsi_mem, MIPSI_MEM_SIZE);
    MipsCpu c; mipsi_init(&c);
    c.r[29] = (uint64_t)(int64_t)(int32_t)(MIPSI_STACK_TOP - 0x800);
    c.r[4] = (uint64_t)(int64_t)(int32_t)a0; c.r[5] = (uint64_t)(int64_t)(int32_t)a1; c.r[6] = (uint64_t)(int64_t)(int32_t)a2;
    if (mipsi_call(&c, fn, 100000000ull)) { printf("FAIL %s: ROM fault %s\n", what, c.fault_msg); g_bad++; g_cases++; return; }
    u32 rv = (u32)c.r[2];
    memcpy(g_ref, mipsi_mem, MIPSI_MEM_SIZE);
    memcpy(mipsi_mem, g_base, MIPSI_MEM_SIZE);
    u32 cv = 0;
    int cmp_ret = 1;
    if (fn == ROM_BCOPY) { nat_bcopy(host(a0), host(a1), (s32)a2); cmp_ret = 0; }       /* the ROM's v0 is not part of bcopy's interface (void) */
    else if (fn == ROM_BCMP) cv = (u32)nat_bcmp(host(a0), host(a1), (s32)a2);
    else { nat_bzero_c(host(a0), a1); cmp_ret = 0; }
    long nd = 0; u32 first = 0;
    for (u32 i = 0; i < MIPSI_RAM_SIZE; i++)
        if (mipsi_mem[i] != g_ref[i]) { if (!nd) first = i; nd++; }
    g_cases++;
    if (nd || (cmp_ret && cv != rv)) {
        g_bad++;
        if (g_bad < 20) printf("FAIL %s: return ROM %u native %u, %ld bytes differ (first 0x%08X)\n", what, rv, cv, nd, 0x80000000u | first);
    }
}

/* bcmp with a planted difference: both buffers made equal first (in the area), then byte k of the second changed */
static void bcmp_case(u32 a, u32 b, u32 n, long k)
{
    for (u32 i = 0; i < 0x3000; i++) host(AREA)[i] = (u8)rnd();
    for (u32 i = 0; i < n; i++) host(b)[i] = host(a)[i];
    if (k >= 0) host(b)[k] ^= (u8)(1u + (rnd() % 255u));
    memcpy(g_base, mipsi_mem, MIPSI_MEM_SIZE);
    MipsCpu c; mipsi_init(&c);
    c.r[29] = (uint64_t)(int64_t)(int32_t)(MIPSI_STACK_TOP - 0x800);
    c.r[4] = (uint64_t)(int64_t)(int32_t)a; c.r[5] = (uint64_t)(int64_t)(int32_t)b; c.r[6] = n;
    g_cases++;
    if (mipsi_call(&c, ROM_BCMP, 100000000ull)) { printf("FAIL bcmp n=%u k=%ld: ROM fault %s\n", n, k, c.fault_msg); g_bad++; return; }
    u32 rv = (u32)c.r[2];
    memcpy(mipsi_mem, g_base, MIPSI_MEM_SIZE);
    u32 cv = (u32)nat_bcmp(host(a), host(b), (s32)n);
    if (cv != rv) { g_bad++; if (g_bad < 20) printf("FAIL bcmp n=%u k=%ld: ROM %u native %u\n", n, k, rv, cv); }
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: libc_rom_check DUMP.bin(.gz)\n"); return 2; }
    mipsi_mem = calloc(1, MIPSI_MEM_SIZE);
    g_base = malloc(MIPSI_MEM_SIZE); g_ref = malloc(MIPSI_MEM_SIZE);
    if (load(argv[1])) { fprintf(stderr, "dump %s\n", argv[1]); return 2; }
    char what[96];
    u32 lens[] = { 0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 100, 255, 256, 257, 1000, 4095, 4096 };
    long nb = 0, nm = 0, nz = 0;
    for (unsigned li = 0; li < sizeof lens / sizeof *lens; li++) {
        u32 n = lens[li];
        for (u32 sa = 0; sa < 8; sa++)
            for (u32 da = 0; da < 8; da++) {
                u32 s = AREA + 0x100 + sa, d = AREA + 0x1100 + da;        /* disjoint */
                snprintf(what, sizeof what, "bcopy n=%u src+%u dst+%u", n, sa, da);
                one(what, ROM_BCOPY, s, d, n); nb++;
            }
        for (int dist = -9; dist <= 9; dist++) {          /* overlapping: dst = src + dist */
            u32 s = AREA + 0x1000, d = (u32)((s32)s + dist);
            snprintf(what, sizeof what, "bcopy n=%u overlap %d", n, dist);
            one(what, ROM_BCOPY, s, d, n); nb++;
        }
        for (u32 al = 0; al < 8; al++) {
            snprintf(what, sizeof what, "bzero n=%u +%u", n, al);
            one(what, ROM_BZERO, AREA + 0x200 + al, n, 0); nz++;
            u32 a = AREA + 0x100 + al, b = AREA + 0x1100 + (7 - al);
            bcmp_case(a, b, n, -1); nm++;
            if (n) { bcmp_case(a, b, n, 0); bcmp_case(a, b, n, (long)n - 1); nm += 2; }
            if (n && n <= 65) for (u32 k = 0; k < n; k++) { bcmp_case(a, b, n, (long)k); nm++; }
        }
    }
    for (int i = 0; i < 2000; i++) {                       /* random mixes */
        u32 n = rnd() % 600, s = AREA + 0x100 + rnd() % 0x1000, d = AREA + 0x100 + rnd() % 0x1000;
        snprintf(what, sizeof what, "bcopy random n=%u %08X -> %08X", n, s, d);
        one(what, ROM_BCOPY, s, d, n); nb++;
        snprintf(what, sizeof what, "bcmp random n=%u", n);
        one(what, ROM_BCMP, s, d, n); nm++;
        snprintf(what, sizeof what, "bzero random n=%u at %08X", n, s);
        one(what, ROM_BZERO, s, n, 0); nz++;
    }
    printf("%s libc_rom_check: %ld cases (bcopy %ld, bcmp %ld, bzero %ld): native = ROM (return value and all 8 MB), %ld differ\n",
           g_bad ? "FAIL" : "PASS", g_cases, nb, nm, nz, g_bad);
    return g_bad ? 1 : 0;
}
