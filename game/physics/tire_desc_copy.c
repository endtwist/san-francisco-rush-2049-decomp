/*
 * tire_desc_copy — copies the first six floats of a tire descriptor.
 *
 * Copies 24 bytes from the descriptor at arg0 to the one at arg1.
 *
 * ROM: 0x800D09E8 (52 bytes)
 */
#include "pp_rt.h"

void pp_tire_desc_copy(u32 arg0, u32 arg1);

/* tire_desc_copy @ 0x800D09E8 */
void pp_tire_desc_copy(u32 arg0, u32 arg1)
{
    {
        pp_st_f32(arg1 + 0 * 1u, pp_ld_f32(arg0 + 0 * 1u));
        pp_st_f32(arg1 + 4 * 1u, pp_ld_f32(arg0 + 4 * 1u));
        pp_st_f32(arg1 + 8 * 1u, pp_ld_f32(arg0 + 8 * 1u));
        pp_st_f32(arg1 + 12 * 1u, pp_ld_f32(arg0 + 12 * 1u));
        pp_st_f32(arg1 + 16 * 1u, pp_ld_f32(arg0 + 16 * 1u));
        pp_st_f32(arg1 + 20 * 1u, pp_ld_f32(arg0 + 20 * 1u));
    }
}

PPRet pp_thunk_tire_desc_copy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tire_desc_copy(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_tire_desc_copy = { "tire_desc_copy", 0x800D09E8u, "ii", 'v', 32, pp_thunk_tire_desc_copy, 'g' };
