/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_handles_clear
 *   ROM addr : 0x800B45BC   size: 176 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sound_handles_clear.c (byte-matched; lock src/blob/sound_handles_clear.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sound_handles_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_sound_handles_clear(s32 arg0);

/* sound_handles_clear @ 0x800B45BC: mechanically ported by port.py */
void pp_sound_handles_clear(s32 arg0)
{
    {
        u32 entry;
        u32 handle;
        s32 i;
        s32 h;
        do
            {
                (entry = (u32)(((u32)(0x80116DE4u))));
                do
                    {
                        if ((((((s32)(pp_ld_s8((entry + (u32)(0) * 1u)))) != 0)) && ((((((i = (s32)(0)), (arg0 != 0)))) || ((((s32)(pp_ld_s8((entry + (u32)(1) * 1u)))) == 0))))))
                            {
                                (handle = (u32)(entry));
                                do
                                    {
                                        (h = (s32)(pp_ld_s32((((u32)((((u32)(handle) + (u32)(12) * 1u))))))));
                                        if ((h != 0))
                                            {
                                                pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(h)));
                                                pp_st_s32((((u32)((((u32)(handle) + (u32)(12) * 1u))))), 0);
                                            }
                                        (i = (s32)((s32)i + (s32)(4)));
                                        (handle += (u32)(4) * 1u);
                                    }
                                while ((i != 20));
                                pp_st_s8((entry + (u32)(0) * 1u), ((s8)(0)));
                            }
                        (entry += (u32)(32) * 1u);
                    }
                while ((entry != ((u32)(0x80116FE4u))));
            }
        while (0);
    }
}

PPRet pp_thunk_sound_handles_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_handles_clear((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sound_handles_clear = { "sound_handles_clear", 0x800B45BCu, "i", 'v', 32, pp_thunk_sound_handles_clear, 'g' };
