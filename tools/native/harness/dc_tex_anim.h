/*
 * dc_tex_anim.h -- the track's texture animation tables for the harness (dc-pre of tex_anim_init).
 *
 * The rows of the palette animations and the items of the object animations name their textures and palettes by strings of the track data, and the
 * function looks them up in the banks of the loaded resources. The state import leaves all of that as tokens (no loader made the arrays), so before the
 * call:
 *   - the texture banks and the palette banks are decoded from the words of the case into host arrays that only map pointers (the entries' own words stay
 *     the image's, which the function reads),
 *   - the name pointer of every row and item the function will walk becomes a byte view of the string's address (nat_bytes_view).
 */
#ifndef DC_TEX_ANIM_H
#define DC_TEX_ANIM_H
#include "../tools/native/harness/nat_ser.h"
#include "nat_thunk.h"
#include "dc_tex_banks.h"

#define DC_PALETTE_ENTRY_N64 0x18u

static inline void dc_palette_banks_map(void)
{
    unsigned slot, k;

    for (slot = 0; slot < sizeof palette_tabs / sizeof palette_tabs[0]; slot++) {
        u32 n64, i;
        s32 count = palette_tabs[slot].count;
        NlPalette *host;

        if (palette_tabs[slot].pal == NULL || count <= 0 || count > 8192 || nat_obj_n64(palette_tabs[slot].pal) != 0)
            continue;
        n64 = nat_map_n64(palette_tabs[slot].pal);
        host = (NlPalette *)calloc((size_t)count, sizeof *host);
        for (i = 0; i < (u32)count; i++) {
            u32 e = n64 + i * DC_PALETTE_ENTRY_N64;
            u32 w = nt_rd32(e + 0x14);

            for (k = 0; k < 16; k++)
                host[i].name[k] = (char)nt_rd8(e + k);
            host[i].first = nt_rd8(e + 0x10);
            host[i].last = nt_rd8(e + 0x11);
            host[i].spare = nt_rd16(e + 0x12);
            host[i].colors = w != 0 ? (u8 *)nat_map_host(w) : NULL;
        }
        nat_foreign_add(n64, (u32)count * DC_PALETTE_ENTRY_N64, host, (u32)count * (u32)sizeof *host, DC_PALETTE_ENTRY_N64, (u32)sizeof *host, "map");
        palette_tabs[slot].pal = host;
    }
}

static inline u8 *dc_name_view(u8 *name)
{
    if (name == NULL || name == NAT_PTR_NONE)
        return name;
    return (u8 *)nat_bytes_view(nat_map_n64(name), 48);
}

/* the rows and sequences are records of the global tables the track's entry names (tex_anim_rows, the flipbook sequences): the entry's pointer is the
 * first record, the next ones follow it; a pointer the import left as a token (no global block holds the address) gets the records made there */
static inline void dc_tex_anim_names_view(void)
{
    TexAnimRow *rows;
    TexSequence *seqs;
    u32 k;

    if (track_index < 0 || track_index >= 38)
        return;
    rows = tex_anim_table[track_index].row;
    for (k = 0; rows != NULL && rows != NAT_PTR_NONE && k < 256; k++) {
        TexAnimRow *row = nat_is_token(rows) ? (TexAnimRow *)nat_obj_at(NAT_SID_TexAnimRow, nat_map_n64(rows) + k * 20u) : &rows[k];

        if (row->name == NULL)
            break;
        row->name = dc_name_view(row->name);
    }
    if (no_hud || track_index >= 315)
        return;
    seqs = tex_flipbook_table[track_index].sequence;
    for (k = 0; seqs != NULL && seqs != NAT_PTR_NONE && k < 64; k++) {
        TexSequence *seq = nat_is_token(seqs) ? (TexSequence *)nat_obj_at(NAT_SID_TexSequence, nat_map_n64(seqs) + k * 20u) : &seqs[k];
        s32 i;

        if (seq->count == 0)
            break;
        for (i = 0; i < seq->count && seq->items != NULL; i++) {
            /* the item the function reaches through seq->items (a record of the item roots, tex_flipbook_items_lo / _hi, static_flipbook_frames): a record made
             * at its address by nat_obj_at would be a copy over the root's bytes, whose export after the call ends the items the function wrote */
            TexItem *item = nat_is_token(seq->items) ? (TexItem *)nat_obj_at(NAT_SID_TexItem, nat_map_n64(seq->items) + (u32)i * 12u) : &seq->items[i];

            item->name = dc_name_view(item->name);
        }
    }
}

static inline void dc_tex_anim_prepare(void)
{
    dc_texture_banks_map();
    dc_palette_banks_map();
    dc_tex_anim_names_view();
}
#endif
