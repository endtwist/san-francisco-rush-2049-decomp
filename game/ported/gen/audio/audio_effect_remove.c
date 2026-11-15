/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_effect_remove
 *   ROM addr : 0x800BAD58   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_effect_remove.c (byte-matched; lock src/blob/audio_effect_remove.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_effect_remove.c (see docs/058). */
#include "pp_rt.h"

void pp_audio_effect_remove(void);

/* audio_effect_remove @ 0x800BAD58: mechanically ported by port.py */
void pp_audio_effect_remove(void)
{
    {
        s16 i;
        pp_call_v(0x800BAAA0u, "", "audio_effect_apply", 0);
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 6); (i++))
            {
                pp_st_f32(((((u32)(0x80153F28u))) + (u32)(i) * 4u), 0x0.0p+0f);
                pp_st_f32(((((u32)(0x80153F48u))) + (u32)(i) * 4u), 0x0.0p+0f);
                pp_st_f32(((((u32)(0x80153F68u))) + (u32)(i) * 4u), 0x0.0p+0f);
            }
        pp_st_f32(0x80154190u, pp_ld_f32(0x801543CCu));
        pp_st_s16(0x80154182u, ((s16)((-1))));
    }
}

PPRet pp_thunk_audio_effect_remove(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_effect_remove();
    return r;
}
const PPPortInfo pp_info_audio_effect_remove = { "audio_effect_remove", 0x800BAD58u, "", 'v', 32, pp_thunk_audio_effect_remove, 'g' };
