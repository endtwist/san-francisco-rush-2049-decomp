/*
 * text_glyphs_emit — emits the glyphs of a string into the display list.
 *
 * Sets the clip rectangle, the draw flags and the palette (ui_clip_rect_set, ui_draw_flags_set, ui_draw_flags_clear, ui_palette_set), looks the glyphs up in the font
 * (text.bank, text.glyphs, text.char_to_glyph) and draws each one as a textured rectangle (draw_tex_rect).
 *
 * ROM: 0x800B6788 (1124 bytes)
 * Native: the font metrics are the loader's NlFontMetrics that text_font_tables_refresh (a callee, still called) leaves installed in text.bank (native/nat_font.h, as
 * text_width); the glyph pages are the words text.page_tex[]; the string is a `const u8 *` into a window of the bytes at its N64 address (native/nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_font.h"
#include "native/nat_buf.h"
#include "rom_calls.h"
void pp_draw_tex_rect(s32 x, s32 y, s32 right, s32 bottom, s32 s, s32 t);
void pp_ui_palette_set(const u8 *img, s32 mode, s32 pal, s32 bank);
void pp_ui_clip_rect_set(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

#undef text_glyphs_emit /* rom_calls.h: the registry call macro of this function */

void pp_text_glyphs_emit(const u8 *str, u32 length);

/* texture page of the glyph sheet: its image word, size and the texture load for it */
static void page_setup(u32 image)
{
    u32 size = nat_peek_u32(image + 0x10);       /* width and height halfwords of the page record */
    u32 w = size >> 16;
    u32 h = size & 0xFFFFu;

    tex_image_load_emit(nat_peek_u32(image + 0x18), (u16)text.tex_fmt, (u16)text.tex_siz, w, h, 0, 0, w - 1, h - 1, 0, 0);
}

/* IDO unsigned float->int under round-to-zero (cvt.w.s, Invalid -> retry biased by 2^31) */
static u32 f2u_rz(f32 f)
{
    if (f >= -2147483648.0f && f < 2147483648.0f) {      /* first cvt.w.s valid */
        s32 r = (s32)f;
        return r < 0 ? 0xFFFFFFFFu : (u32)r;
    }
    f32 g = f - 2147483648.0f;
    if (g >= -2147483648.0f && g < 2147483648.0f)
        return (u32)(s32)g | 0x80000000u;
    return 0xFFFFFFFFu;
}

void pp_text_glyphs_emit(const u8 *str, u32 length)
{
    const NlFontMetrics *bank;
    const u8 *s;
    s32 count, x, y, pos, prev, step, wide, ch, cur_page;

    text_font_tables_refresh(0);
    bank = nat_font_current();
    pp_ui_clip_rect_set(0, 0, (u32)video.width - 1, (u32)video.height - 1);
    ui_draw_flags_set(text.flags);
    ui_draw_flags_clear(~text.flags);
    ui_palette_img = NULL;
    if (text.flags & 0x20)
        text.color = (text.color & 0xFFFFFF00u) | (u8)f2u_rz(text_801146BC.fade_amount);      /* byte 3 of the big-endian colour word (0x80149B4B) */
    pp_ui_palette_set(&text.color, (u32)text.tex_fmt, (u32)text.tex_siz, 0);
    page_setup((u32)text.page_tex[0]);
    cur_page = 0;
    if (str[0] == 0xFF) { length = (length - 2) & 0xFFFF; s = str + 1; wide = 1; step = 2; }
    else                { length = (length - 1) & 0xFFFF; s = str;     wide = 0; step = 1; }
    x = text.x;
    y = text.y;
    prev = -1;
    count = (s32)length;
    pos = 0;
    if (count <= 0) return;
    do {
        ch = wide ? (s[pos] << 8 | s[pos + 1]) : s[pos];
        if (ch == 0x0A) {
            x = text.x;
            ch = -1;
            y = y + bank->hdr.b2 + bank->hdr.b3 + text.line_gap;
        } else if (ch == 0x20 || ch >= 0x100 || (ch = text.char_to_glyph[ch]) < 0) {
            ch = -1;
            if (bank->hdr.monospace == 0) x += bank->hdr.space_width;
            else                          x += bank->hdr.fixed_width + (s8)text.char_gap;
        } else {
            const NlFontGlyph *g = &bank->glyph[nat_index(ch, 255, __LINE__)];
            s32 off = 0, adv;

            if (prev > 0) {
                if (bank->hdr.kerning != 0 && bank->hdr.monospace == 0)
                    x -= nat_font_kern_row(bank, g)[prev];
            }
            if (cur_page != g->b5) {
                cur_page = g->b5;
                page_setup((u32)text.page_tex[nat_index(g->b5, 4, __LINE__)]);
            }
            if (bank->hdr.monospace != 0)
                off = (bank->hdr.fixed_width - (s32)g->b8 + (s32)g->b6 - 1) / 2;
            pp_draw_tex_rect(off + x, y, g->b8 + (off + x) - g->b6, g->b9 + y - g->b7, g->b6, g->b7);
            adv = bank->hdr.monospace != 0 ? (s32)bank->hdr.fixed_width : g->b8 - g->b6 + 1;
            x = x + adv + (s8)text.char_gap;
        }
        prev = ch;
        pos += step;
    } while (pos < count);
}

PPRet pp_thunk_text_glyphs_emit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin w;
    const u8 *str;

    nat_font_attach();
    str = nat_win_open(&w, a[0].v.i, NAT_WIN);
    pp_text_glyphs_emit(str, a[1].v.i);
    nat_win_close(&w);
    return r;
}
const PPPortInfo pp_info_text_glyphs_emit = { "text_glyphs_emit", 0x800B6788u, "ii", 'v', 32, pp_thunk_text_glyphs_emit, 'o' };
