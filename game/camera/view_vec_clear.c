/*
 * view_vec_clear — clears a view's camera vector.
 *
 * Zeroes the 12-byte vector 0x801526A8[view], which steady_move_cam also writes.
 *
 * ROM: 0x800F8E90 (56 bytes)
 */
#include "pp_rt.h"

void pp_view_vec_clear(s16 arg0);

/* view_vec_clear @ 0x800F8E90 */
void pp_view_vec_clear(s16 arg0)
{
    {
        u32 temp_v0;
        u32 new_var;
        u32 new_var2;
        new_var2 = 0x801526A8u;
        temp_v0 = (u32)(arg0 * 12) * 1u + new_var2;
        new_var2 = 8 * 1u + (new_var = temp_v0);
        pp_st_f32(temp_v0 + 0 * 1u, 0.0f);
        pp_st_f32(temp_v0 + 4 * 1u, 0.0f);
        pp_st_f32(new_var2, 0.0f);
    }
}

PPRet pp_thunk_view_vec_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_vec_clear((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_view_vec_clear = { "view_vec_clear", 0x800F8E90u, "i", 'v', 32, pp_thunk_view_vec_clear, 'g' };
