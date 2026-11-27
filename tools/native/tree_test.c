/*
 * tree_test.c -- the converted tree_walk of tools/native/proof on a synthetic tree, with no game and no recordings:
 * a heap node object graph made by nat_obj_at from an image, walked natively (the counter a local, the callback a function), exported again.
 *
 *   cc ... game/native/native_layout.c game/native/native_ser.c tools/native/proof/tree_walk.c tools/native/tree_test.c
 */
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

u8 *gc_rdram;
u8 *pp_scratch;
u8 *pp_sp;
u8 *pp_p_slow(u32 a, u32 n) { fprintf(stderr, "pp_p_slow 0x%08X +%u\n", a, n); abort(); }
void pp_fault(const char *what, u32 addr) { fprintf(stderr, "FAULT %s 0x%08X\n", what, addr); abort(); }
static int g_calls; static u32 g_seen[16];
static void callback(SndPriorityNode *node, s32 index)
{
    if (g_calls < 16) g_seen[g_calls] = nat_map_n64(node);
    printf("  callback(node 0x%08X, index %d)\n", nat_map_n64(node), (int)index);
    g_calls++;
}
void tree_walk(s32 arg0, SndPriorityNode *n, s32 *count, void (*fn)(SndPriorityNode *node, s32 index));

static void wr32(u8 *img, u32 a, u32 v) { u8 *p = img + (a & 0x1FFFFFFFu); p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }

int main(void)
{
    u8 *img = calloc(1, NAT_RDRAM_BYTES);
    s32 count = 0;
    gc_rdram = img;
    /* the tree:   A(child B, next C);  B(next D);  C;  D     (child first, then the node, then next) */
    u32 A = 0x80300000u, B = 0x80300400u, C = 0x80300800u, D = 0x80300C00u;   /* 960-byte heap blocks */
    wr32(img, A, B); wr32(img, A + 4, C);
    wr32(img, B + 4, D);
    nat_import(img);
    tree_walk(0, (SndPriorityNode *)nat_obj_at(NAT_SID_SndPriorityNode, A), &count, callback);
    printf("%d callbacks\n", g_calls);
    u32 want[4] = { B, D, A, C };   /* walk(A): walk(B) { walk(0); cb B; walk(D) { cb D } } ; cb A; walk(C) { cb C } */
    int bad = g_calls != 4;
    for (int i = 0; i < 4 && i < g_calls; i++) if (g_seen[i] != want[i]) { printf("callback %d: node 0x%08X, want 0x%08X\n", i, g_seen[i], want[i]); bad = 1; }
    u8 *out = malloc(NAT_RDRAM_BYTES);
    memcpy(out, img, NAT_RDRAM_BYTES);
    nat_export(out);
    if (memcmp(out, img, NAT_RDRAM_BYTES)) { printf("export differs from the image\n"); bad = 1; }
    if (count != 4) { printf("counter %d, want 4\n", (int)count); bad = 1; }
    printf("%s\n", bad ? "FAIL" : "ok");
    return bad;
}
