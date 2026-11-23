/*
 * text_font_tables_refresh — rebuilds the text font tables from the current font.
 *
 * The font data comes from the resource slot named by the current font selection. If `force` is set or the data differs from the cached one it
 * is installed (nat_font_install: the glyph records, per-glyph kerning rows when the header's kerning flag is set, and the character-to-glyph
 * map text.char_to_glyph). With `force`, the header's texture count of texture definitions (from the bank text.tex_slot in texture_tabs) are
 * listed in text.page_tex, and the header's line gap and character gap are copied to text.line_gap and text.char_gap. In every case
 * text.tex_fmt is set to 4 (header mode 1) or 3 and text.tex_siz to 0 or 1 accordingly.
 *
 * ROM: 0x800B3D18 (488 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_font.h"

void pp_text_font_tables_refresh(s32 force);

/* The font file is the loader's NlFontMetrics (header and glyph records) made from the bytes of the font block (nat_font.h). The page textures
 * are the elements of the font's texture array (NlTexture pointers). Header members: mode, b4 (line gap), char_gap, b11 (texture count). */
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
