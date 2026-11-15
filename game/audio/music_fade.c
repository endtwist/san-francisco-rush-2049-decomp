/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : music_fade
 *   ROM addr : 0x800BE9A0   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/music_fade.c (byte-matched; lock src/blob/music_fade.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/music_fade.c (see docs/058). */
#include "pp_rt.h"

void pp_music_fade(s16 arg0, s16 arg1, s16 arg2, u32 arg3);

/* music_fade @ 0x800BE9A0: mechanically ported by port.py */
void pp_music_fade(s16 arg0, s16 arg1, s16 arg2, u32 arg3)
{
    PP_FRAME(_fp, 128);
    {
        pp_call_v(0x800BE7BCu, "iii", "race_position_update", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)(arg3)), pp_ai((u32)(arg2)));
        pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(arg0)), pp_ai((u32)(((s32)(arg1)))), pp_ai((u32)(((u32)((_fp + 0))))));
    }
}

PPRet pp_thunk_music_fade(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_fade((s16)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_music_fade = { "music_fade", 0x800BE9A0u, "iiii", 'v', 32, pp_thunk_music_fade, 'g' };
