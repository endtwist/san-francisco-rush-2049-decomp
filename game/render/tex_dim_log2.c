/*
 * tex_dim_log2 — returns the log2 size of a texture dimension.
 *
 * Returns ceil(log2(|n|)) for a texture dimension: 0 for |n| of 0 or 1, 1 for
 * 2, 2 for 3-4, and so on up to 10, which every |n| above 512 gives. Used for
 * the tile mask sizes.
 *
 * ROM: 0x80087804 (220 bytes)
 */
#include "pp_rt.h"

s32 pp_tex_dim_log2(s32 arg0);

s32 pp_tex_dim_log2(s32 arg0)
{
    {
        if (arg0 < 0)
            {
                arg0 = -arg0;
            }
        if (arg0 >= 513)
            {
                return 10;
            }
        if (arg0 >= 257)
            {
                return 9;
            }
        if (arg0 >= 129)
            {
                return 8;
            }
        if (arg0 >= 65)
            {
                return 7;
            }
        if (arg0 >= 33)
            {
                return 6;
            }
        if (arg0 >= 17)
            {
                return 5;
            }
        if (arg0 >= 9)
            {
                return 4;
            }
        if (arg0 >= 5)
            {
                return 3;
            }
        if (arg0 >= 3)
            {
                return 2;
            }
        if (arg0 >= 2)
            {
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_tex_dim_log2(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_tex_dim_log2((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_tex_dim_log2 = { "tex_dim_log2", 0x80087804u, "i", 'i', 32, pp_thunk_tex_dim_log2, 'g' };
