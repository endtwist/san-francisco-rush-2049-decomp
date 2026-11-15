/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_pitch_adjust
 *   ROM addr : 0x800959DC   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/audio_pitch_adjust/ap.c (byte-matched; lock src/blob/groups/audio_pitch_adjust/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_pitch_adjust.c (see docs/058). */
#include "pp_rt.h"

void pp_audio_pitch_adjust(u32 n);

/* audio_pitch_adjust @ 0x800959DC: mechanically ported by port.py */
void pp_audio_pitch_adjust(u32 n)
{
    {
        pp_st_s32((n + 16 /*Node.state*/), 3);
        pp_call_v(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai((u32)(pp_ld_u32((n + 8 /*Node.next*/)))), pp_ai((u32)(n)));
        pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x80144C50u)), pp_ai((u32)(n)), pp_ai((u32)(pp_ld_u32((0x80144C50u + 8 /*Node.next*/)))));
        pp_st_u32((n + 8 /*Node.next*/), 0x80144C50u);
    }
}

PPRet pp_thunk_audio_pitch_adjust(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_pitch_adjust((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_pitch_adjust = { "audio_pitch_adjust", 0x800959DCu, "i", 'v', 32, pp_thunk_audio_pitch_adjust, 'g' };
