/*
 * text_center_x — x coordinate for centring a string.
 *
 * Returns arg1 minus half the pixel width of the string arg0 in the current font (text_width), as an s16: the x at which the string starts
 * if it is to be centred on arg1.
 *
 * ROM: 0x800B71A0 (52 bytes)
 */
#include "native/types.h"
#include "rom_calls.h"
s32 pp_text_width(const u8 *str, s16 maxlen);

s16 pp_text_center_x(const u8 *str, s16 x);

s16 pp_text_center_x(const u8 *str, s16 x)
{
    u32 width = (u32)pp_text_width(str, -1);

    return (s16)((u32)x - (width >> 1));
}
