/*
 * dc_font.h -- the font of the text functions for the harness (dc-pre: dc_font_prepare();).
 *
 * nat_font_bank (game/native/nat_font.c) makes the font's metrics objects from the words of the font block: the header, table_count 12-byte glyph records
 * and, with kerning, the kerning rows. A recorded call holds only the words the original read or wrote, and the original never reads the header's
 * table_count byte, so the model would make an empty table. The count the block had follows from the words that are there: the refresh puts the kerning
 * row of glyph i at  font + 16 + 12 * count + i * count  in the glyph record's image word (a word the call read, or wrote when it installed the font: the
 * exit value counts), so any glyph record of the case gives the count; a font without such a word is counted by the highest glyph record that holds a
 * word. The byte becomes a word of the entry image (dc_assume_word). Fonts made ready: the one text.bank names and the one the font slot names.
 */
#ifndef DC_FONT_H
#define DC_FONT_H
#include "../tools/native/harness/nat_ser.h"
#include "native/nat_font.h"
#include "native/nat_heap.h"
#include "nat_thunk.h"

void dc_assume_word(u32 n64, u32 v);
int dc_case_exit_word(u32 n64, u32 *val);

static inline u32 dc_font_word_(u32 n64, int exit)
{
    u32 v;

    if (exit)
        return dc_case_exit_word(n64, &v) ? v : 0;
    return nat_peek_u32(n64);
}

static inline void dc_font_count_(u32 addr)
{
    u32 hdr12, count = 0, i;
    int pass;

    if (addr == 0)
        return;
    hdr12 = nat_peek_u32(addr + 12);
    if ((hdr12 >> 24) != 0)
        return;
    for (pass = 0; pass < 2 && count == 0; pass++) {
        for (i = 0; i < 255 && count == 0; i++) {
            u32 image = dc_font_word_(addr + 16 + 12 * i, pass);

            if (image > addr + 16 && (image - addr - 16) % (12 + i) == 0 && (image - addr - 16) / (12 + i) <= 255)
                count = (image - addr - 16) / (12 + i);
        }
    }
    if (count == 0) {
        /* the glyph records end with the font's heap block (a font is the payload of a resource block: its header's next word, 28 bytes before the
         * payload, is the next header): a word past it is the next block's header (magic, links, size), no glyph record */
        u32 limit = 255, next = nat_peek_u32(addr - 28);

        if ((next & 3u) == 0 && next > addr + 16 && (next - addr - 16) / 12 < limit)
            limit = (next - addr - 16) / 12;
        for (i = 0; i < limit; i++)
            if (nat_peek_u32(addr + 16 + 12 * i) != 0 || nat_peek_u32(addr + 20 + 12 * i) != 0 || nat_peek_u32(addr + 24 + 12 * i) != 0)
                count = i + 1;
    }
    if (count == 0)
        count = 1;      /* no glyph record was read: the table only has to exist (the model registers the glyph array of a font that has records) */
    dc_assume_word(addr + 12, (hdr12 & 0x00FFFFFFu) | count << 24);
}

/* The data of a font slot is a handle: a HandleSlot of the heap's tables. The global block's pointer word was imported before any record stood there (the
 * case read the slot, not the tables), so it names the arena byte or a token: it becomes the slot record (the heap's view there). */
static inline void dc_font_slot_handle_(unsigned i)
{
    void *p = res_slots[i].data;

    if (p == NULL || p == NAT_PTR_NONE)
        return;
    if (nat_is_token(p) || (nat_heap_is_place(p) && nat_heap_arena_place(p) == (u8 *)p))
        res_slots[i].data = nat_obj_at(NAT_SID_HandleSlot, nat_map_n64(p));
}

static inline void dc_font_prepare(void)
{
    u32 addr;

    if (nat_is_attached())
        return;
    for (unsigned i = 0; i < sizeof res_slots / sizeof res_slots[0]; i++)
        if ((res_slots[i].type >= 38 && res_slots[i].type <= 52) || (s32)i == text.font_slot)
            dc_font_slot_handle_(i);
    if (text.bank != NULL) {
        addr = nat_font_bank_origin(text.bank);
        if (addr == 0)
            addr = nat_map_n64(text.bank);      /* the font text.bank names (a perturbed variant may name any address) */
        dc_font_count_(addr);
    }
    addr = nat_map_n64(nat_font_slot_block());       /* the case's address of the current font slot's block */
    dc_font_count_(addr);
    /* the other fonts a call selects while it runs (the resource slots 38 + font): their metrics are made from the words of the case when the refresh installs them */
    for (unsigned i = 0; i < sizeof res_slots / sizeof res_slots[0]; i++)
        if (res_slots[i].type >= 38 && res_slots[i].type <= 52 && res_slots[i].data != NULL)
            dc_font_count_(nat_map_n64(((HandleSlot *)res_slots[i].data)->payload));
}
#endif
