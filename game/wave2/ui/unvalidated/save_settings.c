/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : save_settings
 *   ROM addr : 0x800DE20C   size: 584 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/near_miss_B133/save_settings_homes.c : save_settings (attempt, slice)
 *   oracle   : UNTESTED 0/0 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_save_settings(s32 menu, s32 mode, u32 abi2, u32 abi3, u32 input4, u32 input5, u32 poll);

/* save_settings @ 0x800DE20C: mechanically ported by port.py */
void pp_save_settings(s32 menu, s32 mode, u32 abi2, u32 abi3, u32 input4, u32 input5, u32 poll)
{
    PP_FRAME(_fp, 40);
    {
        pp_st_s8((_fp + 0), ((s8)(0)));
        s32 sound;
        s32 i;
        (sound = (s32)(((s32)pp_call_i(0x800B37E8u, "iiii", "sound_control", 4, pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(((u32)(0x80116DBCu)))), pp_ai((u32)(1))))));
        pp_call_v(0x800DDFACu, "iiiiii", "display_settings", 6, pp_ai((u32)(menu)), pp_ai((u32)(mode)), pp_ai((u32)(10)), pp_ai((u32)(10)), pp_ai((u32)(300)), pp_ai((u32)(180)));
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x80151AD0u)))); (i++))
            {
                pp_call_v(0x800A7428u, "iiiiiii", "func_800A7428", 7, pp_ai((u32)(((_fp + 4) + (u32)(i) * 2u))), pp_ai((u32)(((_fp + 12) + (u32)(i) * 2u))), pp_ai((u32)(((_fp + 20) + (u32)(i) * 1u))), pp_ai((u32)(((_fp + 24) + (u32)(i) * 1u))), pp_ai((u32)(((_fp + 28) + (u32)(i) * 1u))), pp_ai((u32)(((_fp + 32) + (u32)(i) * 1u))), pp_ai((u32)(i)));
                pp_call_v(0x800A7480u, "iiiiiii", "func_800A7480", 7, pp_ai((u32)(1000)), pp_ai((u32)(999)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((u32)(255)))), pp_ai((u32)(i)));
            }
        while ((!pp_ld_s8((_fp + 0))))
            {
                if ((((s32)pp_call_i(0x8000BE50u, "i", "osPfsReAllocate", 1, pp_ai((u32)(0)))) == 7))
                    pp_call_v(0x800C9AE0u, "", "game_mode_handler", 0);
                if (((((mode != 11) && (mode != 12)) && (mode != 13)) && (mode != 10)))
                    pp_call_v(0x800C813Cu, "ii", "func_800C813C", 2, pp_ai((u32)(0)), pp_ai((u32)(0)));
                pp_call_v(0x800DD4ACu, "iiiii", "control_settings", 5, pp_ai((u32)(menu)), pp_ai((u32)(input4)), pp_ai((u32)(input5)), pp_ai((u32)((_fp + 0))), pp_ai((u32)(poll)));
            }
        pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(sound)));
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x80151AD0u)))); (i++))
            {
                pp_call_v(0x800A7480u, "iiiiiii", "func_800A7480", 7, pp_ai((u32)(((s32)(pp_ld_s16(((_fp + 4) + (u32)(i) * 2u)))))), pp_ai((u32)(((s32)(pp_ld_s16(((_fp + 12) + (u32)(i) * 2u)))))), pp_ai((u32)(((u32)(pp_ld_u8(((_fp + 20) + (u32)(i) * 1u)))))), pp_ai((u32)(((u32)(pp_ld_u8(((_fp + 24) + (u32)(i) * 1u)))))), pp_ai((u32)(((u32)(pp_ld_u8(((_fp + 28) + (u32)(i) * 1u)))))), pp_ai((u32)(((u32)(pp_ld_u8(((_fp + 32) + (u32)(i) * 1u)))))), pp_ai((u32)(i)));
            }
    }
}

PPRet pp_thunk_save_settings(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_save_settings((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i, (u32)a[5].v.i, (u32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_save_settings = { "save_settings", 0x800DE20Cu, "iiiiiii", 'v', 32, pp_thunk_save_settings, 'g' };
