/*
 * tree_test.c -- the converted tree_walk of tools/native/proof on a synthetic tree, with no game and no recordings:
 * a heap node object graph made by nat_obj_at from an image, walked natively, exported again.
 *
 *   cc ... game/native/native_layout.c game/native/native_ser.c tools/native/proof/tree_walk.c tools/native/tree_test.c
 */
#include "native/types.h"
#include "native/nat.h"
#include <stdio.h>
#include <stdlib.h>
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

u8 *gc_rdram;
u8 *pp_scratch;
u32 pp_sp;
u8 *pp_p_slow(u32 a, u32 n) { fprintf(stderr, "pp_p_slow 0x%08X +%u\n", a, n); abort(); }
void pp_fault(const char *what, u32 addr) { fprintf(stderr, "FAULT %s 0x%08X\n", what, addr); abort(); }
static int g_calls; static u32 g_seen[16];
void pp_call_v(u32 addr, const char *sig, const char *label, int n, ...)
{
    (void)addr; (void)sig; (void)label; (void)n;
    __builtin_va_list ap;
    __builtin_va_start(ap, n);
    PPArg a0 = __builtin_va_arg(ap, PPArg), a1 = __builtin_va_arg(ap, PPArg);
    __builtin_va_end(ap);
    if (g_calls < 16) g_seen[g_calls] = a0.v.i;
    printf("  callback(node 0x%08X, index %d)\n", a0.v.i, (int)a1.v.i);
    g_calls++;
}
PPRet pp_thunk_tree_walk(const PPArg *a);

static void wr32(u8 *img, u32 a, u32 v) { u8 *p = img + (a & 0x1FFFFFFFu); p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }

int main(void)
{
    u8 *img = calloc(1, GC_RDRAM_SIZE), *scratch = calloc(1, 0x40000);
    gc_rdram = img;
    /* the tree:   A(child B, next C);  B(next D);  C;  D     (child first, then the node, then next) */
    u32 A = 0x80300000u, B = 0x80300400u, C = 0x80300800u, D = 0x80300C00u;   /* 960-byte heap blocks */
    wr32(img, A, B); wr32(img, A + 4, C);
    wr32(img, B + 4, D);
    nat_import(img);
    nat_scratch_import(scratch);
    PPArg args[4] = { { 'i', { .i = 0 } }, { 'i', { .i = A } }, { 'i', { .i = 0x80800100u } }, { 'i', { .i = 0x80001234u } } };
    pp_thunk_tree_walk(args);
    printf("%d callbacks\n", g_calls);
    u32 want[4] = { B, D, A, C };   /* walk(A): walk(B) { walk(0); cb B; walk(D) { cb D } } ; cb A; walk(C) { cb C } */
    int bad = g_calls != 4;
    for (int i = 0; i < 4 && i < g_calls; i++) if (g_seen[i] != want[i]) { printf("callback %d: node 0x%08X, want 0x%08X\n", i, g_seen[i], want[i]); bad = 1; }
    u8 *out = malloc(GC_RDRAM_SIZE);
    memcpy(out, img, GC_RDRAM_SIZE);
    nat_export(out);
    nat_scratch_export(scratch);
    if (memcmp(out, img, GC_RDRAM_SIZE)) { printf("export differs from the image\n"); bad = 1; }
    u32 count = (u32)scratch[0x100] << 24 | (u32)scratch[0x101] << 16 | (u32)scratch[0x102] << 8 | scratch[0x103];
    if (count != 4) { printf("counter cell %u, want 4\n", count); bad = 1; }
    printf("%s\n", bad ? "FAIL" : "ok");
    return bad;
}
