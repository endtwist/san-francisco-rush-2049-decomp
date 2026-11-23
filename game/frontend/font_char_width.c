/*
 * font_char_width — returns the width of one character in the current font.
 *
 * A monospaced font returns its fixed width; space and codes of 256 or more return the space width; newline returns 0; an unmapped code returns the space width;
 * otherwise the width is the right edge minus the left edge of the character's glyph record plus 1.
 *
 * ROM: 0x800BDDFC (180 bytes)
 * Native: the font metrics are the loader's NlFontMetrics reached through text.bank (native/nat_font.h); the refresh of the original is
 * nat_text_font_tables_refresh without its force branch (every caller passes 0); the glyph record is read through text.glyphs as the original does. A glyph index
 * past the 256 records of a decoded font is the only fault.
 */
#include "native/nat_font.h"

/* The width of one character in the current font. The font metrics come from nat_text_font_tables_refresh (native/nat_font.h); the glyph
 * record is text.glyphs[index] (the table the refresh installs, 12 bytes a record). A font decodes to 256 records, the most its count byte can
 * name, and every index the table maps is below its count, so only a stale index past the 256 records is a fault. */
s32 pp_font_char_width(u16 id)
{
    NlFontMetrics *bank;
    const NlFontGlyph *glyph;
    s16 index;

    nat_text_font_tables_refresh();
    bank = text.bank;
    if (bank->hdr.monospace != 0) {
        return bank->hdr.fixed_width;
    }
    if (id == 32 || id >= 256) {
        return bank->hdr.space_width;
    }
    if (id == 10) {
        return 0;
    }
    index = text.char_to_glyph[id];
    if (index < 0) {
        return bank->hdr.space_width;
    }
    if (index >= 256) {
        pp_fault("font_char_width: glyph index past the 256 glyph records", (u32)index);
    }
    glyph = &text.glyphs[index];
    return glyph->b8 - glyph->b6 + 1;
}
