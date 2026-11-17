/*
 * music_fade — draws a text string shortened to a maximum pixel width.
 *
 * Takes x, y, a maximum width and a source string. The string goes through
 * race_position_update, which copies it into a 128-byte stack buffer and cuts
 * it with an ellipsis if wider than the maximum, and the buffer is drawn at
 * (x, y) with text_draw.
 *
 * ROM: 0x800BE9A0 (72 bytes)
 */
#include "pp_rt.h"

void pp_music_fade(s16 arg0, s16 arg1, s16 arg2, u32 arg3);

void pp_music_fade(s16 arg0, s16 arg1, s16 arg2, u32 arg3)
{
    PP_FRAME(_fp, 128);
    {
        pp_call_v(0x800BE7BCu, "iii", "race_position_update", 3, pp_ai(_fp + 0), pp_ai(arg3), pp_ai((u32)arg2));
        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)arg0), pp_ai((u32)(s32)arg1), pp_ai(_fp + 0));
    }
}

PPRet pp_thunk_music_fade(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_fade((s16)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_music_fade = { "music_fade", 0x800BE9A0u, "iiii", 'v', 32, pp_thunk_music_fade, 'g' };
