/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_occlusion
 *   ROM addr : 0x800B6024   size: 276 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_occlusion.c (byte-matched; lock src/blob/audio_occlusion.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_occlusion.c (see docs/058). */
#include "pp_rt.h"

void pp_audio_occlusion(void);

/* audio_occlusion @ 0x800B6024: mechanically ported by port.py */
void pp_audio_occlusion(void)
{
    {
        s32 i;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801497A8u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        pp_st_s32(0x8015694Cu, pp_st_s32(0x80149784u, pp_st_s32(0x80156944u, 0)));
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                pp_st_f32(((0x80156958u + (u32)(i) * 8u) + (u32)(0) * 4u), pp_st_f32(((0x80156958u + (u32)(i) * 8u) + (u32)(1) * 4u), 0x0.0p+0f));
                pp_st_s32((0x80149B10u + (u32)(i) * 4u), 0);
                pp_st_s32((0x80143A00u + (u32)(i) * 4u), 0);
                pp_st_s32((0x80156978u + (u32)(i) * 4u), 0);
                pp_st_s32((0x80156998u + (u32)(i) * 4u), 0);
            }
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497A8u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_audio_occlusion(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_occlusion();
    return r;
}
const PPPortInfo pp_info_audio_occlusion = { "audio_occlusion", 0x800B6024u, "", 'v', 32, pp_thunk_audio_occlusion, 'g' };
