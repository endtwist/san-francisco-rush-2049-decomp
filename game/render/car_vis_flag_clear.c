/*
 * car_vis_flag_clear — clears one visibility flag of a car.
 *
 * Works on the word at 0x801392D8 + 4 * car: with arg1 nonzero it clears bit
 * 0x8000, otherwise bit 0x4000.
 *
 * ROM: 0x80092484 (112 bytes)
 */
#include "pp_rt.h"

void pp_car_vis_flag_clear(s16 arg0, s16 arg1);

/* car_vis_flag_clear @ 0x80092484 */
void pp_car_vis_flag_clear(s16 arg0, s16 arg1)
{
    {
        u32 temp_v0;
        u32 temp_v0_2;
        if (arg1 != 0)
            {
                temp_v0 = 0x801392D8u + (u32)arg0 * 4u;
                pp_st_s32(temp_v0, (s32)((u32)pp_ld_s32(temp_v0) & 4294934527u));
                return;
            }
        temp_v0_2 = 0x801392D8u + (u32)arg0 * 4u;
        pp_st_s32(temp_v0_2, pp_ld_s32(temp_v0_2) & ~16384);
    }
}

PPRet pp_thunk_car_vis_flag_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_vis_flag_clear((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_vis_flag_clear = { "car_vis_flag_clear", 0x80092484u, "ii", 'v', 32, pp_thunk_car_vis_flag_clear, 'g' };
