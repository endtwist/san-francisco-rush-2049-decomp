/*
 * font_char_width — returns the width of one character in the current font.
 *
 * A monospaced font (byte +9 nonzero) returns byte +6 of the font record; space and codes of 256 or more return byte +7; newline returns 0; an
 * unmapped code returns +7; otherwise the width comes from the character's glyph record (12 bytes each).
 *
 * ROM: 0x800BDDFC (180 bytes)
 * Native: the font metrics are the loader's NlFontMetrics reached through text.bank, a pointer of the model (native/nat_font.h); the refresh helper of the original is nat_text_font_tables_refresh without its force branch (every caller passes 0); a glyph index past the 255 records a table can hold is a fault.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_font.h"

s32 pp_font_char_width(u16 id);

/* The width of one character in the current font. The font metrics come from nat_text_font_tables_refresh (native/nat_font.h); a glyph index
 * past the 255 records a table can hold is a fault (the original read past the glyph table). */
s32 pp_font_char_width(u16 id)
{
    NlFontMetrics *bank;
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
    if (index >= 255) {
        pp_fault("font_char_width: glyph index past the 255 glyph records", (u32)index);
    }
    return bank->glyph[index].b8 - bank->glyph[index].b6 + 1;
}

PPRet pp_thunk_font_char_width(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatFontAttach at;

    nat_font_attach(&at);
    r.i = (u32)pp_font_char_width((u16)a[0].v.i);
    nat_font_detach(&at);
    return r;
}
const PPPortInfo pp_info_font_char_width = { "font_char_width", 0x800BDDFCu, "i", 'i', 32, pp_thunk_font_char_width, 'g' };
