/*
 * text_wrap_line_count -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the string is the bytes of the words the case touched, up to the terminator. The
 * function does not change the font words of the text state, so they are put back as the import made them once it has returned (the metrics
 * objects font_attach made are no part of the state the case compares).
 */
#include "native/layout.h"
#include "n64_buf.h"
#include "native/font.h"

s16 text_wrap_line_count(s16 width, const u8 *text);

static PPRet dc_thunk_text_wrap_line_count(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    N64Win w;
    u8 *string;
    NlFontMetrics *bank = text.bank;
    NlFontGlyph *glyphs = text.glyphs;

    font_attach();
    string = n64_win_open(&w, a[1].v.i, N64_WIN);
    r.i = (u32)(s32)text_wrap_line_count((s16)a[0].v.i, string);
    n64_win_close(&w);
    text.bank = bank;
    text.glyphs = glyphs;
    return r;
}
const PPPortInfo dc_info_text_wrap_line_count = { "text_wrap_line_count", 0x800BDEBCu, "ii", 'i', 32, dc_thunk_text_wrap_line_count, 'g' };
