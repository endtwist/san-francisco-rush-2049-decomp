/*
 * dc_font.h -- the font of the text functions for the harness (dc-pre: dc_font_prepare();).
 *
 * nat_font_bank (game/native/nat_font.c) makes the font's metrics objects from the words of the font block: the header, table_count 12-byte glyph records
 * and, with kerning, the kerning rows. A recorded call holds only the words the original read, and the original never reads the header's table_count
 * byte, so the model would make an empty table. The count the block had follows from the words that are there: the refresh puts the kerning row of glyph
 * i at  font + 16 + 12 * count + i * count  in the glyph record's image word, so any glyph record the call read gives the count; a font without a
 * kerning word read is counted by the highest glyph record that holds a word. The byte becomes a word of the entry image (dc_assume_word).
 */
#ifndef DC_FONT_H
#define DC_FONT_H
#include "native/nat_font.h"
#include "native/nat_thunk.h"

void dc_assume_word(u32 n64, u32 v);

static inline void dc_font_prepare(void)
{
    u32 addr, hdr12, count = 0, i;

    if (nat_is_attached())
        return;
    if (text.bank == NULL)
        return;
    addr = nat_font_bank_n64(text.bank);
    if (addr == 0)
        addr = nat_map_n64(text.bank);      /* the font text.bank names (a perturbed variant may name any address) */
    if (addr == 0)
        return;
    hdr12 = nat_peek_u32(addr + 12);
    if ((hdr12 >> 24) != 0)
        return;
    for (i = 0; i < 255 && count == 0; i++) {
        u32 image = nat_peek_u32(addr + 16 + 12 * i);

        if (image > addr + 16 && (image - addr - 16) % (12 + i) == 0 && (image - addr - 16) / (12 + i) <= 255)
            count = (image - addr - 16) / (12 + i);
    }
    if (count == 0) {
        for (i = 0; i < 255; i++)
            if (nat_peek_u32(addr + 16 + 12 * i) != 0 || nat_peek_u32(addr + 20 + 12 * i) != 0 || nat_peek_u32(addr + 24 + 12 * i) != 0)
                count = i + 1;
    }
    if (count == 0)
        count = 1;      /* no glyph record was read: the table only has to exist (the model registers the glyph array of a font that has records) */
    {
        dc_assume_word(addr + 12, (hdr12 & 0x00FFFFFFu) | count << 24);
    }
}
#endif
