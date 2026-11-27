/*
 * heap_block_resize_test.c -- the native heap_block_resize (game/frontend/heap_block_resize.c) against the game's port of it (the file
 * as it was on native/core, built under other names: -Dpp_heap_block_resize=ref_resize ...).
 *
 * The function never runs in the 22 sessions, so it has no recorded cases. Two heaps are built in an RDRAM image with the game's heap
 * functions, carved by random allocations and frees into a chain with free and used blocks of different sizes. A random used block
 * is resized to a random size (shrinks that leave a free neighbour or not, shrinks too small to split, growths into a free neighbour
 * that leave a remainder or use it up whole); the reference runs on the image, the native function on the native state imported from
 * a copy of it. The native state is exported over a copy of the entry image and the 8 MB images must be equal.
 *
 *   heap_block_resize_test [OPS [SEED [RUNS]]]      exit 0 iff every run agrees
 */
#include "../tools/native/harness/nat_ser.h"
#include "native/nat_heap.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

u8 *gc_rdram;
u8 *pp_scratch;
u32 pp_sp;
u8 *pp_p_slow(u32 a, u32 n) { fprintf(stderr, "pp_p_slow 0x%08X +%u\n", a, n); abort(); }
void pp_fault(const char *what, u32 addr) { fprintf(stderr, "FAULT %s 0x%08X\n", what, addr); abort(); }

/* what the functions call: the lock (a message queue) does nothing here; the heap helpers are the game's own */
void pp_heap_poison(u32, u32);
static u32 callee(u32 addr, int n, PPArg *a)
{
    (void)n;
    switch (addr) {
    case 0x80007270u: case 0x800075E0u: return 0;                       /* osRecvMesg / osSendMesg */
    case 0x80095EC0u: pp_heap_poison(a[0].v.i, a[1].v.i); return 0;
    case 0x80002790u: memset(gc_rdram + (a[0].v.i & 0x1FFFFFFFu), (int)a[1].v.i, a[2].v.i); return a[0].v.i;   /* memset */
    default: fprintf(stderr, "unexpected call 0x%08X\n", addr); abort();
    }
}
u32 pp_call_i(u32 addr, const char *sig, const char *label, int n, ...)
{
    (void)sig; (void)label;
    PPArg a[8];
    va_list ap;
    va_start(ap, n);
    for (int i = 0; i < n && i < 8; i++) a[i] = va_arg(ap, PPArg);
    va_end(ap);
    return callee(addr, n, a);
}
void pp_call_v(u32 addr, const char *sig, const char *label, int n, ...)
{
    (void)sig; (void)label;
    PPArg a[8];
    va_list ap;
    va_start(ap, n);
    for (int i = 0; i < n && i < 8; i++) a[i] = va_arg(ap, PPArg);
    va_end(ap);
    callee(addr, n, a);
}

u32 pp_heap_alloc(u32 heap, u32 size);
u32 pp_heap_alloc_top(u32 heap, u32 size);
void pp_heap_free(u32 address, s32 tag);
void pp_heap_init(u32 heap, u16 count, u16 a);
void ref_resize(u32 address, u32 desired);
void pp_heap_block_resize(u32 address, u32 desired);

static u32 rd32(const u8 *img, u32 a) { const u8 *p = img + (a & 0x1FFFFFFFu); return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static void wr32(u8 *img, u32 a, u32 v) { u8 *p = img + (a & 0x1FFFFFFFu); p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }

#define HEAP1 0x80300000u
#define HEAP1_END 0x80340000u
#define HEAP2 0x80380000u
#define HEAP2_END 0x803C0000u

static unsigned rnd(void) { return (unsigned)rand(); }
static int fits(const u8 *img, u32 heap, u32 size)
{
    size = (size + 31) & ~31u;
    for (u32 b = rd32(img, heap + 8); b; b = rd32(img, b + 4))
        if (img[(b & 0x1FFFFFFF) + 20] == 0 && rd32(img, b + 12) >= size) return 1;
    return 0;
}

static unsigned g_cover[6];

static int run(int ops, unsigned seed)
{
    u8 *A = calloc(1, GC_RDRAM_SIZE), *B = malloc(GC_RDRAM_SIZE), *C = malloc(GC_RDRAM_SIZE);
    gc_rdram = A;
    wr32(A, HEAP1 + 16, HEAP1_END);
    pp_heap_init(HEAP1, 16, 16);
    wr32(A, HEAP2 + 16, HEAP2_END);
    pp_heap_init(HEAP2, 0, 0);
    wr32(A, HEAP1 + 4, HEAP2);
    wr32(A, 0x801527C8u, HEAP1);
    srand(seed);
    u32 live[4096]; u32 nlive = 0;
    int bad = 0;
    for (int op = 0; op < ops && !bad; op++) {
        unsigned kind = rnd() % 8;
        u32 size = 1 + rnd() % 3000;
        u32 gh = (rnd() & 1) ? HEAP1 : HEAP2;
        if (kind <= 2) {
            if (!fits(A, gh, size)) continue;
            u32 p = (rnd() & 3) ? pp_heap_alloc(gh, size) : pp_heap_alloc_top(gh, size);
            if (p && nlive < 4096) live[nlive++] = p;
        } else if (kind <= 4) {
            if (!nlive) continue;
            u32 i = rnd() % nlive;
            u32 addr = live[i];
            live[i] = live[--nlive];
            pp_heap_free(addr, 0);
        } else {
            /* a resize of a used block, valid for the game's code: a growth needs the free neighbour behind the block to hold it */
            if (!nlive) continue;
            u32 addr = live[rnd() % nlive];
            u32 blk = addr - 32, bsize = rd32(A, blk + 12), nxt = rd32(A, blk + 4);
            int nfree = nxt && A[(nxt & 0x1FFFFFFF) + 20] == 0;
            u32 want;
            unsigned m = rnd() % 6;
            if (m == 0) want = rnd() % 33;                                   /* tiny */
            else if (m == 1) want = bsize - (rnd() % 3) * 32 + (rnd() % 32); /* nearly the same */
            else if (m == 2) want = rnd() % (bsize + 1);                     /* any shrink */
            else {
                if (!nfree) continue;                                        /* grow: the next block must be free */
                u32 room = bsize + rd32(A, nxt + 12);
                if (m == 3) want = bsize + 1 + rnd() % (room - bsize + 1);   /* any growth that fits */
                else if (m == 4) want = room - (rnd() % 3) * 32;             /* up to the limit: use the neighbour up whole */
                else want = room + (rnd() % 40) - 8;                         /* around the limit */
                if (((want + 31) & ~31u) > room) continue;                   /* beyond the neighbour: not valid for the game */
            }
            u32 ndes = (want + 31) & ~31u;
            if (ndes > bsize && !nfree) continue;
            memcpy(B, A, GC_RDRAM_SIZE);
            nat_import(B);
            ref_resize(addr, want);
            pp_heap_block_resize(addr, want);
            memcpy(C, B, GC_RDRAM_SIZE);
            nat_export(C);
            if (ndes <= bsize) g_cover[!nfree ? (bsize - ndes >= 64 ? 0 : 1) : (bsize - ndes >= 32 ? 2 : 3)]++;
            else g_cover[bsize + rd32(B, nxt + 12) - ndes < 32 ? 4 : 5]++;
            if (memcmp(A, C, GC_RDRAM_SIZE)) {
                u32 k = 0;
                while (A[k] == C[k]) k++;
                printf("seed %u op %d resize(0x%08X, %u) size %u: images differ at 0x%08X (game %02X native %02X)\n", seed, op, addr, want, bsize, 0x80000000u | k, A[k], C[k]);
                bad = 1;
            }
        }
    }
    free(A); free(B); free(C);
    return bad;
}

int main(int argc, char **argv)
{
    int ops = argc > 1 ? atoi(argv[1]) : 2000;
    unsigned seed = argc > 2 ? (unsigned)atoi(argv[2]) : 1;
    int runs = argc > 3 ? atoi(argv[3]) : 1;
    int bad = 0;
    for (int r = 0; r < runs; r++) {
        int b = run(ops, seed + (unsigned)r);
        bad |= b;
        if (b) printf("seed %u: DIFFER\n", seed + (unsigned)r);
    }
    printf("%d runs of %d operations: %s; resizes: shrink-no-free-neighbour %u, shrink-too-small-to-split %u, shrink-into-free-neighbour %u, shrink-free-too-small %u, grow-uses-neighbour-whole %u, grow-leaves-remainder %u\n",
           runs, ops, bad ? "DIFFER" : "all agree", g_cover[0], g_cover[1], g_cover[2], g_cover[3], g_cover[4], g_cover[5]);
    return bad;
}
