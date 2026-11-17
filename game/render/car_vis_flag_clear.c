/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_vis_flag_clear
 *   ROM addr : 0x80092484   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80092484.c (byte-matched; lock src/blob/func_80092484.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/car_vis_flag_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_car_vis_flag_clear(s16 arg0, s16 arg1);

/* car_vis_flag_clear @ 0x80092484: mechanically ported by port.py */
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
