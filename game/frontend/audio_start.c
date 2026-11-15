/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_start
 *   ROM addr : 0x800A48C8   size: 108 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_start.c (byte-matched; lock src/blob/audio_start.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_start.c (see docs/058). */
#include "pp_rt.h"

u32 pp_audio_start(void);

/* audio_start @ 0x800A48C8: mechanically ported by port.py */
u32 pp_audio_start(void)
{
    {
        s32 temp_v0;
        u32 new_var;
        (new_var = (u32)(((u32)(((pp_ld_s32(0x8012E6C0u) * 19200))) * 1u + (u32)((((u32)((0x80124FE8u))))))));
        do
            {
                (temp_v0 = (s32)(pp_ld_s32(0x80149438u)));
                if ((pp_ld_s32(0x80149438u) == 0))
                    {
                        return ((u32)(0));
                    }
                pp_st_s32(0x80149438u, (temp_v0 + 8));
                pp_st_s32((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(0) * 1u))))), ((s32)(3741319168u)));
                pp_st_s32((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(4) * 1u))))), 0);
            }
        while (0);
        pp_st_s32(0x80149438u, 0);
        return ((u32)(((u32)(new_var))));
    }
}

PPRet pp_thunk_audio_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_audio_start();
    return r;
}
const PPPortInfo pp_info_audio_start = { "audio_start", 0x800A48C8u, "", 'i', 32, pp_thunk_audio_start, 'g' };
