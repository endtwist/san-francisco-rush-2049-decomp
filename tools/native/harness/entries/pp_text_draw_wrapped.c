/*
 * pp_text_draw_wrapped -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The string is the address of text the original read from memory, and the drawing callee keeps the pointer in the text state: a host copy of the string
 * would be no native object when the state is exported. The entry passes a byte view of the string's address (nat_bytes_view: the bytes as the game reads
 * them, mapped back to the address on export); the function writes the byte before a 16-bit line and puts it back, so the view's bytes are left as they were.
 */
#include "../tools/native/harness/nat_thunk.h"
#include "dc_font.h"
#include "dc_tex_banks.h"

void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);

static PPRet dc_thunk_pp_text_draw_wrapped(const PPArg *a)
{
    PPRet r;
    u32 str = a[6].v.i;

    memset(&r, 0, sizeof r);
    dc_begin();
    dc_font_prepare();
    nat_font_attach();
    dc_text_pages_view();       /* the drawing callee reaches the glyph page textures */
    pp_text_draw_wrapped((s16)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (s16)a[3].v.i, (s16)a[4].v.i, (s16)a[5].v.i,
                         str == 0 ? NULL : (u8 *)nat_bytes_view(str & ~3u, (str & 3u) + dc_case_extent(str, 0x1000u) + 8u) + (str & 3u));
    dc_end();
    return r;
}
const PPPortInfo dc_info_pp_text_draw_wrapped = { "text_draw_wrapped", 0x800BE078u, "iiiiiii", 'v', 32, dc_thunk_pp_text_draw_wrapped, 'g' };
