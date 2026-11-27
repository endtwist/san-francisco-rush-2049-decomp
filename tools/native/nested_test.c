/*
 * nested_test.c -- nested struct arrays of the model (gen_native.py: a spec member `STRUCT[N:ES]`), on the deflate state `internal_state`
 * (heap_types.spec: 5800 bytes, dyn_ltree / dyn_dtree / bl_tree are arrays of ct_data_s, l_desc / d_desc / bl_desc are tree_desc_s).
 * No game, no recordings:
 *
 *   cc ... game/native/native_layout.c game/native/native_ser.c tools/native/nested_test.c
 *
 *  1. an object made by nat_obj_at from a random image has, in every element of every tree, the big-endian halfwords of the image
 *     (freq / code at +0, dad / len at +2 of the 4-byte node), the heap words, the depth bytes and bl_count;
 *  2. every leaf written natively comes back at its N64 offset after nat_export (and no other byte of the block changes);
 *  3. a pointer to an element (tree_desc_s.dyn_tree = &s->dyn_dtree[7]) exports as the N64 address of the element, and an address of an
 *     element read from the image imports as the pointer to it.
 */
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

u8 *pp_scratch;
void pp_fault(const char *what, u32 addr) { fprintf(stderr, "FAULT %s 0x%08X\n", what, addr); abort(); }

static u16 r16(const u8 *img, u32 a) { const u8 *p = img + (a & 0x1FFFFFFFu); return (u16)(p[0] << 8 | p[1]); }
static u32 r32(const u8 *img, u32 a) { const u8 *p = img + (a & 0x1FFFFFFFu); return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static void w32(u8 *img, u32 a, u32 v) { u8 *p = img + (a & 0x1FFFFFFFu); p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }

static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; if (bad < 20) { printf("FAIL " __VA_ARGS__); printf("\n"); } } } while (0)

int main(void)
{
    u8 *img = malloc(GC_RDRAM_SIZE), *out = malloc(GC_RDRAM_SIZE);
    const u32 S = 0x80300000u;                 /* the state block */
    for (int seed = 1; seed <= 3; seed++) {
        srand((unsigned)seed);
        for (u32 j = 0; j < GC_RDRAM_SIZE; j++) img[j] = (u8)rand();
        /* the pointer words of the state: zero (null) so the import has nothing else to resolve */
        for (u32 o = 0; o < 5800; o += 4) if (o == 0 || o == 4 || o == 8 || o == 32 || o == 40 || o == 44 || o == 5756 || o == 5768 || o == 2812 || o == 2824 || o == 2836 || o == 2820 || o == 2832 || o == 2844) w32(img, S + o, 0);
        nat_import(img);
        internal_state *s = nat_obj_at(NAT_SID_internal_state, S);
        CHECK(s != NULL, "no object");
        if (!s) return 1;
        /* 1 */
        for (int k = 0; k < 573; k++) {
            CHECK(s->dyn_ltree[k].freq == r16(img, S + 120 + 4 * k), "dyn_ltree[%d].freq", k);
            CHECK(s->dyn_ltree[k].dad == r16(img, S + 120 + 4 * k + 2), "dyn_ltree[%d].dad", k);
            CHECK((s32)s->heap[k] == (s32)r32(img, S + 2880 + 4 * k), "heap[%d]", k);
            CHECK(s->depth[k] == img[(S & 0x1FFFFFFFu) + 5180 + k], "depth[%d]", k);
        }
        for (int k = 0; k < 61; k++) CHECK(s->dyn_dtree[k].freq == r16(img, S + 2412 + 4 * k) && s->dyn_dtree[k].dad == r16(img, S + 2412 + 4 * k + 2), "dyn_dtree[%d]", k);
        for (int k = 0; k < 39; k++) CHECK(s->bl_tree[k].freq == r16(img, S + 2656 + 4 * k) && s->bl_tree[k].dad == r16(img, S + 2656 + 4 * k + 2), "bl_tree[%d]", k);
        for (int k = 0; k < 16; k++) CHECK(s->bl_count[k] == r16(img, S + 2848 + 2 * k), "bl_count[%d]", k);
        CHECK(s->l_desc.max_code == (s32)r32(img, S + 2816) && s->d_desc.max_code == (s32)r32(img, S + 2828) && s->bl_desc.max_code == (s32)r32(img, S + 2840), "max_code");
        CHECK(s->bi_valid == (s32)r32(img, S + 5796) && s->bi_buf == r16(img, S + 5792), "bit buffer");
        /* 2: write every leaf natively, export, compare each byte with what the N64 offsets say */
        memcpy(out, img, GC_RDRAM_SIZE);
        for (int k = 0; k < 573; k++) { s->dyn_ltree[k].freq = (u16)(0x1000 + k); s->dyn_ltree[k].dad = (u16)(0x2000 + k); s->heap[k] = 0x30000 + k; s->depth[k] = (u8)(k * 7); }
        for (int k = 0; k < 61; k++) { s->dyn_dtree[k].freq = (u16)(0x4000 + k); s->dyn_dtree[k].dad = (u16)(0x5000 + k); }
        for (int k = 0; k < 39; k++) { s->bl_tree[k].freq = (u16)(0x6000 + k); s->bl_tree[k].dad = (u16)(0x7000 + k); }
        s->l_desc.max_code = 573; s->d_desc.max_code = -3; s->bl_desc.max_code = 38;
        /* 3: pointers to elements */
        s->l_desc.dyn_tree = &s->dyn_ltree[0];
        s->d_desc.dyn_tree = &s->dyn_dtree[7];
        s->bl_desc.dyn_tree = &s->bl_tree[38];
        nat_export(out);
        for (int k = 0; k < 573; k++) {
            CHECK(r16(out, S + 120 + 4 * k) == 0x1000 + k && r16(out, S + 120 + 4 * k + 2) == 0x2000 + k, "export dyn_ltree[%d]", k);
            CHECK(r32(out, S + 2880 + 4 * k) == 0x30000u + (u32)k, "export heap[%d]", k);
            CHECK(out[(S & 0x1FFFFFFFu) + 5180 + k] == (u8)(k * 7), "export depth[%d]", k);
        }
        for (int k = 0; k < 61; k++) CHECK(r16(out, S + 2412 + 4 * k) == 0x4000 + k && r16(out, S + 2412 + 4 * k + 2) == 0x5000 + k, "export dyn_dtree[%d]", k);
        for (int k = 0; k < 39; k++) CHECK(r16(out, S + 2656 + 4 * k) == 0x6000 + k && r16(out, S + 2656 + 4 * k + 2) == 0x7000 + k, "export bl_tree[%d]", k);
        CHECK(r32(out, S + 2816) == 573 && r32(out, S + 2828) == 0xFFFFFFFDu && r32(out, S + 2840) == 38, "export max_code");
        CHECK(r32(out, S + 2812) == S + 120, "dyn_tree of l_desc exports as 0x%08X, want 0x%08X", r32(out, S + 2812), S + 120);
        CHECK(r32(out, S + 2824) == S + 2412 + 7 * 4, "dyn_tree of d_desc exports as 0x%08X, want 0x%08X", r32(out, S + 2824), S + 2412 + 7 * 4);
        CHECK(r32(out, S + 2836) == S + 2656 + 38 * 4, "dyn_tree of bl_desc exports as 0x%08X, want 0x%08X", r32(out, S + 2836), S + 2656 + 38 * 4);
        /* the bytes no member holds (offsets 16..19, 5753..5755, 5800 on) are as they were */
        for (u32 o = 16; o < 20; o++) CHECK(out[(S & 0x1FFFFFFFu) + o] == img[(S & 0x1FFFFFFFu) + o], "byte +%u changed", o);
        for (u32 o = 5753; o < 5756; o++) CHECK(out[(S & 0x1FFFFFFFu) + o] == img[(S & 0x1FFFFFFFu) + o], "byte +%u changed", o);
        /* import the exported image: the pointer words come back as pointers to the elements */
        nat_import(out);
        internal_state *t = nat_obj_at(NAT_SID_internal_state, S);
        CHECK(t->l_desc.dyn_tree == &t->dyn_ltree[0], "l_desc.dyn_tree imports as %p, want %p", (void *)t->l_desc.dyn_tree, (void *)&t->dyn_ltree[0]);
        CHECK(t->d_desc.dyn_tree == &t->dyn_dtree[7], "d_desc.dyn_tree imports as %p, want %p", (void *)t->d_desc.dyn_tree, (void *)&t->dyn_dtree[7]);
        CHECK(t->bl_desc.dyn_tree == &t->bl_tree[38], "bl_desc.dyn_tree imports as %p, want %p", (void *)t->bl_desc.dyn_tree, (void *)&t->bl_tree[38]);
        /* one more full round trip of the object: compose over a poisoned copy gives the image */
        nat_compose(out, img);
        CHECK(!memcmp(img + (S & 0x1FFFFFFFu), out + (S & 0x1FFFFFFFu), 5800), "compose of the block differs");
    }
    printf("%s (%d failures)\n", bad ? "FAIL" : "ok", bad);
    return bad != 0;
}
