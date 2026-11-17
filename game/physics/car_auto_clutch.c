/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_auto_clutch
 *   ROM addr : 0x800E5C9C   size: 200 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E5C9C.c (byte-matched; lock src/blob/func_800E5C9C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/car_auto_clutch.c (see docs/058). */
#include "pp_rt.h"

void pp_car_auto_clutch(u32 object);

/* car_auto_clutch @ 0x800E5C9C: mechanically ported by port.py */
void pp_car_auto_clutch(u32 object)
{
    {
        s32 value = pp_ld_s16(object + 2000 * 1u);
        s32 magnitude;
        if (value >= 0)
            magnitude = value;
        else
            magnitude = -value;
        if (magnitude < 1000 && pp_ld_f32(object + 1836 * 1u) < pp_ld_f32(0x80124484u))
            pp_st_f32(object + 1828 * 1u, 1.0f);
        else
            if (pp_ld_f32(object + 1832 * 1u) > pp_ld_f32(0x80124488u))
                {
                    if (magnitude < 4000)
                        pp_st_f32(object + 1828 * 1u, 1.0f);
                    else
                        if (magnitude >= 5000)
                            pp_st_f32(object + 1828 * 1u, 0.0f);
                        else
                            pp_st_f32(object + 1828 * 1u, (f32)(5000 - magnitude) * pp_ld_f32(0x8012448Cu));
                }
            else
                pp_st_f32(object + 1828 * 1u, 0.0f);
    }
}

PPRet pp_thunk_car_auto_clutch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_auto_clutch(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_auto_clutch = { "car_auto_clutch", 0x800E5C9Cu, "i", 'v', 32, pp_thunk_car_auto_clutch, 'g' };
