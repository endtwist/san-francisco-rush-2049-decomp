/*
 * bsearch — C library binary search (bsearch).
 *
 * Searches `n` elements of `size` bytes starting at `base` for `key`, calling the
 * comparison function `compar(key, element)` (a game-code address, called through the
 * port's indirect call) and returning the matching element's address or 0. Returns 0 at
 * once when n or size is 0. After the halving loop it makes one last comparison
 * against the single remaining candidate.
 *
 * ROM: 0x80092C58 (296 bytes)
 */
#include "pp_rt.h"

u32 pp_bsearch(u32 key, u32 base, u32 n, u32 size, u32 compar);

/* entity_name_copy @ 0x80092C58 */
u32 pp_bsearch(u32 key, u32 base, u32 n, u32 size, u32 compar)
{
    {
        s32 adjust;
        s32 unused;
        u32 end;
        u32 mid;
        s32 result;
        if (n == 0 || size == 0)
            {
                return 0;
            }
        end = base + n * size * 1u;
        while (n != 0)
            {
                mid = base + pp_div_u32(n, 2) * size * 1u;
                result = (s32)pp_call_i(compar, "ii", "indirect", 2, pp_ai(key), pp_ai(mid));
                if (result < 0)
                    {
                        n = pp_div_u32(n, 2);
                    }
                else
                    if (result > 0)
                        {
                            base = mid + size * 1u;
                            adjust = (n & 1) ? 0 : 1;
                            n = pp_div_u32(n, 2) - (u32)adjust;
                        }
                    else
                        {
                            return mid;
                        }
            }
        if (base < end && (s32)pp_call_i(compar, "ii", "indirect", 2, pp_ai(key), pp_ai(base)) == 0)
            {
                return base;
            }
        return 0;
    }
}

PPRet pp_thunk_bsearch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_bsearch(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_bsearch = { "bsearch", 0x80092C58u, "iiiii", 'i', 32, pp_thunk_bsearch, 'g' };
