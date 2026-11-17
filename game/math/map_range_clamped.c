/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : map_range_clamped
 *   ROM addr : 0x800F92C8   size: 208 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/groups/render_large_objects/group.c (byte-matched; lock src/blob/groups/render_large_objects/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/map_range_clamped.c (see docs/058). */
#include "pp_rt.h"

f32 pp_map_range_clamped(f32 in_bound1, f32 in_bound2, f32 input, f32 out_bound1, f32 out_bound2);

/* map_range_clamped @ 0x800F92C8: mechanically ported by port.py */
f32 pp_map_range_clamped(f32 in_bound1, f32 in_bound2, f32 input, f32 out_bound1, f32 out_bound2)
{
    {
        f32 slope;
        f32 offset;
        if (in_bound1 < in_bound2)
            {
                if (input < in_bound1)
                    return out_bound1;
                else
                    if (input > in_bound2)
                        return out_bound2;
            }
        else
            {
                if (input < in_bound2)
                    return out_bound2;
                else
                    if (input > in_bound1)
                        return out_bound1;
            }
        if (fabsf(in_bound1 - in_bound2) < 0.001f)
            return (out_bound1 + out_bound2) * 0.5f;
        slope = (out_bound1 - out_bound2) / (in_bound1 - in_bound2);
        offset = out_bound1 - slope * in_bound1;
        return slope * input + offset;
    }
}

PPRet pp_thunk_map_range_clamped(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_map_range_clamped(a[0].v.f, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f);
    return r;
}
const PPPortInfo pp_info_map_range_clamped = { "map_range_clamped", 0x800F92C8u, "fffff", 'f', 32, pp_thunk_map_range_clamped, 'g' };
