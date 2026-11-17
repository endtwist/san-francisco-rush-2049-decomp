/*
 * map_range_clamped — maps a value from one range to another, clamped to the ends.
 *
 * Takes an input range (in_bound1, in_bound2), an input value and an output range
 * (out_bound1, out_bound2). Values outside the input range return the matching
 * output bound (either bound order works). A range narrower than 0.001 returns the
 * mean of the two output bounds. Otherwise it is the straight line through the two
 * (in, out) pairs.
 *
 * ROM: 0x800F92C8 (208 bytes)
 */
#include "pp_rt.h"

f32 pp_map_range_clamped(f32 in_bound1, f32 in_bound2, f32 input, f32 out_bound1, f32 out_bound2);

/* map_range_clamped @ 0x800F92C8 */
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
