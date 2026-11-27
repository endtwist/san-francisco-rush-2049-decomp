/*
 * res_slot_fixup — parses and relocates a loaded resource's chunks.
 *
 * Called after res_load (first = 1) and again when a movable resource has moved (first = 0). If the
 * slot has no object tables it only sets the loaded flag. Otherwise, when first is set or the slot's
 * sub-type is non-zero, it builds relocation flags from the player count (num_humans = 1 gives 2, = 2
 * gives 4) and the hhigh flag (16 if non-zero, else 8), finds the data (through the slot's handle
 * when the sub-type is set), and parses its chunk table (res_chunks_init, or res_chunks_rebase using
 * the move delta). It then stores the OBHD (objects), TXHD (textures) and PLHD (palettes) tables in
 * the per-slot object, texture and palette tables, plus the PTHD table (venue_scene_records) for ids
 * 101-119, adds the IMAG chunk address to the texture and palette records, and, on the first load,
 * adds the data address to each object's sub-records and relocates their display lists
 * (dl_relocate). Ids 101-119 also get their PTHD records offset. It finishes by setting the loaded
 * flag and calling res_models_mirror_apply.
 *
 * The chunk table is a local ResChunks (memory/res_chunks.h: the resource's bytes and the address the
 * original gives them, heap_payload_origin); the chunk records themselves (object, texture, palette
 * and path records of the resource) are big-endian words of the resource's bytes at the chunks the
 * table gives: the relocation is the addition the file format asks for, done on those words, with the
 * original's values. The three tables then name the loader's own records: nat_res_typed_attach loads
 * the file again from the block and model_tabs[slot].ptr / texture_tabs[slot].first /
 * palette_tabs[slot].pal point at them (the words of the block stay what the relocation made them).
 *
 * ROM: 0x80096CA8 (1204 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "memory/res_chunks.h"
#include "native/nat_res_typed.h"
#include "native/nat_heap.h"
#include <stdlib.h>

void pp_res_slot_fixup(s32 slot, s32 first);
void pp_res_models_mirror_apply(s32 index);

#define KEY_OBHD 1329743940   /* 'OBHD' */
#define KEY_TXHD 1415071812   /* 'TXHD' */
#define KEY_PLHD 1347176516   /* 'PLHD' */
#define KEY_PTHD 1347700804   /* 'PTHD' */
#define KEY_TXLD 1415072836   /* 'TXLD' */
#define KEY_IMAG 1229799751   /* 'IMAG' */

/* The display lists and the texture lists of the block are command buffers in N64 byte order in the resource's bytes: dl_relocate runs on them
 * in place; the image commands are rebased on a host-order copy whose changed words go back. */
void dl_relocate(u8 *dl, s32 base, s32 seg, s32 flag, u32 mask);
typedef struct DlCmd { u32 w0, w1; } DlCmd;
void dl_image_addrs_rebase(DlCmd *start, DlCmd *end, s32 base);

/* add the IMAG chunk's address to the image commands of the texture lists [first, end) */
static void res_dl_images_rebase(u8 *first, u8 *end, u32 image)
{
    u32 n = end > first ? ((u32)(end - first) + 7u) / 8u : 0u;
    DlCmd *dl = (DlCmd *)calloc(n + 1, sizeof *dl);
    u32 k;

    for (k = 0; k <= n; k++) {
        dl[k].w0 = res_be32(first + 8u * k);
        dl[k].w1 = res_be32(first + 8u * k + 4u);
    }
    dl_image_addrs_rebase(dl, dl + n, (s32)image);
    for (k = 0; k < n; k++)
        if (dl[k].w1 != res_be32(first + 8u * k + 4u))
            res_be32_put(first + 8u * k + 4u, dl[k].w1);
    free(dl);
}

/* the big-endian halfword at p of the resource, and a word of it plus delta */
static s16 res_half(const u8 *p) { return (s16)((u32)p[0] << 8 | p[1]); }
static void res_word_add(u8 *p, u32 delta) { res_be32_put(p, res_be32(p) + delta); }

/* the data of a slot: the block itself, or the block its handle holds */
static void *slot_block(const ResSlot *r)
{
    return r->sub != 0 ? ((HandleSlot *)r->data)->payload : r->data;
}

/* what the original keeps in the slot's fixup word: the first word of its data, as the place it names (the handle's block; for a block, the
 * chunk table's entries the relocated header word names) */
static void *slot_fixup_word(const ResSlot *r, const ResChunks *ctx)
{
    return r->sub != 0 ? ((HandleSlot *)r->data)->payload : (void *)res_chunks_at(ctx, res_be32((const u8 *)r->data));
}

void pp_res_slot_fixup(s32 slot, s32 first)
{
    ResSlot *r = &NAT_AT(res_slots, slot);
    model_tabs_t *objs = &NAT_AT(model_tabs, slot);
    TextureBank *texs = &NAT_AT(texture_tabs, slot);
    palette_tab_t *pals = &NAT_AT(palette_tabs, slot);
    ResChunks ctx;
    u32 flags = 0;
    u8 *src;
    u32 src_addr;
    u32 base = 0;
    u8 *objs_rec;
    u8 *texs_rec;
    u8 *pals_rec;
    u32 block_bytes;
    u8 *paths_rec = NULL;
    u8 *tex_lists;
    s32 tex_size = 0;
    u32 image;
    s32 i;
    s32 j;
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
        src = (u8 *)slot_block(r);
        src_addr = heap_payload_origin(src);
        block_bytes = nat_heap_block_size(src);
        nat_res_typed_forget(src, block_bytes);     /* objects of an earlier resource that stood on this block are gone: the words below are the block's own */
        if (first != 0) {
            pp_res_chunks_init(&ctx, src, src_addr);
        } else {
            base = heap_payload_origin(slot_block(r)) - heap_payload_origin(r->fixup_data);
            pp_res_chunks_rebase(&ctx, src, src_addr, base);
        }
        r->fixup_data = slot_fixup_word(r, &ctx);
        objs_rec = (u8 *)pp_lookup_with_output(&ctx, KEY_OBHD, &objs->count);
        objs->ptr = (NlModel *)objs_rec;
        texs_rec = (u8 *)pp_lookup_with_output(&ctx, KEY_TXHD, &texs->count);
        texs->first = (NlTexture *)texs_rec;
        pals_rec = (u8 *)pp_lookup_with_output(&ctx, KEY_PLHD, &pals->count);
        pals->pal = (NlPalette *)pals_rec;
        if (r->type >= 101 && r->type < 120) {
            paths_rec = (u8 *)pp_lookup_with_output(&ctx, KEY_PTHD, &venue_scene_count.count);
            venue_scene_records = (VenueSceneBlock *)paths_rec;
        }
        tex_lists = (u8 *)pp_lookup_with_output(&ctx, KEY_TXLD, &tex_size);
        image = res_chunks_word(&ctx, pp_lookup_with_output(&ctx, KEY_IMAG, NULL));
        if (tex_lists != NULL)
            res_dl_images_rebase(tex_lists, tex_lists + tex_size, image);
        for (i = 0; i < texs->count; i++)
            res_word_add(texs_rec + (u32)i * 36u + 24u, image);
        for (i = 0; i < pals->count; i++)
            res_word_add(pals_rec + (u32)i * 24u + 20u, image);
        delta = first != 0 ? src_addr : base;
        if (first != 0) {
            for (i = 0; i < objs->count; i++) {
                for (j = 0; j < res_half(objs_rec + (u32)i * 88u + 22u); j++) {
                    u8 *sub = objs_rec + (u32)i * 88u + 32u + (u32)j * 16u;
                    res_word_add(sub + 0, delta);
                    res_word_add(sub + 4, delta);
                    dl_relocate(res_chunks_at(&ctx, res_be32(sub + 0)), (s32)delta, -1, mirror_b.mirrored != 0, flags);
                }
            }
        }
        if (r->type >= 101 && r->type < 120) {
            for (i = 0; i < venue_scene_count.count; i++) {
                res_word_add(paths_rec + (u32)i * 36u + 28u, delta);
                res_word_add(paths_rec + (u32)i * 36u + 24u, delta);
            }
        }
        {
            /* the switch: the tables name the loader's records (NlModel, NlTexture, NlPalette), made from the file in the block with the flags above;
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
