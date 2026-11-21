/*
 * res_slot_fixup — parses and relocates a loaded resource's chunks.
 *
 * Called after res_load (first = 1) and again when a movable resource has moved
 * (first = 0). If the slot's byte +3 is 0 it only sets the loaded byte (+1).
 * Otherwise, when first is set or the slot's byte +5 is non-zero, it builds
 * relocation flags from the player count (0x8014A108 = 1 gives 2, = 2 gives 4)
 * and the byte at 0x80152570 (16 if non-zero, else 8), finds the data
 * (through the slot's handle when byte +5 is set), and parses its chunk table
 * (res_chunks_init, or res_chunks_rebase using the move delta). It then
 * stores the OBHD (objects), TXHD (textures) and PLHD (palettes) tables in the
 * per-slot tables at 0x801161F4, 0x80151AE8 and 0x80138670, plus the PTHD table
 * at 0x801392D0 for ids 101-119, adds the IMAG chunk address to the texture and
 * palette records, and, on the first load, adds the data address to each
 * object's sub-records and relocates their display lists with the function at
 * 0x80096734. Ids 101-119 also get their PTHD records offset. It finishes by
 * setting the loaded byte and calling res_models_mirror_apply.
 *
 * Native: the slot, the three per-slot tables, the count of PTHD records and the flags are the model's members. The chunk table is a local ResTab
 * (res_chunks_init / res_chunks_rebase / lookup_with_output of game/memory take it by pointer); the chunk records themselves (object, texture,
 * palette and path records of the resource) are words of the resource at the addresses the chunk table gives: the relocation is the addition the
 * file format asks for, done on those words (nat_word_get / nat_word_put). The native loader of the end state (nl_res, nat_res_load) builds these
 * records with absolute pointers and does none of this; until the switch the function does what the original did to the words.
 * Under the harness the callees are the recorded calls (NAT_CALL), their effect on the chunk table cells comes from the recording.
 * In the running game (not the harness) the three tables then name the loader's own records: nat_res_typed_attach loads the file again at the block's address and
 * model_tabs[slot].ptr / arr_80151AE8[slot].first / arr_80138670[slot].pal point at them (pointer-only map entries; the words of the block stay the memory view's).
 *
 * ROM: 0x80096CA8 (1204 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_view.h"
#include "native/nat_reschunks.h"
#include "native/nat_res_typed.h"
#include "native/nat_heap.h"
#include "rom_calls.h"

void pp_res_slot_fixup(s32 slot, s32 first);
void pp_res_chunks_init(ResTab *table, u32 header);
void pp_res_chunks_rebase(ResTab *table, u32 base, u32 delta);
s32 pp_lookup_with_output(ResTab *table, s32 key, s32 *out);
void pp_res_models_mirror_apply(s32 index);

#define FRAME_SIZE 32      /* PP_FRAME size of the original */
#define CTX_SLOT 20        /* its chunk table (ResTab, 12 bytes) */
#define SIZE_SLOT 8        /* the size lookup_with_output returned for the texture display lists */
#define CTX_ADDR NAT_FRAME_ADDR(FRAME_SIZE, CTX_SLOT)
#define SIZE_ADDR NAT_FRAME_ADDR(FRAME_SIZE, SIZE_SLOT)

#define KEY_OBHD 1329743940   /* 'OBHD' */
#define KEY_TXHD 1415071812   /* 'TXHD' */
#define KEY_PLHD 1347176516   /* 'PLHD' */
#define KEY_PTHD 1347700804   /* 'PTHD' */
#define KEY_TXLD 1415072836   /* 'TXLD' */
#define KEY_IMAG 1229799751   /* 'IMAG' */

/* The display lists and the texture lists of the block are command buffers in N64 byte order whose home is the memory view (the words of the block), not one host array:
 * the two functions run on a window of the bytes read through the view and write back the words they changed (the thunks of the converted functions). */
PPRet pp_thunk_dl_relocate(const PPArg *a);
PPRet pp_thunk_dl_image_addrs_rebase(const PPArg *a);
static void res_call_dl_relocate(u32 dl, u32 delta, int mirror, u32 flags)
{
    PPArg a[5];
    a[0].k = 'i'; a[0].v.i = dl;
    a[1].k = 'i'; a[1].v.i = delta;
    a[2].k = 'i'; a[2].v.i = 0xFFFFFFFFu;      /* seg -1: keep the segment nibble */
    a[3].k = 'i'; a[3].v.i = (u32)mirror;
    a[4].k = 'i'; a[4].v.i = flags;
    (void)pp_thunk_dl_relocate(a);
}
static void res_call_words3(PPRet (*thunk)(const PPArg *), u32 x, u32 y, u32 z)
{
    PPArg a[3];
    a[0].k = 'i'; a[0].v.i = x;
    a[1].k = 'i'; a[1].v.i = y;
    a[2].k = 'i'; a[2].v.i = z;
    (void)thunk(a);
}

/* the word at N64 address `a` of the resource, and a halfword of it (big-endian) */
static u32 res_word(u32 a) { return nat_word_get(a); }
static s16 res_half(u32 a) { return (s16)(nat_word_get(a & ~3u) >> ((a & 2u) ? 0 : 16)); }
static void res_word_add(u32 a, u32 delta) { nat_word_put(a, nat_word_get(a) + delta); }

/* res_slot_fixup @ 0x80096CA8 */
void pp_res_slot_fixup(s32 slot, s32 first)
{
    ResSlot *r = &NAT_AT(arr_80156D38, slot);
    model_tabs_t *objs = &NAT_AT(model_tabs, slot);
    arr_80151AE8_t *texs = &NAT_AT(arr_80151AE8, slot);
    arr_80138670_t *pals = &NAT_AT(arr_80138670, slot);
    ResTab ctx;
    u32 flags = 0;
    u32 src;
    u32 base = 0;
    u32 objs_addr;
    u32 paths_addr = 0;
    u32 tex_lists;
    s32 tex_size = 0;
    u32 image;
    s32 i;
    s32 j;
    s32 value;
    u32 delta;
    (void)ctx;
    if (r->loaded_3 == 0) {
        r->loaded = 1;
        return;
    }
    if (first != 0 || r->sub != 0) {
        if (num_humans == 1)
            flags = 2;
        else if (num_humans == 2)
            flags = 4;
        if (hhigh != 0)
            flags = flags | 16;
        else
            flags = flags | 8;
        if (r->sub != 0)
            src = res_word(r->p0C);
        else
            src = r->p0C;
        if (!NAT_HARNESS())
            nat_res_typed_forget(src, nat_heap_block_size(src));     /* objects of an earlier resource that stood on this block are gone: the words below are the block's own */
        if (first != 0) {
            NAT_CALL(res_chunks_init(CTX_ADDR, src), pp_res_chunks_init(&ctx, src));
        } else {
            base = res_word(r->p0C) - r->w10;
            NAT_CALL(res_chunks_rebase(CTX_ADDR, (s32)src, (s32)base), pp_res_chunks_rebase(&ctx, src, base));
        }
        r->w10 = res_word(r->p0C);
        NAT_CALL(value = lookup_with_output(CTX_ADDR, KEY_OBHD, nat_map_n64(&objs->count)), value = pp_lookup_with_output(&ctx, KEY_OBHD, &objs->count));
        objs_addr = (u32)value;
        objs->ptr = (NlModel *)nat_map_host(objs_addr);
        NAT_CALL(value = lookup_with_output(CTX_ADDR, KEY_TXHD, nat_map_n64(&texs->count)), value = pp_lookup_with_output(&ctx, KEY_TXHD, &texs->count));
        texs->first = (NlTexture *)nat_map_host((u32)value);
        NAT_CALL(value = lookup_with_output(CTX_ADDR, KEY_PLHD, nat_map_n64(&pals->count)), value = pp_lookup_with_output(&ctx, KEY_PLHD, &pals->count));
        pals->pal = (NlPalette *)nat_map_host((u32)value);
        if (r->type >= 101 && r->type < 120) {
            NAT_CALL(value = lookup_with_output(CTX_ADDR, KEY_PTHD, nat_map_n64(&unk_801392D4)), value = pp_lookup_with_output(&ctx, KEY_PTHD, &unk_801392D4.unk_0));
            paths_addr = (u32)value;
            venue_scene_records = (heap_80097798_1194272 *)nat_map_host(paths_addr);
        }
        NAT_CALL(value = lookup_with_output(CTX_ADDR, KEY_TXLD, SIZE_ADDR), value = pp_lookup_with_output(&ctx, KEY_TXLD, &tex_size));
        tex_lists = (u32)value;
        NAT_CALL(tex_size = (s32)*nat_cell(SIZE_ADDR), (void)0);
        NAT_CALL(value = lookup_with_output(CTX_ADDR, KEY_IMAG, 0), value = pp_lookup_with_output(&ctx, KEY_IMAG, NULL));
        image = (u32)value;
        NAT_CALL(dl_image_addrs_rebase(tex_lists, tex_lists + (u32)tex_size, (s32)image),
                 res_call_words3(pp_thunk_dl_image_addrs_rebase, tex_lists, tex_lists + (u32)tex_size, image));
        for (i = 0; i < texs->count; i++)
            res_word_add(nat_map_n64(texs->first) + (u32)i * 36u + 24u, image);
        for (i = 0; i < pals->count; i++)
            res_word_add(nat_map_n64(pals->pal) + (u32)i * 24u + 20u, image);
        delta = first != 0 ? src : base;
        if (first != 0) {
            for (i = 0; i < objs->count; i++) {
                for (j = 0; j < res_half(objs_addr + (u32)i * 88u + 22u); j++) {
                    u32 sub = objs_addr + (u32)i * 88u + 32u + (u32)j * 16u;
                    res_word_add(sub + 0, delta);
                    res_word_add(sub + 4, delta);
                    NAT_CALL(dl_relocate(res_word(sub + 0), (s32)delta, -1, mirror_b.unk_0_0 != 0, flags),
                             res_call_dl_relocate(res_word(sub + 0), delta, mirror_b.unk_0_0 != 0, flags));
                }
            }
        }
        if (r->type >= 101 && r->type < 120) {
            for (i = 0; i < unk_801392D4.unk_0; i++) {
                res_word_add(paths_addr + (u32)i * 36u + 28u, delta);
                res_word_add(paths_addr + (u32)i * 36u + 24u, delta);
            }
        }
        if (!NAT_HARNESS()) {
            /* the switch: the tables name the loader's records (NlModel, NlTexture, NlPalette), made from the file at the block's address with the flags above;
             * the words of the block stay what the loops above made them */
            const NlObjs *typed = nat_res_typed_attach(slot, (s32)r->type, (s32)NAT_AT(arr_80123564, r->type), src, nat_heap_block_size(src), flags,
                                                       first != 0 ? mirror_b.unk_0_0 != 0 : r->mode != 0, first != 0);
            if (typed != NULL) {
                if (typed->models != NULL)
                    objs->ptr = typed->models;
                if (typed->textures != NULL)
                    texs->first = typed->textures;
                if (typed->palettes != NULL)
                    pals->pal = typed->palettes;
            }
        }
        r->loaded = 1;
        NAT_CALL(res_models_mirror_apply(slot), pp_res_models_mirror_apply(slot));
    }
}

PPRet pp_thunk_res_slot_fixup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_slot_fixup((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_res_slot_fixup = { "res_slot_fixup", 0x80096CA8u, "ii", 'v', 32, pp_thunk_res_slot_fixup, 'g' };
