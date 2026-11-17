/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_slots_draw
 *   ROM addr : 0x800B1F30   size: 220 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800B1F30.c (byte-matched; lock src/blob/func_800B1F30.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/car_slots_draw.c (see docs/058). */
#include "pp_rt.h"

void pp_car_slots_draw(s16 arg0);

/* car_slots_draw @ 0x800B1F30: mechanically ported by port.py */
void pp_car_slots_draw(s16 arg0)
{
    {
        u32 temp_s2;
        u32 temp_v0;
        s16 temp_a0;
        s16 var_s1;
        u32 var_s0;
        s32 new_var;
        do
            {
                temp_s2 = 0x80152818u + (u32)arg0 * 952u;
                if (pp_ld_s32(temp_s2 + 244 * 1u) >= 0)
                    {
                        pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(0x80139320u + (u32)(arg0 << 6) * 1u)), pp_ai(2), pp_ai(15));
                        var_s0 = temp_s2 + 236 /*.pad0EC*/ + 36 * 1u;
                        var_s1 = 0;
                        do
                            {
                                temp_v0 = pp_ld_u32(var_s0 + 20 * 1u);
                                if (temp_v0 != 0)
                                    {
                                        (s32)pp_call_i(temp_v0, "ii", "indirect", 2, pp_ai(var_s0), pp_ai(0));
                                    }
                                else
                                    {
                                        temp_a0 = pp_ld_s16(var_s0 + 6 * 1u);
                                        if (temp_a0 >= 0)
                                            {
                                                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)(s32)temp_a0), pp_ai(1), pp_ai(15));
                                                pp_st_s16(var_s0 + 6 * 1u, (s16)-(new_var = 1));
                                            }
                                    }
                                var_s1 = (s16)(var_s1 + 1);
                                var_s0 += 24 * 1u;
                            }
                        while (var_s1 < 21);
                    }
            }
        while (0);
    }
}

PPRet pp_thunk_car_slots_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_slots_draw((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_slots_draw = { "car_slots_draw", 0x800B1F30u, "i", 'v', 32, pp_thunk_car_slots_draw, 'g' };
