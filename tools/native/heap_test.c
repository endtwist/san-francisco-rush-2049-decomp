/*
 * heap_test.c -- the native heap (game/native/nat_heap.c) against the game's own heap functions (game/memory/heap_*.c).
 *
 * Two heaps are built in an RDRAM image with the game's heap_init. The same random sequence of heap_alloc, heap_alloc_top,
 * heap_alloc_at, heap_free and heap_block_size runs on the game's code over the image and on the native heap arenas made from a copy
 * of that image (heap_image.h). Every returned address and size must be equal, and every 50 operations the arenas are written over
 * a copy of the image and the heap headers, every block header of the chain and every other byte of the heaps (poison, stale payload
 * bytes) must equal the image the game's code left.
 *
 *   heap_test [OPS [SEED [RUNS]]]      exit 0 iff every run agrees on every operation
 */
#include "native/nat_heap.h"
#include "heap_image.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

u8 *gc_rdram;
u8 *pp_scratch;
u8 *pp_sp;
u8 *pp_p_slow(u32 a, u32 n) { fprintf(stderr, "pp_p_slow 0x%08X +%u\n", a, n); abort(); }
void pp_fault(const char *what, u32 addr) { fprintf(stderr, "FAULT %s 0x%08X\n", what, addr); abort(); }

/* what the game's heap functions call: the lock (a message queue) does nothing here; the helpers are the game's own */
u32 pp_heap_find(u32);
u32 pp_heap_block_find(u32, u32, s32);
void pp_heap_poison(u32, u32);
static u32 callee(u32 addr, int n, PPArg *a)
{
    (void)n;
    switch (addr) {
    case 0x80007270u: case 0x800075E0u: return 0;                       /* osRecvMesg / osSendMesg */
    case 0x80095F8Cu: return pp_heap_find(a[0].v.i);
    case 0x80095EF4u: return pp_heap_block_find(a[0].v.i, a[1].v.i, (s32)a[2].v.i);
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
u32 pp_heap_alloc_at(u32 addr, u32 size);
void pp_heap_free(u32 address, s32 tag);
u32 pp_heap_block_size(u32 address);
void pp_heap_init(u32 heap, u16 count, u16 a);

static u32 rd32(const u8 *img, u32 a) { const u8 *p = img + (a & 0x1FFFFFFFu); return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static void wr32(u8 *img, u32 a, u32 v) { u8 *p = img + (a & 0x1FFFFFFFu); p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }

#define HEAP1 0x80300000u
#define HEAP1_END 0x80340000u
#define HEAP2 0x80380000u
#define HEAP2_END 0x803C0000u

static unsigned rnd(void) { return (unsigned)rand(); }

/* a free block of the game's heap that holds `size` (an exhausted heap is a fault in the game: the test keeps away from it) */
static int fits(const u8 *img, u32 heap, u32 size)
{
    size = (size + 31) & ~31u;
    for (u32 b = rd32(img, heap + 8); b; b = rd32(img, b + 4))
        if (img[(b & 0x1FFFFFFF) + 20] == 0 && rd32(img, b + 12) >= size) return 1;
    return 0;
}

static int compare_chain(const u8 *a, const u8 *c, const char *when, int op)
{
    for (u32 h = rd32(a, 0x801527C8u); h; h = rd32(a, h + 4)) {
        if (memcmp(a + (h & 0x1FFFFFFF), c + (h & 0x1FFFFFFF), 36)) { printf("op %d (%s): heap header 0x%08X differs\n", op, when, h); return 1; }
        for (u32 b = rd32(a, h + 8); b; b = rd32(a, b + 4)) {
            if (memcmp(a + (b & 0x1FFFFFFF), c + (b & 0x1FFFFFFF), 32)) {
                for (int k = 0; k < 32; k++) if (a[(b & 0x1FFFFFFF) + k] != c[(b & 0x1FFFFFFF) + k]) { printf("  byte +%d: game %02X native %02X\n", k, a[(b & 0x1FFFFFFF) + k], c[(b & 0x1FFFFFFF) + k]); break; }
                printf("op %d (%s): block header 0x%08X differs (game: next %08X prev %08X size %X used %d / native: next %08X prev %08X size %X used %d)\n", op, when, b,
                       rd32(a, b + 4), rd32(a, b + 8), rd32(a, b + 12), a[(b & 0x1FFFFFFF) + 20], rd32(c, b + 4), rd32(c, b + 8), rd32(c, b + 12), c[(b & 0x1FFFFFFF) + 20]);
                return 1;
            }
        }
        {   /* every byte of the heap, payloads included: the poison of freed blocks and the stale bytes the native arena keeps as the game's memory does */
            u32 end = rd32(a, h + 16);
            for (u32 x = h; x < end; x++)
                if (a[x & 0x1FFFFFFF] != c[x & 0x1FFFFFFF]) { printf("op %d (%s): heap byte 0x%08X differs (game %02X native %02X)\n", op, when, x, a[x & 0x1FFFFFFF], c[x & 0x1FFFFFFF]); return 1; }
        }
    }
    return 0;
}

static int run(int ops, unsigned seed)
{
    u8 *A = calloc(1, GC_RDRAM_SIZE), *B = calloc(1, GC_RDRAM_SIZE), *C = malloc(GC_RDRAM_SIZE);
    gc_rdram = A;
    wr32(A, HEAP1 + 16, HEAP1_END);
    pp_heap_init(HEAP1, 16, 16);
    wr32(A, HEAP2 + 16, HEAP2_END);
    pp_heap_init(HEAP2, 0, 0);
    wr32(A, HEAP1 + 4, HEAP2);
    wr32(A, 0x801527C8u, HEAP1);
    memcpy(B, A, GC_RDRAM_SIZE);
    Heap *h1 = heap_image_import(B, HEAP1), *h2 = heap_image_import(B, HEAP2);
    h1->next = h2;
    heap.default_heap = h1;
    srand(seed);
    u32 live[4096]; u32 nlive = 0;
    int bad = 0;
    for (int op = 0; op < ops && !bad; op++) {
        unsigned kind = rnd() % 8;
        u32 size = 1 + rnd() % 3000;
        if (rnd() % 16 == 0) size = 1 + rnd() % 30000;
        u32 gh = (rnd() & 1) ? HEAP1 : HEAP2;
        u32 ga = 0, na = 0;
        const char *what = "alloc";
        if (kind <= 3 && !fits(A, gh, size)) continue;
        if (kind <= 2) {
            what = "alloc";
            ga = pp_heap_alloc(gh, size);
            na = nat_heap_alloc(gh == HEAP1 ? h1 : h2, size);
        } else if (kind == 3) {
            what = "alloc_top";
            ga = pp_heap_alloc_top(gh, size);
            na = nat_heap_alloc_top(gh == HEAP1 ? h1 : h2, size);
        } else if (kind == 4) {
            what = "alloc_at";
            /* an address inside a free block of the game's heap that holds the whole request */
            u32 cands[256]; u32 nc = 0;
            for (u32 b = rd32(A, gh + 8); b && nc < 256; b = rd32(A, b + 4))
                if (A[(b & 0x1FFFFFFF) + 20] == 0 && rd32(A, b + 12) >= ((size + 31) & ~31u)) cands[nc++] = b;
            if (!nc) continue;
            u32 b = cands[rnd() % nc];
            u32 sz = (size + 31) & ~31u;
            u32 room = rd32(A, b + 12) - sz;
            u32 off = (room / 32 ? rnd() % (room / 32 + 1) : 0) * 32;
            if (rnd() & 1) off = 0;
            ga = pp_heap_alloc_at(b + 32 + off, size);
            na = heap_payload_origin(nat_heap_alloc_at(heap_image_place(b + 32 + off), size));
        } else if (kind == 5 || kind == 6) {
            what = "free";
            if (!nlive) continue;
            u32 i = rnd() % nlive;
            u32 addr = live[i];
            live[i] = live[--nlive];
            pp_heap_free(addr, 0);
            nat_heap_free(heap_image_place(addr), 0);
            ga = na = addr;
        } else {
            what = "block_size";
            if (!nlive) continue;
            u32 addr = live[rnd() % nlive];
            ga = pp_heap_block_size(addr);
            na = nat_heap_block_size(heap_image_place(addr));
        }
        if (ga != na) { printf("run seed %u op %d %s(%u): game 0x%08X native 0x%08X\n", seed, op, what, size, ga, na); bad = 1; break; }
        if ((kind <= 4) && nlive < 4096) live[nlive++] = ga;
        if (op % 50 == 49) {
            memcpy(C, A, GC_RDRAM_SIZE);
            heap_image_export(C);
            bad |= compare_chain(A, C, what, op);
        }
    }
    if (!bad) {
        memcpy(C, A, GC_RDRAM_SIZE);
        heap_image_export(C);
        bad |= compare_chain(A, C, "end", ops);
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
        printf("seed %u: %d operations %s\n", seed + (unsigned)r, ops, b ? "DIFFER" : "agree");
        bad |= b;
    }
    return bad;
}
