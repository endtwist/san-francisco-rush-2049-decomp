/*
 * sndBSearch — MusyX: generic binary search.
 *
 * Searches `count` elements of `size` bytes from `base` for `key`, calling
 * the comparator `compare(key, element)` (negative means search lower).
 * Returns the matching element, or 0 if there is none.
 *
 * ROM: 0x8001E864 (204 bytes)
 */
#include "pp_rt.h"

u32 pp_sndBSearch(u32 key, u32 base, s32 count, s32 size, u32 compare);

u32 pp_sndBSearch(u32 key, u32 base, s32 count, s32 size, u32 compare)
{
    {
        s32 low;
        s32 high;
        s32 middle;
        s32 result;
        u32 element;
        if (count != 0)
            {
                low = 1;
                high = count;
                do
                    {
                        middle = (low + high) >> 1;
                        element = base + (u32)(size * (middle - 1)) * 1u;
                        result = (s32)pp_call_i(compare, "ii", "indirect", 2, pp_ai(key), pp_ai(element));
                        if (result == 0)
                            {
                                return element;
                            }
                        if (result < 0)
                            {
                                high = middle - 1;
                            }
                        else
                            {
                                low = middle + 1;
                            }
                    }
                while (high >= low);
            }
        return 0;
    }
}

PPRet pp_thunk_sndBSearch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_sndBSearch(a[0].v.i, a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_sndBSearch = { "sndBSearch", 0x8001E864u, "iiiii", 'i', 32, pp_thunk_sndBSearch, 'g' };
