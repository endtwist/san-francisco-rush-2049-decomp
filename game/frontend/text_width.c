/*
 * text_width — returns the width of a text string in pixels in the current font.
 *
 * Sums the character widths (font metrics glyph extent plus the character gap), handles one-byte and two-byte (0xFF prefixed) strings, and stops at maxlen
 * characters when maxlen is not negative.
 *
 * ROM: 0x800B3FA4 (532 bytes)
 * Native: the font metrics are the loader's NlFontMetrics that text_font_tables_refresh (a callee, still called) leaves installed in text.bank (native/nat_font.h; the kerning
 * rows are the glyph's `image` words, nat_font_kern_row); the string is a `const u8 *` into a window of the bytes at its N64 address (native/nat_buf.h, built by the thunk).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_font.h"
#include "rom_calls.h"

s32 pp_text_width(const u8 *str, s16 maxlen);

s32 pp_text_width(const u8 *str, s16 maxlen)
{
    const NlFontMetrics *bank;
    s32 width;
    s32 pos;
    s32 wide;
    s32 ch;
    s32 step;
    s32 prev;
    s32 count;
    const u8 *s;

    text_font_tables_refresh(0);
    bank = nat_font_bank(text.bank);
    pos = 0;
    if (str[0] == 255) {
        s = str + 1;
        wide = 1;
        step = 2;
    } else {
        s = str;
        wide = 0;
        step = 1;
    }
    width = 0;
    count = 0;
    prev = -1;
    while ((maxlen < 0 || count < maxlen) && (s[pos] != 0 || (wide && s[pos + 1] != 0))) {
        if (bank->hdr.monospace) {
            width = width + (bank->hdr.fixed_width + (s8)text.char_gap);
        } else {
            if (wide) {
                ch = (s[pos] << 8) | s[pos + 1];
            } else {
                ch = s[pos];
            }
            if (ch == 32 || ch >= 256) {
                width = width + bank->hdr.space_width;
                prev = -1;
            } else {
                if (ch == 10) {
                    break;
                }
                ch = text.char_to_glyph[ch];
                if (ch < 0) {
                    width = width + bank->hdr.space_width;
                    prev = ch;
                } else {
                    width = width + (bank->glyph[ch].b8 - bank->glyph[ch].b6 + (s8)text.char_gap + 1);
                    if (prev > 0 && bank->hdr.kerning) {
                        width = width - nat_font_kern_row(bank, &bank->glyph[ch])[prev];
                    }
                    prev = ch;
                }
            }
        }
        pos = pos + step;
        count++;
    }
    return width - (s8)text.char_gap;
}

PPRet pp_thunk_text_width(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatFontAttach at;
    NatWin w;
    const u8 *str;

    nat_font_attach(&at);
    str = nat_win_open(&w, a[0].v.i, NAT_WIN);
    r.i = (u32)pp_text_width(str, (s16)a[1].v.i);
    nat_win_close(&w);
    nat_font_detach(&at);
    return r;
}
const PPPortInfo pp_info_text_width = { "text_width", 0x800B3FA4u, "ii", 'i', 32, pp_thunk_text_width, 'g' };
