/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : view_vec_clear
 *   ROM addr : 0x800F8E90   size: 56 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F8E90.c (byte-matched; lock src/blob/func_800F8E90.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/view_vec_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_view_vec_clear(s16 arg0);

/* view_vec_clear @ 0x800F8E90: mechanically ported by port.py */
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
