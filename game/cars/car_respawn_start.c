/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_respawn_start
 *   ROM addr : 0x800C54F0   size: 244 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C54F0.c (byte-matched; lock src/blob/func_800C54F0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/cars/car_respawn_start.c (see docs/058). */
#include "pp_rt.h"

void pp_car_respawn_start(s16 arg0, s32 arg1);

/* car_respawn_start @ 0x800C54F0: mechanically ported by port.py */
void pp_car_respawn_start(s16 arg0, s32 arg1)
{
    {
        u32 temp_v0_2;
        u32 new_var;
        s32 new_var2;
        s32 temp_v0;
        if (!(pp_ld_f32(0x801543CCu) < 5.0f))
            {
                ;
                new_var2 = (s32)-1u;
                new_var = 0x8014A250u;
                if (pp_ld_s32(0x8014A110u) == 4)
                    {
                        pp_call_v(0x800C3578u, "i", "stunt_abort", 1, pp_ai((u32)(s32)arg0));
                    }
                if (pp_ld_s32(0x8014A110u) == 6)
                    {
                        (s32)pp_call_i(0x8038CA24u, "i", "func_8038ca24", 1, pp_ai((u32)arg0));
                    }
                pp_call_v(0x800C4F68u, "iii", "car_place_on_path", 3, pp_ai(2), pp_ai((u32)(arg0 * 2056) * 1u + new_var), pp_ai((u32)(temp_v0 = 1)));
                temp_v0_2 = 0x80152818u + (u32)arg0 * 952u;
                pp_st_u8(temp_v0_2 + 236 /*.pad0EC*/ + 620 * 1u, 2);
                if ((s8)pp_ld_u8(0x80142760u) != 0 && arg1 != 0)
                    {
                        pp_st_u8(temp_v0_2 + 236 /*.pad0EC*/ + 621 * 1u, 0);
                        return;
                    }
                pp_st_u8(temp_v0_2 + 236 /*.pad0EC*/ + 621 * 1u, (u8)new_var2);
            }
    }
}

PPRet pp_thunk_car_respawn_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_respawn_start((s16)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_respawn_start = { "car_respawn_start", 0x800C54F0u, "ii", 'v', 32, pp_thunk_car_respawn_start, 'g' };
