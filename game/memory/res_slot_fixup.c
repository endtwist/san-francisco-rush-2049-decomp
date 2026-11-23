/*
 * res_slot_fixup — parses and relocates a loaded resource's chunks.
 *
 * Called after res_load (first = 1) and again when a movable resource has moved
 * (first = 0). If the slot's byte +3 is 0 it only sets the loaded byte (+1).
 * Otherwise, when first is set or the slot's byte +5 is non-zero, it builds
 * relocation flags from the player count (num_humans = 1 gives 2, = 2 gives 4)
 * and the hhigh flag (16 if non-zero, else 8), finds the data
 * (through the slot's handle when byte +5 is set), and parses its chunk table
 * (res_chunks_init, or res_chunks_rebase using the move delta). It then
 * stores the OBHD (objects), TXHD (textures) and PLHD (palettes) tables in the
 * per-slot object, texture and palette tables, plus the PTHD table
 * (venue_scene_records) for ids 101-119, adds the IMAG chunk address to the texture and
 * palette records, and, on the first load, adds the data address to each
 * object's sub-records and relocates their display lists (dl_relocate). Ids 101-119 also get their PTHD records offset. It finishes by
 * setting the loaded byte and calling res_models_mirror_apply.
 *
 * Native: the slot, the three per-slot tables, the count of PTHD records and the flags are the model's members. The chunk table is a local ResTab
 * (res_chunks_init / res_chunks_rebase / lookup_with_output of game/memory take it by pointer); the chunk records themselves (object, texture,
 * palette and path records of the resource) are words of the resource at the addresses the chunk table gives: the relocation is the addition the
 * file format asks for, done on those words (nat_word_get / nat_word_put). The native loader of the end state (nl_res, nat_res_load) builds these
 * records with absolute pointers and does none of this; until the switch the function does what the original did to the words.
 * Under the harness the callees are the recorded calls, their effect on the chunk table cells comes from the recording.
 * In the running game (not the harness) the three tables then name the loader's own records: nat_res_typed_attach loads the file again at the block's address and
 * model_tabs[slot].ptr / texture_tabs[slot].first / palette_tabs[slot].pal point at them (pointer-only map entries; the words of the block stay the memory view's).
 *
 * ROM: 0x80096CA8 (1204 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_view.h"
#include "native/nat_reschunks.h"
#include "native/nat_res_typed.h"
#include "native/nat_heap.h"
#include "rom_calls.h"
#include "render/thunk_words.h"
#include <stdlib.h>

void pp_res_slot_fixup(s32 slot, s32 first);
void pp_res_chunks_init(ResTab *table, void *header_block);
void pp_res_chunks_rebase(ResTab *table, u32 base, u32 delta);
s32 pp_lookup_with_output(ResTab *table, s32 key, s32 *out);
void pp_res_models_mirror_apply(s32 index);

#define KEY_OBHD 1329743940   /* 'OBHD' */
#define KEY_TXHD 1415071812   /* 'TXHD' */
#define KEY_PLHD 1347176516   /* 'PLHD' */
#define KEY_PTHD 1347700804   /* 'PTHD' */
#define KEY_TXLD 1415072836   /* 'TXLD' */
#define KEY_IMAG 1229799751   /* 'IMAG' */

/* The display lists and the texture lists of the block are command buffers in N64 byte order whose home is the memory view (the words of the block), not one host array:
 * the two functions run on a window of the bytes read through the view and write back the words they changed. */
void dl_relocate(u8 *dl, s32 base, s32 seg, s32 flag, u32 mask);
typedef struct DlCmd { u32 w0, w1; } DlCmd;
void dl_image_addrs_rebase(DlCmd *start, DlCmd *end, s32 base);

/* relocate the display list at `dl` by `delta`, keeping the segment nibble of its addresses */
static void res_dl_relocate(u32 dl, u32 delta, int mirror, u32 flags)
{
    ThunkBytes list;

    dl_relocate(thunk_dl_load(&list, dl, 8192, 0, 2), (s32)delta, -1, mirror, flags);
    thunk_bytes_store(&list);
}

/* add the IMAG chunk's address to the image commands of the texture lists [first, end) */
static void res_dl_images_rebase(u32 first, u32 end, u32 image)
{
    u32 n = end > first ? (end - first + 7u) / 8u : 0u;
    DlCmd *dl = (DlCmd *)calloc(n + 1, sizeof *dl);
    u32 k;

    for (k = 0; k <= n; k++) {
        dl[k].w0 = nat_word_get(first + 8u * k);
        dl[k].w1 = nat_word_get(first + 8u * k + 4u);
    }
    dl_image_addrs_rebase(dl, dl + n, (s32)image);
    for (k = 0; k < n; k++)
        if (dl[k].w1 != nat_word_get(first + 8u * k + 4u))
            nat_word_put(first + 8u * k + 4u, dl[k].w1);
    free(dl);
}

/* the word at N64 address `a` of the resource, and a halfword of it (big-endian) */
static u32 res_word(u32 a) { return nat_word_get(a); }
static s16 res_half(u32 a) { return (s16)(nat_word_get(a & ~3u) >> ((a & 2u) ? 0 : 16)); }
static void res_word_add(u32 a, u32 delta) { nat_word_put(a, nat_word_get(a) + delta); }

/* res_slot_fixup @ 0x80096CA8 */
void pp_res_slot_fixup(s32 slot, s32 first)
{
    ResSlot *r = &NAT_AT(res_slots, slot);
    model_tabs_t *objs = &NAT_AT(model_tabs, slot);
    TextureBank *texs = &NAT_AT(texture_tabs, slot);
    palette_tab_t *pals = &NAT_AT(palette_tabs, slot);
    ResTab ctx;
    u32 flags = 0;
    u32 src;
    u32 base = 0;
    u32 objs_addr;
    u32 texs_addr;
    u32 pals_addr;
    u32 block_bytes;
    u32 paths_addr = 0;
    u32 tex_lists;
    s32 tex_size = 0;
    u32 image;
    s32 i;
    s32 j;
    s32 value;
    u32 delta;
    if (r->has_object_tables == 0) {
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
        block_bytes = nat_heap_block_size(nat_map_host(src));
        nat_res_typed_forget(src, block_bytes);     /* objects of an earlier resource that stood on this block are gone: the words below are the block's own */
        if (first != 0) {
            pp_res_chunks_init(&ctx, nat_map_host(src));
        } else {
            base = res_word(r->p0C) - r->w10;
            pp_res_chunks_rebase(&ctx, src, base);
        }
        r->w10 = res_word(r->p0C);
        value = pp_lookup_with_output(&ctx, KEY_OBHD, &objs->count);
        objs_addr = (u32)value;
        objs->ptr = (NlModel *)nat_map_host(objs_addr);
        value = pp_lookup_with_output(&ctx, KEY_TXHD, &texs->count);
        texs_addr = (u32)value;
        texs->first = (NlTexture *)nat_map_host(texs_addr);
        value = pp_lookup_with_output(&ctx, KEY_PLHD, &pals->count);
        pals_addr = (u32)value;
        pals->pal = (NlPalette *)nat_map_host(pals_addr);
        if (r->type >= 101 && r->type < 120) {
            value = pp_lookup_with_output(&ctx, KEY_PTHD, &venue_scene_count.count);
            paths_addr = (u32)value;
            venue_scene_records = (VenueSceneBlock *)nat_map_host(paths_addr);
        }
        value = pp_lookup_with_output(&ctx, KEY_TXLD, &tex_size);
        tex_lists = (u32)value;
        value = pp_lookup_with_output(&ctx, KEY_IMAG, NULL);
        image = (u32)value;
        res_dl_images_rebase(tex_lists, tex_lists + (u32)tex_size, image);
        for (i = 0; i < texs->count; i++)
            res_word_add(texs_addr + (u32)i * 36u + 24u, image);
        for (i = 0; i < pals->count; i++)
            res_word_add(pals_addr + (u32)i * 24u + 20u, image);
        delta = first != 0 ? src : base;
        if (first != 0) {
            for (i = 0; i < objs->count; i++) {
                for (j = 0; j < res_half(objs_addr + (u32)i * 88u + 22u); j++) {
                    u32 sub = objs_addr + (u32)i * 88u + 32u + (u32)j * 16u;
                    res_word_add(sub + 0, delta);
                    res_word_add(sub + 4, delta);
                    res_dl_relocate(res_word(sub + 0), delta, mirror_b.mirrored != 0, flags);
                }
            }
        }
        if (r->type >= 101 && r->type < 120) {
            for (i = 0; i < venue_scene_count.count; i++) {
                res_word_add(paths_addr + (u32)i * 36u + 28u, delta);
                res_word_add(paths_addr + (u32)i * 36u + 24u, delta);
            }
        }
        {
            /* the switch: the tables name the loader's records (NlModel, NlTexture, NlPalette), made from the file at the block's address with the flags above;
             * the words of the block stay what the loops above made them */
            const NlObjs *typed = nat_res_typed_attach(slot, (s32)r->type, (s32)NAT_AT(res_type_load_method, r->type), src, block_bytes, flags,
                                                       first != 0 ? mirror_b.mirrored != 0 : r->mode != 0, first != 0);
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
        pp_res_models_mirror_apply(slot);
    }
}
