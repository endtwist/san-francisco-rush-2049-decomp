/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_select_handler
 *   ROM addr : 0x800D138C   size: 360 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/car_select_handler.c (byte-matched; lock src/blob/car_select_handler.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/crash/car_select_handler.c (see docs/058). */
#include "pp_rt.h"

void pp_car_select_handler(s16 arg0);

/* car_select_handler @ 0x800D138C: mechanically ported by port.py */
void pp_car_select_handler(s16 arg0)
{
    {
        u32 temp_v0;
        u32 temp_a1;
        temp_v0 = 0x80152818u + (u32)arg0 * 952u;
        switch ((s32)(s8)pp_ld_u8(temp_v0 + 236 /*.pad0EC*/ + 620 * 1u))
            {
                case 0:
                    if ((s8)pp_ld_u8(temp_v0 + 236 /*.pad0EC*/ + 621 * 1u) <= 0)
                        {
                            temp_a1 = (u32)(arg0 * 2056) * 1u + 0x8014A250u;
                            if (pp_ld_s8(temp_a1 + 1600 * 1u) != 0)
                                {
                                    pp_st_s8(temp_v0 + 236 /*.pad0EC*/ + 1 * 1u, -1);
                                    pp_call_v(0x800C4F68u, "iii", "func_800C4F68", 3, pp_ai(2), pp_ai(temp_a1), pp_ai(0));
                                    pp_st_u8(temp_v0 + 236 /*.pad0EC*/ + 620 * 1u, 1);
                                    pp_st_f32(temp_v0 + 268 * 1u, pp_ld_f32(temp_a1 + 1812 * 1u));
                                }
                        }
                return;
                case 2:
                    case 3:
                        return;
                case 1:
                    if (pp_ld_s32(0x8014A110u) == 6)
                        {
                            if (pp_ld_f32(0x8014A964u + (u32)(arg0 * 2056) * 1u) - pp_ld_f32(temp_v0 + 268 * 1u) > 2.25f)
                                {
                                    pp_st_u8(temp_v0 + 236 /*.pad0EC*/ + 620 * 1u, 2);
                                    return;
                                }
                        }
                    else
                        if (pp_ld_f32(0x8014A964u + (u32)(arg0 * 2056) * 1u) - pp_ld_f32(temp_v0 + 268 * 1u) > 3.5f)
                            {
                                pp_st_u8(temp_v0 + 236 /*.pad0EC*/ + 620 * 1u, 2);
                            }
                break;
            }
    }
}

PPRet pp_thunk_car_select_handler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_select_handler((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_select_handler = { "car_select_handler", 0x800D138Cu, "i", 'v', 32, pp_thunk_car_select_handler, 'g' };
