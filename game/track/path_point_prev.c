/*
 * path_point_prev — returns the previous point index on a path.
 *
 * For point arg0 on path arg1: returns it unchanged when it is 0 and the
 * anchor record's s16 at +2 is positive; the path's point count minus 1 when it
 * is 0 or equals the anchor section's first point for that path; otherwise
 * arg0 - 1.
 *
 * ROM: 0x800DC080 (160 bytes)
 */
#include "pp_rt.h"

s16 pp_path_point_prev(s16 arg0, s16 arg1);

/* path_point_prev @ 0x800DC080 */
s16 pp_path_point_prev(s16 arg0, s16 arg1)
{
    {
        if (arg0 == 0 && pp_ld_s16(0x80151CE8u + 2 * 1u) > 0)
            {
                return arg0;
            }
        if (arg0 == 0 || arg0 == pp_ld_s16(0x80151CE8u + 48 * 1u + (u32)pp_ld_s16(0x80151CE8u + 2 * 1u) * 80u + (u32)arg1 * 2u))
            {
                return (s16)(pp_ld_u16(0x8012E5E8u + (u32)(arg1 * 8) * 1u) - 1);
            }
        return (s16)(arg0 - 1);
    }
}

PPRet pp_thunk_path_point_prev(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_path_point_prev((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_path_point_prev = { "path_point_prev", 0x800DC080u, "ii", 'i', 16, pp_thunk_path_point_prev, 'g' };
