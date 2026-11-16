/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : music_tempo_adjust
 *   ROM addr : 0x800BE9E8   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/music_tempo_adjust.c (byte-matched; lock src/blob/music_tempo_adjust.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/music_tempo_adjust.c (see docs/058). */
#include "pp_rt.h"

void pp_music_tempo_adjust(s16 arg0, s16 arg1, s32 _a_arg2);

/* music_tempo_adjust @ 0x800BE9E8: mechanically ported by port.py */
void pp_music_tempo_adjust(s16 arg0, s16 arg1, s32 _a_arg2)
{
    PP_FRAME(_fp, 264);
    pp_st_s32(_fp + 0, _a_arg2);
    {
        u32 ap;
        (ap = (u32)(((u32)(((u32)((_fp + 0)))) + (u32)(4) * 1u)));
        ((s32)pp_call_i(0x80002CD0u, "iii", "fcvt", 3, pp_ai((u32)((_fp + 4))), pp_ai((u32)(pp_ld_s32((_fp + 0)))), pp_ai((u32)(((u32)(ap))))));
        pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(arg0)), pp_ai((u32)(((s32)(arg1)))), pp_ai((u32)(((u32)((_fp + 4))))));
    }
}

PPRet pp_thunk_music_tempo_adjust(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_tempo_adjust((s16)a[0].v.i, (s16)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_music_tempo_adjust = { "music_tempo_adjust", 0x800BE9E8u, "iii", 'v', 32, pp_thunk_music_tempo_adjust, 'g' };
