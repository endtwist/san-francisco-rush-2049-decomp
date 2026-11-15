/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_handles_array_clear
 *   ROM addr : 0x800DC720   size: 116 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sound_handles_array_clear.c (byte-matched; lock src/blob/sound_handles_array_clear.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sound_handles_array_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_sound_handles_array_clear(u32 arg0);

/* sound_handles_array_clear @ 0x800DC720: mechanically ported by port.py */
void pp_sound_handles_array_clear(u32 arg0)
{
    {
        s32 temp_a0;
        s32 var_s1;
        u32 var_s0;
        if ((arg0 != ((u32)((((u32)(0)))))))
            {
                (var_s1 = (s32)(0));
                (var_s0 = (u32)(arg0));
                if ((((s32)(pp_ld_s8(arg0))) != 0))
                    {
                        do
                            {
                                (temp_a0 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(var_s0))) + (u32)((12)) * 1u)))))));
                                if ((temp_a0 != 0))
                                    {
                                        pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(temp_a0)));
                                        pp_st_s32(((u32)((((u32)(((u32)(var_s0))) + (u32)((12)) * 1u)))), 0);
                                    }
                                (var_s1 = (s32)((s32)var_s1 + (s32)(4)));
                                (var_s0 += (u32)(4) * 1u);
                            }
                        while ((var_s1 != 20));
                        pp_st_s8(arg0, ((s8)(0)));
                    }
            }
    }
}

PPRet pp_thunk_sound_handles_array_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_handles_array_clear((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sound_handles_array_clear = { "sound_handles_array_clear", 0x800DC720u, "i", 'v', 32, pp_thunk_sound_handles_array_clear, 'g' };
