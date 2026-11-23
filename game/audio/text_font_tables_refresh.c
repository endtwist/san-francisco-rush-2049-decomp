/*
 * text_font_tables_refresh — rebuilds the text font tables (the name does not
 * match).
 *
 * Despite the name this is font setup. The font data comes from the resource
 * slot named by the current font selection. If `force` is set or the data pointer
 * differs from the cached one the pointer is cached, the table of
 * 12-byte glyph records (16 bytes into the data, count in header byte +12) is
 * recorded, per-glyph pointers are filled in when header byte
 * +10 is nonzero, and the 256 s16 of text.char_to_glyph (indexed by character code,
 * taken from record byte +4) are set to -1 and then to the glyph index. With
 * `force`, the header's texture count (+11) of 36-byte texture definitions
 * (from the bank text.tex_slot in texture_tabs) are listed in text.page_tex, and header bytes +4 and +8 are copied to
 * text.line_gap and text.char_gap. In every case text.tex_fmt is set to 4 (header mode +1 == 1) or 3
 * and text.tex_siz to 0 or 1 accordingly.
 *
 * ROM: 0x800B3D18 (488 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_font.h"

void pp_text_font_tables_refresh(s32 force);

/* text_font_tables_refresh @ 0x800B3D18. The font file is the loader's NlFontMetrics (header and glyph records) made from the bytes of the font block
 * (nat_font.h); the font's address is the word the slot's handle holds. The page textures are the elements of the font's texture array (NlTexture pointers). The glyph records of a font with kerning data get their kerning
 * rows (the rows follow the glyph records, table_count bytes each). Header bytes: +1 mode, +4 line gap, +8 character gap, +10 kerning flag,
 * +11 texture count, +12 glyph count. */
void pp_text_font_tables_refresh(s32 force)
{
    NlFontMetrics *bank = nat_font_install(nat_font_slot_addr(), force);
    s32 i;

    if (force) {
        for (i = 0; i < bank->hdr.b11; i++)
            NAT_AT(text.page_tex, i) = NAT_AT(texture_tabs, text.tex_slot).first + i;
        text.line_gap = (s8)bank->hdr.b4;
        text.char_gap = bank->hdr.char_gap;
    }
    text.tex_fmt = bank->hdr.mode == 1 ? 4 : 3;
    text.tex_siz = bank->hdr.mode == 1 ? 0 : 1;
}
