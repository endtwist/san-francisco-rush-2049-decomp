/*
 * text_char_count — counts the characters of a text string.
 *
 * A string starting with 0xFF is read two bytes at a time up to a zero pair, any other string one byte at a time up to a zero byte. Returns the count.
 *
 * ROM: 0x800BE744 (120 bytes)
 * Native: the string is a `const u8 *` into a contiguous window of the bytes at its N64 address (native/nat_buf.h, built by the thunk).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_buf.h"

s32 pp_text_char_count(const u8 *string);

s32 pp_text_char_count(const u8 *string)
{
    s32 count = 0;
    const u8 *cursor = string;

    if (*cursor == 255) {
        cursor++;
        while (cursor[0] || cursor[1]) {
            cursor += 2;
            count++;
        }
    } else {
        while (*cursor++) {
            count++;
        }
    }
    return count;
}

PPRet pp_thunk_text_char_count(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin w;
    const u8 *string = nat_win_open(&w, a[0].v.i, NAT_WIN);
    r.i = (u32)pp_text_char_count(string);
    nat_win_close(&w);
    return r;
}
const PPPortInfo pp_info_text_char_count = { "text_char_count", 0x800BE744u, "i", 'i', 32, pp_thunk_text_char_count, 'g' };
