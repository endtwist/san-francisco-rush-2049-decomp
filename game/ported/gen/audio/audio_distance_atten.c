/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_distance_atten
 *   ROM addr : 0x800B5F4C   size: 60 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_distance_atten.c (byte-matched; lock src/blob/audio_distance_atten.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_distance_atten.c (see docs/058). */
#include "pp_rt.h"

void pp_audio_distance_atten(s32 arg0);

/* audio_distance_atten @ 0x800B5F4C: mechanically ported by port.py */
void pp_audio_distance_atten(s32 arg0)
{
    {
        s32 var_a0;
        if ((arg0 & 1024))
            {
                (var_a0 = (s32)(40));
            }
        else
            {
                (var_a0 = (s32)(39));
            }
        ((s32)pp_call_i(0x80092360u, "iiii", "entity_flags_apply", 4, pp_ai((u32)(var_a0)), pp_ai((u32)(0)), pp_ai((u32)(1)), pp_ai((u32)(((u8)(0u))))));
    }
}

PPRet pp_thunk_audio_distance_atten(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_distance_atten((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_distance_atten = { "audio_distance_atten", 0x800B5F4Cu, "i", 'v', 32, pp_thunk_audio_distance_atten, 'g' };
