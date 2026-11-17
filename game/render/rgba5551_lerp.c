/*
 * rgba5551_lerp — blends two RGBA5551 colours by a ratio of 0..255.
 *
 * Ratio 0 returns the left colour unchanged and 255 or more returns the right
 * one. In between, each of red (0xF800), green (0x07C0) and blue (0x003E)
 * is computed as (left * (255 - ratio) + right * ratio) >> 8 and masked back
 * into place; the result always has the alpha bit set. Because the weights
 * add up to 255 and the shift is 8, blended colours come out very slightly darker.
 *
 * ROM: 0x800B0EA0 (192 bytes)
 */
#include "pp_rt.h"

u32 pp_rgba5551_lerp(s32 ratio, u32 left, u32 right);

u32 pp_rgba5551_lerp(s32 ratio, u32 left, u32 right)
{
    {
        u32 inverse;
        u32 red;
        u32 green;
        u32 blue;
        if (ratio == 0)
            return left;
        if (ratio >= 255)
            return right;
        inverse = 255u - (u32)ratio;
        red = (u32)(((s32)((left & 63488) * inverse + (right & 63488) * (u32)ratio) >> 8) & 63488);
        green = (u32)(((s32)((left & 1984) * inverse + (right & 1984) * (u32)ratio) >> 8) & 1984);
        blue = (u32)(((s32)((left & 62) * inverse + (right & 62) * (u32)ratio) >> 8) & 62);
        return red | green | blue | 1;
    }
}

PPRet pp_thunk_rgba5551_lerp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_rgba5551_lerp((s32)a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_rgba5551_lerp = { "rgba5551_lerp", 0x800B0EA0u, "iii", 'i', 32, pp_thunk_rgba5551_lerp, 'g' };
