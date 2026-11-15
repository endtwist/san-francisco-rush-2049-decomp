/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DCD58
 *   ROM addr : 0x800DCD58   size: 156 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/codex_control_settings_a4/group.c (byte-matched; lock src/blob/groups/codex_control_settings_a4/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DCD58.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800DCD58(s32 arg0, s32 arg1);

/* func_800DCD58 @ 0x800DCD58: mechanically ported by port.py */
void pp_func_800DCD58(s32 arg0, s32 arg1)
{
    {
        s32 temp_s0;
        u32 temp_s1;
        (temp_s1 = (u32)(((u32)(((u32)((((u32)(((((arg0 * 88)) + ((arg1 * 44))))) * 1u + (u32)((((u32)((0x80153FD8u)))))))))))));
        (temp_s0 = (s32)(pp_ld_s32((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(32) * 1u))))))));
        if ((temp_s0 & 3072))
            {
                pp_call_v(0x800B5F88u, "i", "audio_doppler", 1, pp_ai((u32)(pp_ld_s32((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(32) * 1u)))))))));
                pp_st_s8((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(1) * 1u))))), ((s8)((!pp_ld_s8((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(1) * 1u))))))))));
            }
        if ((pp_ld_s32((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(32) * 1u)))))) & 2))
            {
                ((s32)pp_call_i(0x80092360u, "iiii", "entity_flags_apply", 4, pp_ai((u32)(37)), pp_ai((u32)(0)), pp_ai((u32)(1)), pp_ai((u32)(((u8)(0u))))));
                pp_st_s8((((u32)((((u32)((((u32)(temp_s1)))) + (u32)(0) * 1u))))), ((s8)(1)));
            }
    }
}

PPRet pp_thunk_func_800DCD58(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DCD58((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800DCD58 = { "func_800DCD58", 0x800DCD58u, "ii", 'v', 32, pp_thunk_func_800DCD58, 'g' };
