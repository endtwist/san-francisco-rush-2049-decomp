/*
 * text_wrap_line_count — counts the lines a string takes when wrapped to a width.
 *
 * Same wrapping rule as text_draw_wrapped: leading spaces are dropped, a line
 * ends at a carriage return, a line feed, the end of the string or at the last
 * space before the width is exceeded, where the width of each character is
 * font_char_width plus the letter gap (text_gap_get, byte 0x80149B70) for
 * non-space characters. A leading 0xFF byte marks 16-bit characters. Returns the
 * number of lines.
 *
 * Native: the string is a byte array and the original's pointers are offsets into it (the space position is valid only once a space
 * was seen, the original's null); the letter gap is text.char_gap; the character width is a port reached through the registry. The harness
 * thunk copies the string out of the image up to its end; a caller passes its own string.
 *
 * ROM: 0x800BDEBC (444 bytes)  text_wrap_line_count
 * ROM: 0x800BDEB0  text_gap_get
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef text_wrap_line_count   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/types.h"
#include "native/nat.h"
s32 pp_font_char_width(u16 id);

static s8 text_gap_get(void);
s16 text_wrap_line_count(s16 width, const u8 *text);

/* text_gap_get @ 0x800BDEB0 */
static s8 text_gap_get(void)
{
    return (s8)text.char_gap;
}

/* text_wrap_line_count @ 0x800BDEBC */
s16 text_wrap_line_count(s16 width, const u8 *string)
{
    s32 start;         /* offsets into the string: the original's pointers */
    s16 lines;
    s32 step;
    s32 p;
    s16 ch;
    s16 w;
    s16 n;
    s16 gap;
    s32 space = 0;     /* offset of the last space seen, valid when have_space */
    int have_space = 0;
    s8 wide = (s8)(string[0] == 255);

    if (wide) {
        start = 1;
        step = 2;
    } else {
        start = 0;
        step = 1;
    }
    gap = text_gap_get();
    w = 0;
    n = 0;
    lines = 0;
    for (;;) {
        p = start;
        for (;;) {
            if (wide)
                ch = (s16)((string[p + 0] << 8) | string[p + 1]);
            else
                ch = string[p];
            if (ch == 32 && w == 0) {
                start += step;
                p = start;
                continue;
            }
            if (ch == 0)
                break;
            if (ch == 13)
                break;
            if (ch == 10)
                break;
            w = (s16)(w + pp_font_char_width((u16)ch));
            if (ch != 32) {
                w = (s16)(w + gap);
            } else if (!(have_space && space == p - step)) {
                space = p;
                have_space = 1;
            }
            p += step;
            if (width < w && have_space) {
                p = space;
                break;
            }
            n++;
        }
        lines++;
        if (ch == 0 || lines == 32767)
            break;
        start = step + p;
        n = 0;
        w = 0;
        have_space = 0;
    }
    return lines;
}

/* a word of the image: RDRAM through the state, the caller's emulated frame through its cell */
static u32 peek_word(u32 n64)
{
    return n64 >= 0x80800000u ? *nat_cell(n64) : nat_peek_u32(n64);
}

PPRet pp_thunk_text_wrap_line_count(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the string lives in the image (heap, ROM data or the caller's frame): copy it out up to its terminator */
    static u8 buf[8192];
    u32 addr = a[1].v.i;
    u32 k;

    int done = 0;

    for (k = 0; !done && k + 4 <= sizeof buf - 4; k += 4) {
        u32 sh = (addr + k) & 3u;
        u32 word = peek_word((addr + k) & ~3u);
        u32 next = sh ? peek_word(((addr + k) & ~3u) + 4) : 0;
        u32 v = sh ? (word << (8 * sh)) | (next >> (32 - 8 * sh)) : word;   /* the four bytes from addr + k, big endian */
        u32 i;

        buf[k] = (u8)(v >> 24);
        buf[k + 1] = (u8)(v >> 16);
        buf[k + 2] = (u8)(v >> 8);
        buf[k + 3] = (u8)v;
        for (i = 0; i < 4; i++) {   /* the terminator: a zero byte (narrow), a zero 16-bit character at an odd offset (wide) */
            u32 at = k + i;

            if (buf[0] != 255 ? buf[at] == 0 : (at >= 2 && (at & 1) == 0 && buf[at] == 0 && buf[at - 1] == 0))
                done = 1;
        }
    }
    memset(buf + k, 0, sizeof buf - k);
    r.i = (u32)(s32)text_wrap_line_count((s16)a[0].v.i, buf);
    return r;
}
const PPPortInfo pp_info_text_wrap_line_count = { "text_wrap_line_count", 0x800BDEBCu, "ii", 'i', 32, pp_thunk_text_wrap_line_count, 'g' };
