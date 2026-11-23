/*
 * text_char_count — counts the characters of a text string.
 *
 * A string starting with 0xFF is read two bytes at a time up to a zero pair, any other string one byte at a time up to a zero byte. Returns the count.
 *
 * ROM: 0x800BE744 (120 bytes)
 */
#include "native/types.h"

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
