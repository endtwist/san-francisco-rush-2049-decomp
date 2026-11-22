/*
 * text_center_x — x coordinate for centring a string (the name does
 * not match).
 *
 * Returns arg1 minus half the pixel width of the string arg0 in the current font
 * (text_width), as an s16: the x at which the string starts if it is to be
 * centred on arg1.
 *
 * ROM: 0x800B71A0 (52 bytes)
 * Native: the string is a typed pointer that is only measured by text_width (it goes through the address map back to its N64 address for the registry call).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
s32 pp_text_width(const u8 *str, s16 maxlen);

s16 pp_text_center_x(const u8 *str, s16 x);

s16 pp_text_center_x(const u8 *str, s16 x)
{
    u32 width = (u32)pp_text_width(str, -1);

    return (s16)((u32)x - (width >> 1));
}

PPRet pp_thunk_text_center_x(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)(s32)pp_text_center_x((const u8 *)nat_ptr(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_text_center_x = { "text_center_x", 0x800B71A0u, "ii", 'i', 16, pp_thunk_text_center_x, 'g' };
