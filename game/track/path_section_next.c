/*
 * path_section_next — returns the next point index on a path.
 *
 * For point arg0 on path arg1: when arg0 + 1 equals the path's point count it
 * returns the anchor section's first point for that path (record 0x80151CE8 +
 * 80 * the s16 at +2, entry +48); otherwise arg0 + 1.
 *
 * ROM: 0x800B9338 (112 bytes)
 */
#include "pp_rt.h"

s16 pp_path_section_next(s16 arg0, s16 arg1);

/* path_section_next @ 0x800B9338 */
s16 pp_path_section_next(s16 arg0, s16 arg1)
{
    {
        if (arg0 + 1 == pp_ld_u16(0x8012E5E8u + (u32)(arg1 * 8) * 1u))
            {
                return pp_ld_s16((u32)(pp_ld_s16(0x80151CE8u + 2 * 1u) * 80) * 1u + (0, 0x80151CE8u) + (u32)(arg1 * 2) * 1u + 48 * 1u);
            }
        return (s16)(((u32)arg0 & 4294967295u) + 1);
    }
}

PPRet pp_thunk_path_section_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_path_section_next((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_path_section_next = { "path_section_next", 0x800B9338u, "ii", 'i', 16, pp_thunk_path_section_next, 'g' };
