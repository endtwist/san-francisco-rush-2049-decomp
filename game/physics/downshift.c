/*
 * downshift — drops one gear when the shift timer allows.
 *
 * If the gear (+0x3F4) is 2 or higher and the shift time (+0x658) is
 * before the model clock (+0x714), the gear goes down by one and the shift
 * time is set to the clock plus 1.0.
 *
 * ROM: 0x800E30AC (72 bytes)
 */
#include "pp_rt.h"

void pp_downshift(u32 arg0);


void pp_downshift(u32 arg0)
{
    {
        f32 temp_f0;
        s16 temp_v0;
        temp_v0 = pp_ld_s16(arg0 + 1012 * 1u);
        if (temp_v0 >= 2)
            {
                temp_f0 = pp_ld_f32(arg0 + 1812 * 1u);
                if (pp_ld_f32(arg0 + 1624 * 1u) < temp_f0)
                    {
                        pp_st_s16(arg0 + 1012 * 1u, (s16)(temp_v0 - 1));
                        pp_st_f32(arg0 + 1624 * 1u, temp_f0 + 1.0f);
                    }
            }
    }
}

PPRet pp_thunk_downshift(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_downshift(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_downshift = { "downshift", 0x800E30ACu, "i", 'v', 32, pp_thunk_downshift, 'g' };
