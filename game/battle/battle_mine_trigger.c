/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : battle_mine_trigger
 *   ROM addr : 0x8010C7F4   size: 384 bytes   image: game (0x80086A50)
 *   subsystem: battle
 *   source   : SFRush2049-decomp/src/blob/func_8010C7F4.c (byte-matched; lock src/blob/func_8010C7F4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/battle/battle_mine_trigger.c (see docs/058). */
#include "pp_rt.h"

void pp_battle_mine_trigger(u32 arg0);

/* battle_mine_trigger @ 0x8010C7F4: mechanically ported by port.py */
void pp_battle_mine_trigger(u32 arg0)
{
    PP_FRAME(_fp, 24);
    {
        s32 pad;
        u32 car;
        if (pp_ld_s8(0x8014A890u + (u32)(pp_ld_s8(arg0 + 92 * 1u) * 2056) * 1u) == 0)
            {
                car = 0x80152818u + (u32)pp_ld_s8(arg0 + 92 * 1u) * 952u;
                if (pp_ld_s8(car + 900 * 1u) == 5)
                    {
                        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(arg0 + 68 * 1u) - pp_ld_f32(car + 8 * 1u));
                        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(arg0 + 72 * 1u) - pp_ld_f32(car + 12 * 1u));
                        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(arg0 + 76 * 1u) - pp_ld_f32(car + 16 * 1u));
                        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(car + 44 * 1u));
                        if (pp_ld_f32(_fp + 12 + 2 * 4u) >= 0.0f)
                            {
                                (s32)pp_call_i(0x8038D3A4u, "iii", "func_8038d3a4", 3, pp_ai(0x80152818u + (u32)pp_ld_s8(arg0 + 101 * 1u) * 952u), pp_ai(car), pp_ai(280));
                            }
                        else
                            {
                                (s32)pp_call_i(0x8038D3A4u, "iii", "func_8038d3a4", 3, pp_ai(0x80152818u + (u32)pp_ld_s8(arg0 + 101 * 1u) * 952u), pp_ai(car), pp_ai(800));
                            }
                    }
                else
                    {
                        (s32)pp_call_i(0x8038D3A4u, "iii", "func_8038d3a4", 3, pp_ai(0x80152818u + (u32)pp_ld_s8(arg0 + 101 * 1u) * 952u), pp_ai(car), pp_ai(800));
                    }
                pp_st_u8(arg0 + 4 * 1u, (u8)(pp_ld_u8(arg0 + 4 * 1u) & 65533));
                pp_call_v(0x800FEA00u, "iiii", "car_sfx_play_at", 4, pp_ai((u32)pp_ld_s32(0x8011754Cu + (u32)(pp_ld_s16(arg0 + 16 * 1u) * 48) * 1u)), pp_ai((u32)(s32)pp_ld_s8(arg0 + 92 * 1u)), pp_ai(arg0 + 56 * 1u), pp_ai(2));
            }
    }
}

PPRet pp_thunk_battle_mine_trigger(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_battle_mine_trigger(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_battle_mine_trigger = { "battle_mine_trigger", 0x8010C7F4u, "i", 'v', 32, pp_thunk_battle_mine_trigger, 'g' };
