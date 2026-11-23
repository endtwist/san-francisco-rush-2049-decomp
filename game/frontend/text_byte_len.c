/*
 * text_byte_len — length in bytes of a text string, counting at most max characters.
 *
 * A string starting with 0xFF is two bytes per character and ends at a zero pair; any other string is one byte per character and ends at a zero byte.
 *
 * ROM: 0x800B66B0 (152 bytes)
 * Native: the string is a `const u8 *` into a contiguous window of the bytes at its N64 address (native/nat_buf.h, built by the thunk and zero-padded so that an unterminated window ends the loops).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_buf.h"

s32 pp_text_byte_len(const u8 *str, s16 max);

s32 pp_text_byte_len(const u8 *str, s16 max)
{
    s32 count;
    u32 len;
    u8 c;

    count = 0;
    if (*str == 255) {
        len = 1;
        do {
            len = len + 2;
            count++;
            if (str[len - 1] == 0 && str[len - 2] == 0) {
                break;
            }
        } while (max < 0 || count <= max);
    } else {
        len = 0;
        do {
            c = *str;
            len++;
            count++;
            str++;
            if (c == 0) {
                break;
            }
        } while (max < 0 || count <= max);
    }
    return (s32)len;
}
